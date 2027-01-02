#include "game_room_patches.h"
#include <api/Marathon.h>
#include <patches/playground.h>
#include <ui/level_select.h>
#include <user/config.h>
#include <app.h>
#include <chrono>
#include <sstream>
#include <gpu/imgui/imgui_common.h>
#include <os/logger.h>
#include <ui/imgui_utils.h>
#include <kernel/memory.h>

// What the game's own script says about the camera behind the player.
struct CameraValues
{
    float Distance;
    float FOV;
    float AzDrive;
    float AltDrive;
};

static Sonicteam::Camera::SonicCamera* g_pCamera{};
static uint32_t g_cameraTable{};
static CameraValues g_normalCamera{};
static bool g_isE3Camera{};
static int g_distance{ 100 };

static void ApplyCamera()
{
    const auto isE3 = g_isE3Camera;

    g_pCamera->m_Orbit.X = g_normalCamera.Distance * (isE3 ? 0.8f : 1.0f) * g_distance / 100.0f;
    g_pCamera->m_FOV = g_normalCamera.FOV * (isE3 ? 1.2f : 1.0f);
    g_pCamera->m_AzDrive = g_normalCamera.AzDrive * (isE3 ? 0.6f : 1.0f);
    g_pCamera->m_AltDrive = g_normalCamera.AltDrive * (isE3 ? 0.6f : 1.0f);
}

void GameRoomPatches::OnCameraLoaded(Sonicteam::Camera::SonicCamera* pCamera)
{
    g_pCamera = pCamera;
    g_cameraTable = *reinterpret_cast<be<uint32_t>*>(pCamera);
    g_normalCamera = { pCamera->m_Orbit.X, pCamera->m_FOV, pCamera->m_AzDrive, pCamera->m_AltDrive };
    g_isE3Camera = Config::E3CameraMode;
    g_distance = Playground::s_distance;

    ApplyCamera();
}

void GameRoomPatches::Update()
{
    if (!g_pCamera || (g_isE3Camera == Config::E3CameraMode && g_distance == Playground::s_distance))
        return;

    g_isE3Camera = Config::E3CameraMode;
    g_distance = Playground::s_distance;

    // The camera of an earlier stage doesn't exist any more.
    if (*reinterpret_cast<be<uint32_t>*>(g_pCamera) == g_cameraTable)
        ApplyCamera();
}

struct Point
{
    float X;
    float Y;
    float Z;
};

static std::mutex g_drawMutex{};
static std::optional<Point> g_target{};
static double g_playerTime{};

// Asks an object where a homing attack hits it, the way the attack itself does.
static std::optional<Point> GetPosition(Sonicteam::SoX::MessageReceiver* pObject)
{
    constexpr int GET_POSITION = 10;
    constexpr int IS_ALIVE = 14;

    const auto pFunctions = reinterpret_cast<be<uint32_t>*>(pObject->m_pVftable.get());

    if (!GuestToHostFunction<bool>(pFunctions[IS_ALIVE].get(), pObject))
        return std::nullopt;

    guest_stack_var<Sonicteam::SoX::Math::Vector> position{};
    GuestToHostFunction<void>(pFunctions[GET_POSITION].get(), position.get(), pObject);

    return Point{ position->X, position->Y, position->Z };
}

// What looks for the targets of a homing attack. Sonic and Shadow have a plug-in of their own around it.
static Sonicteam::Player::LockOn* GetLockOn(Sonicteam::Player::PostureControl* pPosture)
{
    constexpr uint32_t HOMING = 0x82008C18;
    constexpr uint32_t CHAOS_SNAP = 0x820089A0;
    constexpr uint32_t LOCK_ON = 0x82007CC0;

    const auto pHoming = pPosture->GetHoming();

    if (!pHoming)
        return nullptr;

    const auto type = pHoming->Sonicteam::Player::IPlugIn::m_pVftable.ptr.get();

    if (type == HOMING)
        return pHoming->m_spLockOnHoming.get();

    if (type != CHAOS_SNAP)
        return nullptr;

    for (const auto offset : { 0x48, 0x40, 0x50 })
    {
        const auto address = reinterpret_cast<be<uint32_t>*>(reinterpret_cast<uint8_t*>(pHoming) + offset)->get();

        if (address && *reinterpret_cast<be<uint32_t>*>(g_memory.Translate(address)) == LOCK_ON)
            return reinterpret_cast<Sonicteam::Player::LockOn*>(g_memory.Translate(address));
    }

    return nullptr;
}

