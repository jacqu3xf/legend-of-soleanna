#include "save_menu.h"
#include <api/Marathon.h>
#include <gpu/video.h>
#include <kernel/xam.h>
#include <locale/locale.h>
#include <os/logger.h>
#include <patches/aspect_ratio_patches.h>
#include <res/images/installer/install_001.dds.h>
#include <res/images/installer/install_002.dds.h>
#include <res/images/installer/install_003.dds.h>
#include <res/images/installer/install_eggman.dds.h>
#include <ui/button_window.h>
#include <ui/imgui_utils.h>
#include <ui/level_select.h>
#include <ui/message_window.h>
#include <user/config.h>
#include <user/paths.h>
#include <app.h>
#include <decompressor.h>
#include <exports.h>

static constexpr double OPEN_FRAMES = 12;

// Every slot has its own face: Sonic, Shadow, Silver and Eggman. In pixels of a picture with 1024 of them.
struct Face
{
    float X;
    float Y;
    float Radius;
    ImU32 Colour;
};

static constexpr Face FACES[] =
{
    { 269, 205, 200, IM_COL32(60, 130, 255, 255) },
    { 440, 205, 205, IM_COL32(230, 50, 40, 255) },
    { 225, 300, 235, IM_COL32(150, 235, 240, 255) },
    { 392, 62, 72, IM_COL32(255, 205, 50, 255) }
};

struct Slot
{
    bool Exists;
    int Story; // -1 before the first story mission
    int Progress;
    uint32_t Rings;
    uint32_t Lives;
    std::string Place;
    std::string Date;
};

static std::array<Slot, SaveMenu::SLOTS> g_slots{};
static std::array<std::unique_ptr<GuestTexture>, SaveMenu::SLOTS> g_pictures{};

static bool g_isNewGame{};
static bool g_isAsking{};
static bool g_wasUp{};
static bool g_wasDown{};
static bool g_isReady{};
static int g_index{};
static int g_answer{ -1 };
static double g_time{};
static double g_rowTime{};

static std::filesystem::path GetSlotPath(int slot)
{
    const auto current = std::exchange(g_saveSlot, slot);
    const auto path = GetSaveFilePath(true);

    g_saveSlot = current;

    return path;
}

static std::string GetPlace(std::string_view area)
{
    if (area.starts_with("twn/"))
    {
        const auto letter = area.back();

        return letter == 'a' ? "Castle Town" : letter == 'b' ? "New City" : letter == 'c' ? "Soleanna Forest" : "Soleanna";
    }

    for (const auto& rStage : LevelSelect::GetStages())
    {
        if (area.starts_with(rStage.pKey))
            return rStage.pName;
    }

    for (const auto& rBoss : LevelSelect::GetBosses())
    {
        if (area == rBoss.pArea)
            return rBoss.pName;
    }

    return {};
}

static Slot ReadSlot(const std::filesystem::path& rPath)
{
    Slot slot{ .Story = -1 };

    std::vector<char> data(sizeof(Sonicteam::SaveData));
    const auto pData = reinterpret_cast<const Sonicteam::SaveData*>(data.data());
    std::ifstream file(rPath, std::ios::binary);

    if (!file)
        return slot;

    slot.Exists = true;

    if (!file.read(data.data(), data.size()))
        return slot;

    int64_t newest = -1;

    for (int i = 0; i < 32; i++)
    {
        const auto& rEpisode = pData->Episodes[i];

        if (!rEpisode.MissionFile[0])
            continue;

        const auto time = ((((int64_t(rEpisode.Year) * 100 + rEpisode.Month) * 100 + rEpisode.Day) * 100 + rEpisode.Hour) * 100) + rEpisode.Minute;

        if (time <= newest)
            continue;

        newest = time;

        // The missions of a story have its number: scripts/mission/0101/mission.lua belongs to Shadow.
        const std::string_view mission(rEpisode.MissionFile, strnlen(rEpisode.MissionFile, sizeof(rEpisode.MissionFile)));
        const auto number = mission.find("mission/");
        const auto digit = number != std::string_view::npos && number + 9 < mission.size() ? mission[number + 9] - '0' : 0;

        slot.Story = std::clamp(digit, 0, 3);
        slot.Progress = std::clamp(int(rEpisode.Progress), 0, 100);
        slot.Rings = pData->Rings[i];
        slot.Lives = pData->Lives[i];
        slot.Place = GetPlace({ rEpisode.MissionArea, strnlen(rEpisode.MissionArea, sizeof(rEpisode.MissionArea)) });
        slot.Date = fmt::format("{}/{}/{} {:02}:{:02}", int(rEpisode.Year), int(rEpisode.Month), int(rEpisode.Day), int(rEpisode.Hour), int(rEpisode.Minute));
    }

    return slot;
}

