#include "debug_menu.h"
#include <hid/hid.h>
#include <os/logger.h>
#include <patches/aspect_ratio_patches.h>
#include <ui/imgui_utils.h>
#include <ui/level_select.h>
#include <ui/menu_input.h>
#include <ui/options_menu.h>
#include <user/config.h>
#include <app.h>
#include <exports.h>
#include <sdl_listener.h>

static constexpr int VISIBLE_ROWS = 10;

// Only for this file: the other menu has types with the same names.
namespace
{
struct Row
{
    std::string Name;
    std::string About;
    std::function<void(int)> Act;
    std::function<std::string()> State;
    int Page{ -1 };
};

struct Page
{
    std::string Name;
    std::vector<Row> Rows;
    int Current{};
    int First{};
    int Parent{ -1 };
};

struct Cheat
{
    ConfigDef<bool>* pDef;
    bool Saved;
};
}

static std::vector<Page> g_pages{};
static std::vector<Cheat> g_cheats{};
static MenuInput g_input{};
static int g_page{};
static bool g_isKeyPressed{};
static bool g_isLevelKeyPressed{};
static uint16_t g_filter{};
static double g_time{};
static std::string g_notice{};
static constexpr const char* SCENE_NOTICE = "Not during a scene. Skip it with Start first.";

static bool g_isFlying{};
static bool g_isMoonJump{};
static bool g_isGaugeFull{};
static bool g_isPositionShown{};
static int g_speed{};
static float g_normalTimeStep{};
static bool g_isTimeChanged{};
static uint32_t g_flyingActor{};
static float g_flyPosition[3]{};
static float g_position[3]{};
static float g_forwardSpeed{};
static float g_savedPosition[3]{};
static std::string g_savedArea{};
static bool g_isGoingBack{};

static class DebugMenuListener : public SDLEventListener
{
public:
    bool OnSDLEvent(SDL_Event* event) override
    {
        if (event->type == SDL_EVENT_KEY_DOWN && !event->key.repeat)
        {
            g_isKeyPressed |= event->key.key == SDLK_F5;
            g_isLevelKeyPressed |= event->key.key == SDLK_F6;
        }

        return false;
    }
}
g_debugMenuListener{};

static Sonicteam::DocMarathonState* GetDoc()
{
    const auto pApp = AppMarathonRecomp::GetInstance();

    return pApp ? static_cast<Sonicteam::DocMarathonState*>(pApp->m_pDoc.get()) : nullptr;
}

static Sonicteam::GameImp* GetStageGame()
{
    const auto pGame = GetDoc() ? AppMarathonRecomp::GetInstance()->GetGame() : nullptr;

    return pGame && pGame->m_State == Sonicteam::GameImp::GameState_Stage && !AppMarathonRecomp::ms_IsLoading ? pGame : nullptr;
}

static const char* GetSwitch(bool value)
{
    return value ? "On" : "Off";
}

static Row MakeSwitch(const char* pName, const char* pAbout, bool* pValue, bool isInverted = false)
{
    return { pName, pAbout, [=](int) { *pValue = !*pValue; }, [=]() { return GetSwitch(*pValue != isInverted); } };
}

static Row MakeCheat(const char* pName, const char* pAbout, ConfigDef<bool>* pDef)
{
    g_cheats.push_back({ pDef, pDef->Value });

    return MakeSwitch(pName, pAbout, &pDef->Value);
}

// For things that only make sense while playing.
static Row MakeAction(const char* pName, const char* pAbout, std::function<void(Sonicteam::GameImp*)> action)
{
    return { pName, pAbout, [=](int)
    {
        if (const auto pGame = GetStageGame())
            action(pGame);
        else
            g_notice = "You need to be in a stage for this.";
    }};
}