// The first of the objects that a homing attack can reach. The game keeps the nearest one in front.
static Sonicteam::SoX::MessageReceiver* GetHomingTarget(Sonicteam::Player::PostureControl* pPosture)
{
    const auto pLockOn = GetLockOn(pPosture);
    const auto pListener = pLockOn ? pLockOn->m_spLockOnListener.Get() : nullptr;

    if (!pListener || !pListener->m_Field30 || !pListener->m_Field28 || !pListener->m_Field24)
        return nullptr;

    const auto pBlocks = reinterpret_cast<be<uint32_t>*>(g_memory.Translate(pListener->m_Field24));
    const auto pNode = pBlocks[pListener->m_Field2C % pListener->m_Field28].get();

    return pNode ? reinterpret_cast<Sonicteam::SoX::RefLinkNode<Sonicteam::SoX::MessageReceiver>*>(g_memory.Translate(pNode))->m_pOwner.get() : nullptr;
}

void GameRoomPatches::AfterPlayerUpdate(Sonicteam::Player::Object* pPlayer)
{
    const auto pPosture = static_cast<Sonicteam::Player::PostureControl*>(pPlayer->m_spPostureControl.get());

    if (!pPosture || pPlayer->m_Index != 0)
        return;

    std::optional<Point> target{};

    // The states of Sonic and Shadow in which they roll up.
    const auto state = pPlayer->GetStateMachine<Sonicteam::Player::State::Machine2>()->m_StateID.get();
    const auto isJumping = state == 4;

    if (Config::HomingReticle && (isJumping || state == 3 || state == 67))
    {
        if (const auto pTarget = GetHomingTarget(pPosture))
            target = GetPosition(pTarget);
    }

    std::lock_guard lock(g_drawMutex);

    g_target = target;
    g_playerTime = ImGui::GetTime();
}

// Where a place of the stage is on the screen, and how large one of its units is there.
static bool Project(const Point& rPoint, ImVec2& rScreen, float& rScale)
{
    const auto pApp = AppMarathonRecomp::GetInstance();
    const auto pDoc = pApp ? static_cast<Sonicteam::DocMarathonState*>(pApp->m_pDoc.get()) : nullptr;

    if (!pDoc)
        return false;

    const auto spCamera = pDoc->GetCamera(Sonicteam::SoX::Scenery::CameraType_Main);

    if (!spCamera)
        return false;

    const auto pCamera = static_cast<Sonicteam::SoX::Scenery::CameraImp*>(spCamera.get());
    const auto& view = pCamera->m_ViewMatrix.M;
    const auto display = ImGui::GetIO().DisplaySize;
    float v[3];

    for (int i = 0; i < 3; i++)
        v[i] = view[i][0] * rPoint.X + view[i][1] * rPoint.Y + view[i][2] * rPoint.Z + view[i][3];

    if (v[2] > -10.0f)
        return false;

    rScale = display.y * 0.5f / tanf(pCamera->m_FOV * 0.5f) / -v[2];
    rScreen = { display.x * 0.5f + v[0] * rScale, display.y * 0.5f - v[1] * rScale };

    return true;
}

static void DrawReticle(ImDrawList* pDrawList, const Point& rTarget)
{
    ImVec2 centre;
    float scale;

    if (!Project(rTarget, centre, scale))
        return;

    const auto time = float(ImGui::GetTime());
    const auto size = Scale(34, true) * (1.0f + 0.08f * sinf(time * 8.0f));

    for (int shadow = 1; shadow >= 0; shadow--)
    {
        const auto colour = shadow ? IM_COL32(0, 0, 0, 120) : IM_COL32(80, 255, 120, 235);
        const auto width = Scale(shadow ? 7 : 4, true);

        for (int i = 0; i < 4; i++)
        {
            const auto angle = time * 1.5f + i * IM_PI * 0.5f;

            pDrawList->PathArcTo(centre, size, angle + 0.25f, angle + IM_PI * 0.5f - 0.25f, 12);
            pDrawList->PathStroke(colour, 0, width);

            const ImVec2 way{ cosf(angle), sinf(angle) };

            pDrawList->AddLine({ centre.x + way.x * size * 0.55f, centre.y + way.y * size * 0.55f }, { centre.x + way.x * size * 1.25f, centre.y + way.y * size * 1.25f }, colour, width);
        }
    }
}

struct Subtitle
{
    std::string Text{};
    float Alpha{};
    std::chrono::steady_clock::time_point Time{};
};

static Subtitle g_subtitle{};

// Surrounds the name of a button in a text.
static constexpr char PICTURE = '\x01';