bool SaveMenu::HasSaves()
{
    for (int i = 0; i < SLOTS; i++)
    {
        if (std::filesystem::exists(GetSlotPath(i)))
            return true;
    }

    return false;
}

bool SaveMenu::HasOtherSaves()
{
    for (int i = 0; i < SLOTS; i++)
    {
        if (i != g_saveSlot && std::filesystem::exists(GetSlotPath(i)))
            return true;
    }

    return false;
}

void SaveMenu::Open(bool isNewGame)
{
    int newest = -1;
    int empty = -1;
    std::filesystem::file_time_type newestTime{};

    for (int i = 0; i < SLOTS; i++)
    {
        const auto path = GetSlotPath(i);

        g_slots[i] = ReadSlot(path);

        if (!g_slots[i].Exists)
        {
            if (empty < 0)
                empty = i;

            continue;
        }

        std::error_code ec;
        const auto time = std::filesystem::last_write_time(path, ec);

        if (newest < 0 || time > newestTime)
        {
            newest = i;
            newestTime = time;
        }
    }

    g_index = std::max(isNewGame ? empty : newest, 0);
    g_isNewGame = isNewGame;
    g_isAsking = false;
    g_isReady = false;
    g_answer = -1;
    g_time = ImGui::GetTime();
    g_rowTime = g_time;

    s_commonMenu = CommonMenu(Localise(isNewGame ? "Save_Title_New" : "Save_Title_Continue"), Localise(isNewGame ? "Save_Description_New" : "Save_Description_Continue"), false);
    s_commonMenu.ShowVersionString = false;
    s_commonMenu.Open();
    s_isVisible = true;

    ButtonWindow::Open("Button_SelectBack");
}

static SaveMenu::Result Close(SaveMenu::Result result)
{
    SaveMenu::s_commonMenu.Close(false);
    SaveMenu::s_isVisible = false;
    ButtonWindow::Close();

    return result;
}

static SaveMenu::Result Choose()
{
    g_saveSlot = g_index;
    XamSelectSave(GetSaveFilePath(true));
    LOGFN("[Save] {} in slot {}", g_isNewGame ? "New game" : "Continue", g_index + 1);

    return Close(SaveMenu::Result::Chosen);
}

SaveMenu::Result SaveMenu::Update()
{
    if (g_isAsking)
    {
        static std::array<std::string, 2> s_options;
        s_options = { Localise("Common_Yes"), Localise("Common_No") };

        if (MessageWindow::Open(Localise("Save_Replace"), &g_answer, s_options, 1) != MSG_CLOSED)
            return Result::Waiting;

        g_isAsking = false;

        if (std::exchange(g_answer, -1) == 0)
            return Choose();

        ButtonWindow::Open("Button_SelectBack");
        g_isReady = false;

        return Result::Waiting;
    }

    bool isUp{}, isDown{}, isHeld{}, isAccepted{}, isCancelled{};

    for (auto& spInputManager : AppMarathonRecomp::GetInstance()->m_pDoc->m_InputManagers)
    {
        if (!spInputManager)
            continue;

        auto& rPadState = spInputManager->PadState;

        isUp |= rPadState.IsDown(Sonicteam::SoX::Input::PadButton_DPadUp) || -rPadState.LeftStickY > 0.5f;
        isDown |= rPadState.IsDown(Sonicteam::SoX::Input::PadButton_DPadDown) || -rPadState.LeftStickY < -0.5f;
        isHeld |= rPadState.IsDown(Sonicteam::SoX::Input::PadButton_South) || rPadState.IsDown(Sonicteam::SoX::Input::PadButton_Start);
        isAccepted |= rPadState.IsPressed(Sonicteam::SoX::Input::PadButton_South) || rPadState.IsPressed(Sonicteam::SoX::Input::PadButton_Start);
        isCancelled |= rPadState.IsPressed(Sonicteam::SoX::Input::PadButton_East);
    }

    // The press that opened the menu doesn't count.
    if (!g_isReady)
    {
        g_isReady = !isHeld && ImGui::GetTime() - g_time > 0.2;
        return Result::Waiting;
    }

    const auto step = isDown && !g_wasDown ? 1 : isUp && !g_wasUp ? -1 : 0;

    g_wasUp = isUp;
    g_wasDown = isDown;

    if (step)
    {
        g_index = (g_index + step + SLOTS) % SLOTS;
        g_rowTime = ImGui::GetTime();
        Game_PlaySound("move");
    }

    if (isCancelled)
    {
        Game_PlaySound("window_close");
        return Close(Result::Cancelled);
    }

    if (!isAccepted)
        return Result::Waiting;

    const auto isTaken = g_slots[g_index].Exists;

    if (!g_isNewGame && !isTaken)
    {
        Game_PlaySound("cannot_deside");
        return Result::Waiting;
    }

    Game_PlaySound("deside");

    if (g_isNewGame && isTaken)
    {
        ButtonWindow::Close();
        g_isAsking = true;

        return Result::Waiting;
    }

    return Choose();
}