static void Build()
{
    static constexpr const char* s_speeds[] = { "100%", "75%", "50%", "25%" };

    Page main{ "MAIN MENU" };
    main.Rows.push_back({ "Player", "Invincible, flying, moon jump and more.", nullptr, nullptr, 1 });
    main.Rows.push_back({ "World", "Slow motion and what is on the screen.", nullptr, nullptr, 2 });
    main.Rows.push_back({ "Position", "Remember a place and jump back to it.", nullptr, nullptr, 3 });
    main.Rows.push_back({ "Level select", "Start any stage with any character.", [](int)
    {
        if (LevelSelect::IsSceneRunning())
        {
            g_notice = SCENE_NOTICE;
            return;
        }

        DebugMenu::s_isVisible = false;
        LevelSelect::Open();
    }});
    main.Rows.push_back({ "Restart the stage", "Starts the stage from the level select again.", [](int)
    {
        if (LevelSelect::IsSceneRunning())
            g_notice = SCENE_NOTICE;
        else if (LevelSelect::CanRestart())
            LevelSelect::Restart();
        else
            g_notice = "This only works with a stage from the level select.";
    }});
    main.Rows.push_back({ "Go to the title screen", "What you did since the last save is lost.", [](int)
    {
        if (LevelSelect::IsSceneRunning())
        {
            g_notice = SCENE_NOTICE;
            return;
        }

        DebugMenu::s_isVisible = false;
        LevelSelect::GoToTitle();
    }});

    Page player{ "PLAYER" };
    player.Parent = 0;
    player.Rows.push_back(MakeCheat("Invincible", "Enemies can't hurt you.", &Config::AlwaysHaveInvincibility));
    player.Rows.push_back(MakeCheat("High speed", "As fast as with the speed item, all the time.", &Config::AlwaysHaveHighSpeed));
    player.Rows.push_back({ "Fly", "Left stick to move, RT up, LT down, hold X to go faster.", [](int) { g_isFlying = !g_isFlying; g_flyingActor = 0; }, []() { return GetSwitch(g_isFlying); } });
    player.Rows.push_back(MakeSwitch("Moon jump", "Hold the jump button to rise.", &g_isMoonJump));
    player.Rows.push_back(MakeSwitch("Full action gauge", "Sonic's gauge never runs out.", &g_isGaugeFull));
    player.Rows.push_back(MakeAction("Get 100 rings", "Up to 999.", [](Sonicteam::GameImp* pGame)
    {
        pGame->m_PlayerData[0].RingCount = std::min<uint32_t>(pGame->m_PlayerData[0].RingCount + 100, 999);
        g_notice = "You have 100 more rings.";
    }));
    player.Rows.push_back(MakeAction("Get 99 lives", "So that you can try things out.", [](Sonicteam::GameImp* pGame)
    {
        pGame->m_PlayerData[0].LifeCount = 99;
        g_notice = "You have 99 lives.";
    }));

    Page world{ "WORLD" };
    world.Parent = 0;
    world.Rows.push_back({ "Game speed", "Slow motion.", [](int way) { g_speed = (g_speed + (way < 0 ? 3 : 1)) % 4; }, []() { return s_speeds[g_speed]; } });
    world.Rows.push_back(MakeSwitch("Hide the display", "For taking pictures.", &AppMarathonRecomp::ms_RenderUI, true));
    world.Rows.push_back(MakeSwitch("Show frame rate", "In a corner of the screen.", &Config::ShowFPS.Value));

    Page position{ "POSITION" };
    position.Parent = 0;
    position.Rows.push_back(MakeAction("Remember this place", "Then you can jump back to it.", [](Sonicteam::GameImp*)
    {
        std::copy(std::begin(g_position), std::end(g_position), g_savedPosition);
        g_savedArea = "set";
        g_notice = "Remembered.";
    }));
    position.Rows.push_back(MakeAction("Go back there", "Only works in the same area.", [](Sonicteam::GameImp*)
    {
        if (g_savedArea.empty())
            g_notice = "Remember a place first.";
        else
            g_isGoingBack = true;
    }));
    position.Rows.push_back(MakeSwitch("Show position", "Useful for reporting a problem.", &g_isPositionShown));

    g_pages = { std::move(main), std::move(player), std::move(world), std::move(position) };
}