bool GameRoomPatches::SetSubtitle(Sonicteam::TextEntity* pText)
{
    std::string text{};

    // The game only sets them for texts that have some. Otherwise there can be anything.
    const auto variables = Sonicteam::TextCard::MapVariables(pText->m_VariableVertexCount ? pText->m_pVariables.get() : nullptr);
    size_t variable = pText->GetRelativeVariableCount(pText->m_PageIndex);

    for (size_t i = 0; i < pText->m_Page.size(); i++)
    {
        const uint32_t c = ByteSwap(uint16_t(pText->m_Page.c_str()[i]));

        // Stands for a voice, a picture of a button, or something only the game knows.
        if (c == '$')
        {
            if (variable >= variables.size())
                continue;

            const auto& [type, value] = variables[variable++];

            if (type == "picture")
                text += PICTURE + std::string(value) + PICTURE;
            else if (type != "sound")
                return false;

            continue;
        }

        if (c == 0 || c == '\f')
            break;

        if (c < 0x80)
        {
            text += char(c);
        }
        else if (c < 0x800)
        {
            text += char(0xC0 | c >> 6);
            text += char(0x80 | (c & 0x3F));
        }
        else
        {
            text += char(0xE0 | c >> 12);
            text += char(0x80 | (c >> 6 & 0x3F));
            text += char(0x80 | (c & 0x3F));
        }
    }

    if (text.empty())
        return false;

    std::lock_guard lock(g_drawMutex);

    g_subtitle.Text = text;
    g_subtitle.Alpha = pText->m_TextVertexCount ? pText->m_pTextVertices[0].Color.A() / 255.0f : 1.0f;
    g_subtitle.Time = std::chrono::steady_clock::now();

    return true;
}

// Draws a line, or only measures it without a list.
static float DrawSubtitleLine(ImDrawList* pDrawList, const std::string& line, float size, ImVec2 position, int alpha)
{
    const auto start = position.x;
    const auto data = GetHidInterpTextData();

    for (size_t i = 0; i < line.size();)
    {
        const auto isPicture = line[i] == PICTURE;
        const auto begin = isPicture ? i + 1 : i;
        const auto end = std::min(line.find(PICTURE, begin), line.size());
        const auto part = line.substr(begin, end - begin);

        if (!isPicture)
        {
            if (pDrawList)
                DrawTextWithOutline(g_pFntRodin, size, position, IM_COL32(255, 255, 255, alpha), part.c_str(), 3, IM_COL32(0, 0, 0, alpha));

            position.x += g_pFntRodin->CalcTextSizeA(size, FLT_MAX, 0.0f, part.c_str()).x;
            i = end;
            continue;
        }

        if (const auto pCrop = FindHash(*data.pPictureCrops, HashStr(part)))
        {
            const auto width = size * pCrop->Width / pCrop->Height;
            const auto uvs = PIXELS_TO_UV_COORDS(data.Picture.Width, data.Picture.Height, pCrop->X, pCrop->Y, pCrop->Width, pCrop->Height);

            if (pDrawList)
                pDrawList->AddImage(data.Picture.pupTexture->get(), position, { position.x + width, position.y + size }, GET_UV_COORDS(uvs), IM_COL32(255, 255, 255, alpha));

            position.x += width;
        }

        i = end + 1;
    }

    return position.x - start;
}

static void DrawSubtitle(ImDrawList* pDrawList)
{
    if (std::chrono::steady_clock::now() - g_subtitle.Time > std::chrono::milliseconds(60))
        return;

    const auto size = Scale(30, true);
    const auto margin = Scale(8, true);
    const auto display = ImGui::GetIO().DisplaySize;
    const auto alpha = int(255 * std::clamp(g_subtitle.Alpha, 0.0f, 1.0f));

    std::vector<std::string> lines{};
    std::istringstream stream(g_subtitle.Text);

    for (std::string line; std::getline(stream, line);)
        lines.push_back(line);

    auto y = display.y - Scale(64, true) - lines.size() * (size + margin);

    for (const auto& line : lines)
    {
        const auto width = DrawSubtitleLine(nullptr, line, size, {}, alpha);

        DrawSubtitleLine(pDrawList, line, size, { (display.x - width) * 0.5f, y }, alpha);
        y += size + margin;
    }
}

void GameRoomPatches::Draw()
{
    std::lock_guard lock(g_drawMutex);

    DrawSubtitle(ImGui::GetBackgroundDrawList());

    // Nothing moves in the pause menu and on loading screens.
    if (ImGui::GetTime() - g_playerTime > 0.1)
        return;

    const auto pDrawList = ImGui::GetBackgroundDrawList();

    if (Config::HomingReticle && g_target)
        DrawReticle(pDrawList, *g_target);
}