static void DrawPicture(ImDrawList* pDrawList, int slot, const ImVec2& rCentre, float radius, float alpha)
{
    const auto isStarted = g_slots[slot].Exists;
    const auto colour = isStarted ? FACES[slot].Colour : IM_COL32(150, 170, 200, 255);
    const auto fade = [=](ImU32 c, float a) { return (c & ~IM_COL32_A_MASK) | (ImU32(a * alpha) << IM_COL32_A_SHIFT); };

    pDrawList->AddCircleFilled(rCentre, radius, fade(IM_COL32(8, 24, 58, 0), 235.0f), 64);

    if (isStarted)
    {
        auto& rPicture = g_pictures[slot];

        if (!rPicture)
        {
            rPicture = slot == 1 ? LOAD_ZSTD_TEXTURE(g_install_002) : slot == 2 ? LOAD_ZSTD_TEXTURE(g_install_003) : slot == 3 ? LOAD_ZSTD_TEXTURE(g_install_eggman) : LOAD_ZSTD_TEXTURE(g_install_001);
        }

        const auto& rFace = FACES[slot];
        const ImVec2 uvMin{ (rFace.X - rFace.Radius) / 1024.0f, (rFace.Y - rFace.Radius) / 1024.0f };
        const ImVec2 uvMax{ (rFace.X + rFace.Radius) / 1024.0f, (rFace.Y + rFace.Radius) / 1024.0f };

        pDrawList->AddImageRounded(rPicture.get(), { rCentre.x - radius, rCentre.y - radius }, { rCentre.x + radius, rCentre.y + radius }, uvMin, uvMax, fade(IM_COL32_WHITE, 255.0f), radius);
    }
    else
    {
        constexpr auto pText = "+";
        const auto size = radius * 1.1f;
        const auto area = g_pFntRodin->CalcTextSizeA(size, FLT_MAX, 0, pText);

        pDrawList->AddText(g_pFntRodin, size, { rCentre.x - area.x / 2, rCentre.y - area.y / 2 }, fade(colour, 255.0f), pText);
    }

    pDrawList->AddCircle(rCentre, radius, fade(colour, 255.0f), 64, Scale(3, true));
}