static void Move(int way)
{
    auto& page = g_pages[g_page];
    const auto count = int(page.Rows.size());

    page.Current = (page.Current + way + count) % count;
    page.First = std::clamp(page.First, std::max(0, page.Current - VISIBLE_ROWS + 1), page.Current);
    g_notice.clear();

    Game_PlaySound("move");
}

static void Press(uint32_t pressed)
{
    auto& page = g_pages[g_page];
    auto& row = page.Rows[page.Current];

    if (pressed & MenuInput::Up)
    {
        Move(-1);
    }
    else if (pressed & MenuInput::Down)
    {
        Move(1);
    }
    else if (pressed & MenuInput::Back)
    {
        Game_PlaySound("window_close");
        g_notice.clear();

        if (page.Parent < 0)
            DebugMenu::s_isVisible = false;
        else
            g_page = page.Parent;
    }
    else if ((pressed & MenuInput::Go) || ((pressed & (MenuInput::Left | MenuInput::Right)) && row.State))
    {
        Game_PlaySound("deside");
        g_notice.clear();

        if (row.Page >= 0)
            g_page = row.Page;
        else
            row.Act((pressed & MenuInput::Left) ? -1 : 1);

        if (row.State)
            LOGFN("[Debug menu] {}: {}", row.Name, row.State());
        else
            LOGFN("[Debug menu] {}", row.Name);
    }
}

static void UpdateSpeed(Sonicteam::DocMarathonState* pDoc)
{
    static constexpr float s_factors[] = { 1.0f, 0.75f, 0.5f, 0.25f };

    // The game never goes further in one frame than this, which makes it slower.
    if (g_speed != 0 && GetStageGame())
    {
        if (!g_isTimeChanged)
            g_normalTimeStep = pDoc->m_MaxTimeStep;

        const auto frameTime = float(std::clamp(AppMarathonRecomp::ms_DeltaTime, 1.0 / 240.0, 1.0 / 30.0));

        g_isTimeChanged = true;
        pDoc->m_MaxTimeStep = frameTime * s_factors[g_speed];
    }
    else if (g_isTimeChanged)
    {
        g_isTimeChanged = false;
        pDoc->m_MaxTimeStep = g_normalTimeStep;
    }
}

void DebugMenu::Update()
{
    const auto pDoc = GetDoc();

    if (!pDoc || !ImGui::GetCurrentContext())
        return;

    if (g_pages.empty())
        Build();

    const auto isMenuOpen = s_isVisible || LevelSelect::s_isVisible;
    const auto held = MenuInput::GetHeld(LevelSelect::s_isVisible, isMenuOpen);
    const auto pressed = g_input.Update(held, ImGui::GetTime());
    const auto isSticksPressed = (pressed & MenuInput::Sticks) != 0;
    const auto isKeyPressed = std::exchange(g_isKeyPressed, false);
    const auto isLevelKeyPressed = std::exchange(g_isLevelKeyPressed, false);
    const auto wasLevelSelectVisible = LevelSelect::s_isVisible;

    if (wasLevelSelectVisible)
    {
        if (isSticksPressed || isLevelKeyPressed)
            LevelSelect::Close();
    }
    else if (Config::DebugMenu && (isKeyPressed || isSticksPressed) && !OptionsMenu::s_isVisible)
    {
        s_isVisible = !s_isVisible;
        g_time = ImGui::GetTime();
        g_notice.clear();
        Game_PlaySound(s_isVisible ? "window_open" : "window_close");
        LOGFN("[Debug menu] {}", s_isVisible ? "Opened" : "Closed");
    }
    else if (Config::LevelSelect && (isLevelKeyPressed || (isSticksPressed && !Config::DebugMenu)))
    {
        s_isVisible = false;
        LevelSelect::Open();
    }
    else if (s_isVisible)
    {
        Press(pressed);
    }

    if (AppMarathonRecomp::ms_IsLoading)
    {
        g_savedArea.clear();
        g_flyingActor = 0;
    }

    LevelSelect::Update(held);
    UpdateSpeed(pDoc);
}

void DebugMenu::FilterInput(XAMINPUT_GAMEPAD& pad)
{
    static constexpr uint16_t MENU_BUTTONS = XAMINPUT_GAMEPAD_DPAD_UP | XAMINPUT_GAMEPAD_DPAD_DOWN | XAMINPUT_GAMEPAD_DPAD_LEFT | XAMINPUT_GAMEPAD_DPAD_RIGHT |
        XAMINPUT_GAMEPAD_A | XAMINPUT_GAMEPAD_B | XAMINPUT_GAMEPAD_LEFT_THUMB | XAMINPUT_GAMEPAD_RIGHT_THUMB;

    if (LevelSelect::IsBlockingInput())
    {
        pad = {};
        return;
    }

    if (s_isVisible)
    {
        g_filter = MENU_BUTTONS;

        // Enter and Escape can stand for these.
        const auto pKeys = SDL_GetKeyboardState(nullptr);

        if (pKeys[SDL_SCANCODE_RETURN] || pKeys[SDL_SCANCODE_ESCAPE] || pKeys[SDL_SCANCODE_BACKSPACE])
            g_filter |= XAMINPUT_GAMEPAD_START | XAMINPUT_GAMEPAD_BACK;
    }
    else
    {
        // A button that closed the menu counts for the game after it was let go.
        g_filter &= pad.wButtons;
    }

    pad.wButtons &= ~g_filter;
}

void DebugMenu::BeforePlayerUpdate(Sonicteam::Player::Object* pPlayer, const Sonicteam::SoX::Input::PadState& rPadState, double deltaTime)
{
    const auto pPosture = pPlayer->m_spPostureControl.get();

    if (!pPosture)
        return;

    if (g_isGaugeFull && pPlayer->GetPlayerType() == Sonicteam::Player::Object::PlayerType_Sonic)
    {
        if (const auto pGauge = static_cast<Sonicteam::Player::SonicGauge*>(pPlayer->m_spGauge.get()))
            pGauge->m_Value = pGauge->m_Max;
    }

    if (std::exchange(g_isGoingBack, false))
    {
        pPosture->m_Position.X = g_savedPosition[0];
        pPosture->m_Position.Y = g_savedPosition[1];
        pPosture->m_Position.Z = g_savedPosition[2];
        pPosture->m_ForwardSpeed = 0.0f;
        pPosture->m_VerticalSpeed = 0.0f;
        g_flyingActor = 0;
        g_notice = "You are back.";
    }

    if (g_isFlying)
    {
        if (g_flyingActor != pPlayer->m_ActorID)
        {
            g_flyingActor = pPlayer->m_ActorID;
            g_flyPosition[0] = pPosture->m_Position.X;
            g_flyPosition[1] = pPosture->m_Position.Y;
            g_flyPosition[2] = pPosture->m_Position.Z;
        }

        float forwardX = 0.0f;
        float forwardZ = 1.0f;

        // Forward is where the camera looks.
        if (const auto spCamera = GetDoc()->GetCamera(Sonicteam::SoX::Scenery::CameraType_Main))
        {
            const auto& view = static_cast<Sonicteam::SoX::Scenery::CameraImp*>(spCamera.get())->m_ViewMatrix;
            const float x = -view.M[0][2];
            const float z = -view.M[2][2];
            const auto length = sqrtf(x * x + z * z);

            if (length > 0.001f)
            {
                forwardX = x / length;
                forwardZ = z / length;
            }
        }

        // The game turns the stick around.
        const float side = -rPadState.LeftStickX;
        const float ahead = -rPadState.LeftStickY;
        const auto up = (rPadState.IsDown(Sonicteam::SoX::Input::PadButton_RightTrigger) ? 1.0f : 0.0f) - (rPadState.IsDown(Sonicteam::SoX::Input::PadButton_LeftTrigger) ? 1.0f : 0.0f);
        const auto distance = float(deltaTime) * (rPadState.IsDown(Sonicteam::SoX::Input::PadButton_West) ? 9000.0f : 3000.0f);

        g_flyPosition[0] += (forwardX * ahead - forwardZ * side) * distance;
        g_flyPosition[1] += up * distance;
        g_flyPosition[2] += (forwardZ * ahead + forwardX * side) * distance;

        pPosture->m_Position.X = g_flyPosition[0];
        pPosture->m_Position.Y = g_flyPosition[1];
        pPosture->m_Position.Z = g_flyPosition[2];
        pPosture->m_ForwardSpeed = 0.0f;
        pPosture->m_VerticalSpeed = 0.0f;
    }
    else if (g_isMoonJump && rPadState.IsDown(Sonicteam::SoX::Input::PadButton_South))
    {
        pPosture->m_VerticalSpeed = 1200.0f;
    }
}