static void DrawSlot(ImDrawList* pDrawList, int index, const ImVec2& rMin, const ImVec2& rMax, float alpha)
{
    const auto& rSlot = g_slots[index];
    const auto isCurrent = index == g_index;
    const auto isUsable = g_isNewGame || rSlot.Exists;
    const auto breathe = BREATHE_MOTION(1.0f, 0.0f, g_rowTime, 0.9f);
    const auto white = IM_COL32(255, 255, 255, int((isUsable ? 255 : 110) * alpha));
    const auto soft = IM_COL32(190, 215, 250, int((isUsable ? 230 : 110) * alpha));

    // The same line of light that the other menus have under a row.
    const auto rowUVs = PIXELS_TO_UV_COORDS(1024, 1024, 605, 449, 10, 30);
    const auto rowColour = IM_COL32(255, 255, 255, int((isCurrent ? Lerp(165, 115, breathe) : 70) * alpha));
    const ImVec2 rowMin{ rMin.x + Scale(2, true), rMax.y - Scale(24, true) };
    const ImVec2 rowMax{ rMax.x - Scale(2, true), rowMin.y + Scale(30, true) };

    SetAdditive(true);
    SetVerticalGradient(rowMin, rowMax, IM_COL32_WHITE_TRANS, rowColour);
    pDrawList->AddImage(g_upTexMainMenu1.get(), rowMin, rowMax, GET_UV_COORDS(rowUVs), rowColour);
    ResetGradient();
    ResetAdditive();

    const auto radius = Scale(37, true);
    const ImVec2 centre{ rMin.x + Scale(104, true), rMin.y + Scale(47, true) };

    if (isCurrent)
        DrawArrowCursor({ rMin.x + Scale(20, true), centre.y - Scale(11, true) }, g_time, false);

    DrawPicture(pDrawList, index, centre, radius, alpha * (isUsable ? 1.0f : 0.45f));

    const auto fontSize = Scale(Config::Language == ELanguage::Japanese ? 28 : 27, true);
    const auto smallSize = Scale(21, true);
    const auto textX = centre.x + radius + Scale(30, true);
    const auto right = rMax.x - Scale(60, true);

    static constexpr const char* STORIES[] = { "Save_Story_Sonic", "Save_Story_Shadow", "Save_Story_Silver", "Save_Story_Last" };

    const auto name = !rSlot.Exists ? Localise("Save_Empty") : rSlot.Story < 0 ? Localise("Save_NotStarted") : Localise(STORIES[rSlot.Story]);
    const auto number = fmt::format("{}  ", index + 1);
    const auto numberWidth = g_pFntRodin->CalcTextSizeA(fontSize, FLT_MAX, 0, number.c_str()).x;

    SetShaderModifier(IMGUI_SHADER_MODIFIER_LOW_QUALITY_TEXT);
    pDrawList->AddText(g_pFntRodin, fontSize, { textX, rMin.y + Scale(18, true) }, soft, number.c_str());
    pDrawList->AddText(g_pFntRodin, fontSize, { textX + numberWidth, rMin.y + Scale(18, true) }, white, name.c_str());

    if (rSlot.Exists && rSlot.Story >= 0)
    {
        auto details = fmt::format("{}%   {} {}   {} {}", rSlot.Progress, Localise("Save_Rings"), rSlot.Rings, Localise("Save_Lives"), rSlot.Lives);

        if (!rSlot.Place.empty())
            details = rSlot.Place + "   " + details;

        pDrawList->AddText(g_pFntRodin, smallSize, { textX + numberWidth, rMin.y + Scale(53, true) }, soft, details.c_str());

        const auto width = g_pFntRodin->CalcTextSizeA(smallSize, FLT_MAX, 0, rSlot.Date.c_str()).x;

        pDrawList->AddText(g_pFntRodin, smallSize, { right - width, rMin.y + Scale(22, true) }, soft, rSlot.Date.c_str());
    }

    SetShaderModifier(IMGUI_SHADER_MODIFIER_NONE);
}

void SaveMenu::Draw()
{
    if (!s_isVisible || !AppMarathonRecomp::ms_RenderUI)
        return;

    const auto pDrawList = ImGui::GetBackgroundDrawList();
    const auto& rSize = ImGui::GetIO().DisplaySize;
    const auto alpha = float(ComputeLinearMotion(g_time, 0, OPEN_FRAMES));
    const auto top = IM_COL32(0, 103, 255, int(255 * alpha));
    const auto bottom = IM_COL32(0, 41, 100, int(255 * alpha));

    pDrawList->AddRectFilledMultiColor({ 0.0f, g_vertCentre }, { rSize.x, rSize.y - g_vertCentre }, top, top, bottom, bottom);
    s_commonMenu.Draw();

    const auto width = Scale(1158, true);
    const auto height = Scale(94, true);
    const ImVec2 min{ (rSize.x - width) / 2, g_vertCentre + Scale(154, true) };

    DrawContainerBox({ min.x, min.y - Scale(6, true) }, { min.x + width, min.y + height * SLOTS + Scale(14, true) }, alpha);

    for (int i = 0; i < SLOTS; i++)
        DrawSlot(pDrawList, i, { min.x, min.y + height * i }, { min.x + width, min.y + height * (i + 1) }, alpha);
}