void DebugMenu::AfterPlayerUpdate(Sonicteam::Player::Object* pPlayer)
{
    const auto pPosture = pPlayer->m_spPostureControl.get();

    if (!pPosture)
        return;

    if (g_isFlying && g_flyingActor == pPlayer->m_ActorID)
    {
        pPosture->m_Position.X = g_flyPosition[0];
        pPosture->m_Position.Y = g_flyPosition[1];
        pPosture->m_Position.Z = g_flyPosition[2];
    }

    g_position[0] = pPosture->m_Position.X;
    g_position[1] = pPosture->m_Position.Y;
    g_position[2] = pPosture->m_Position.Z;
    g_forwardSpeed = pPosture->m_ForwardSpeed;
}

void DebugMenu::SwapTemporarySettings()
{
    for (auto& cheat : g_cheats)
        std::swap(cheat.Saved, cheat.pDef->Value);
}

void DebugMenu::Draw()
{
    auto drawList = ImGui::GetBackgroundDrawList();
    const auto fontSize = Scale(20, true);

    if (g_isPositionShown && GetStageGame())
    {
        const auto text = fmt::format("{:.0f}  {:.0f}  {:.0f}   speed {:.0f}", g_position[0], g_position[1], g_position[2], g_forwardSpeed);

        DrawTextWithShadow(g_pFntRodin, fontSize, { g_horzCentre + Scale(48, true), ImGui::GetIO().DisplaySize.y - g_vertCentre - Scale(48, true) }, IM_COL32_WHITE, text.c_str());
    }

    if (!s_isVisible)
        return;

    const auto& page = g_pages[g_page];
    const auto count = int(page.Rows.size());
    const auto visible = std::min(count, VISIBLE_ROWS);
    const auto motion = float(ComputeMotion(g_time, 0, 8));

    const auto width = Scale(390, true);
    const auto headerHeight = Scale(56, true);
    const auto titleHeight = Scale(30, true);
    const auto rowHeight = Scale(35, true);
    const auto padding = Scale(12, true);

    // Next to the score, rings and lives, which are on the left.
    const auto x = ImGui::GetIO().DisplaySize.x - g_horzCentre - Scale(40, true) * motion - width * motion;
    auto y = g_vertCentre + Scale(52, true);

    const auto drawText = [&](const ImFont* pFont, float size, float textX, float textY, ImU32 colour, const std::string& text)
    {
        SetShaderModifier(IMGUI_SHADER_MODIFIER_LOW_QUALITY_TEXT);
        drawList->AddText(pFont, size, { textX, textY }, colour, text.c_str());
        SetShaderModifier(IMGUI_SHADER_MODIFIER_NONE);
    };

    const auto getWidth = [&](const std::string& text) { return g_pFntRodin->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, text.c_str()).x; };

    drawList->AddRectFilledMultiColor({ x, y }, { x + width, y + headerHeight }, IM_COL32(172, 14, 14, 255), IM_COL32(236, 82, 0, 255), IM_COL32(196, 40, 0, 255), IM_COL32(120, 6, 6, 255));
    drawText(g_pFntNewRodin, Scale(30, true), x + padding, y + Scale(9, true), IM_COL32_WHITE, "DEBUG MENU");
    y += headerHeight;

    const auto place = fmt::format("{} / {}", page.Current + 1, count);
    drawList->AddRectFilled({ x, y }, { x + width, y + titleHeight }, IM_COL32(0, 8, 28, 240));
    drawText(g_pFntRodin, Scale(17, true), x + padding, y + Scale(4, true), IM_COL32(112, 250, 255, 255), page.Name);
    drawText(g_pFntRodin, Scale(17, true), x + width - padding - g_pFntRodin->CalcTextSizeA(Scale(17, true), FLT_MAX, 0.0f, place.c_str()).x, y + Scale(4, true), IM_COL32(112, 250, 255, 255), place);
    y += titleHeight;

    drawList->AddRectFilledMultiColor({ x, y }, { x + width, y + rowHeight * visible }, IM_COL32(0, 28, 74, 205), IM_COL32(0, 28, 74, 205), IM_COL32(0, 12, 38, 225), IM_COL32(0, 12, 38, 225));

    for (int i = page.First; i < page.First + visible; i++)
    {
        const auto& row = page.Rows[i];
        const auto isCurrent = i == page.Current;
        const auto textY = y + Scale(5, true);
        const auto colour = isCurrent ? IM_COL32(0, 16, 48, 255) : IM_COL32_WHITE;

        if (isCurrent)
            drawList->AddRectFilledMultiColor({ x, y }, { x + width, y + rowHeight }, IM_COL32(255, 255, 255, 245), IM_COL32(150, 236, 255, 245), IM_COL32(120, 220, 255, 245), IM_COL32(225, 248, 255, 245));

        drawText(g_pFntRodin, fontSize, x + padding, textY, colour, row.Name);

        if (row.State)
        {
            const auto state = row.State();
            const auto text = isCurrent ? "< " + state + " >" : state;
            const auto stateColour = isCurrent ? colour : state == "Off" ? IM_COL32(150, 175, 205, 255) : IM_COL32(112, 250, 255, 255);

            drawText(g_pFntRodin, fontSize, x + width - padding - getWidth(text), textY, stateColour, text);
        }
        else if (row.Page >= 0)
        {
            drawText(g_pFntRodin, fontSize, x + width - padding - getWidth(">"), textY, colour, ">");
        }

        y += rowHeight;
    }

    const auto& about = g_notice.empty() ? page.Rows[page.Current].About : g_notice;
    const auto aboutSize = Scale(17, true);
    const auto aboutHeight = g_pFntRodin->CalcTextSizeA(aboutSize, FLT_MAX, width - padding * 2, about.c_str()).y;

    drawList->AddRectFilled({ x, y }, { x + width, y + Scale(2, true) }, IM_COL32(236, 82, 0, 255));
    y += Scale(2, true);
    drawList->AddRectFilled({ x, y }, { x + width, y + aboutHeight + Scale(14, true) }, IM_COL32(0, 8, 28, 240));

    SetShaderModifier(IMGUI_SHADER_MODIFIER_LOW_QUALITY_TEXT);
    drawList->AddText(g_pFntRodin, aboutSize, { x + padding, y + Scale(6, true) }, IM_COL32_WHITE, about.c_str(), nullptr, width - padding * 2);
    SetShaderModifier(IMGUI_SHADER_MODIFIER_NONE);
}
