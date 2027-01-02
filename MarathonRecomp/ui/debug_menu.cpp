#include "debug_menu.h"
#include <hid/hid.h>
#include <os/logger.h>
#include <patches/partner_swap.h>
#include <patches/playground.h>
#include <patches/script_patches.h>
#include <patches/game_room_patches.h>
#include <patches/aspect_ratio_patches.h>
#include <ui/debug_lists.h>
#include <ui/imgui_utils.h>
#include <ui/level_select.h>
#include <ui/menu_input.h>
#include <ui/options_menu.h>
#include <user/config.h>
#include <app.h>
#include <exports.h>
#include <sdl_listener.h>

using namespace DebugLists;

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
static uint16_t g_filter{};
static double g_time{};
static double g_rowTime{};
static int g_startCharacter{};
static int g_startMode{};
static int g_partner{ 3 };
static int g_enemyCount{ 1 };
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

static int AddPage(const std::string& name, int parent)
{
    const auto index = int(g_pages.size());
    Page page{};

    page.Name = name;
    page.Parent = parent;

    for (auto& c : page.Name)
        c = char(toupper(c));

    g_pages.push_back(std::move(page));

    if (parent >= 0)
        g_pages[parent].Rows.push_back({ name, "", nullptr, nullptr, index });

    return index;
}

static Row MakeStart(const std::string& name, std::function<void()> start)
{
    return { name, "", [=](int)
    {
        if (LevelSelect::IsSceneRunning())
        {
            g_notice = SCENE_NOTICE;
            return;
        }

        DebugMenu::s_isVisible = false;
        start();
    }};
}

static Row MakeCharacter()
{
    static constexpr int COUNT = int(std::size(LevelSelect::CHARACTERS));

    return { "Character", "", [](int way) { g_startCharacter = (g_startCharacter + way + COUNT) % COUNT; }, []() { return LevelSelect::CHARACTERS[g_startCharacter]; } };
}

static Row MakeSlider(const char* pName, const char* pAbout, int* pValue, int low, int high, int step)
{
    return { pName, pAbout, [=](int way) { *pValue = std::clamp(*pValue + way * step, low, high); }, [=]() { return fmt::format("{}%", *pValue); } };
}

// The menu stays open, so one after the other can be tried.
static Row MakeTry(const std::string& name, const char* pAbout, std::function<std::string()> act)
{
    return { name, pAbout, [=](int) { g_notice = LevelSelect::IsSceneRunning() ? SCENE_NOTICE : act(); } };
}

static void BuildModels(int player)
{
    const auto models = AddPage("Model Swap", player);

    for (const auto& list : MODEL_LISTS)
    {
        const auto page = AddPage(list.pName, models);

        for (const auto& model : list.Models)
            g_pages[page].Rows.push_back(MakeTry(model.pName, model.pAbout, [=]() { return Playground::SwapModel(model.pFile, model.IsSuper); }));
    }
}

static void BuildAI()
{
    static constexpr int COUNT = int(std::size(LevelSelect::CHARACTERS));

    const auto ai = AddPage("AI", 0);
    const auto enemies = AddPage("Spawn Enemies", ai);
    const auto partners = AddPage("Partners", ai);

    for (const auto& list : ENEMY_LISTS)
    {
        const auto page = AddPage(list.pName, enemies);

        g_pages[page].Rows.push_back({ "How Many", "", [](int way) { g_enemyCount = (g_enemyCount - 1 + way + 5) % 5 + 1; }, []() { return fmt::format("{}", g_enemyCount); } });

        for (const auto& enemy : list.Enemies)
            g_pages[page].Rows.push_back(MakeTry(enemy.pName, "", [=]() { return Playground::SpawnEnemy(enemy.pType, enemy.Number, enemy.pScript, g_enemyCount); }));
    }

    g_pages[partners].Rows.push_back({ "Character", "", [](int way) { g_partner = (g_partner + way + COUNT) % COUNT; }, []() { return LevelSelect::CHARACTERS[g_partner]; } });
    g_pages[partners].Rows.push_back(MakeTry("Spawn", "Two at most. LB switches to them, like to any partner.", []()
    {
        std::string file = LevelSelect::CHARACTERS[g_partner];
        file[0] = char(tolower(file[0]));

        return Playground::SpawnPartner(file == "sonic" ? "sonic_new" : file);
    }));
    g_pages[partners].Rows.push_back(MakeTry("Remove", "", []() { return Playground::RemovePartners(); }));

    g_pages[ai].Rows.push_back(MakeSwitch("Freeze Enemies", "", &Playground::s_areEnemiesFrozen));
    g_pages[ai].Rows.push_back(MakeTry("Clear Spawned", "", []() { return Playground::ClearSpawned(); }));
}

static void BuildCamera()
{
    const auto camera = AddPage("Camera", 0);

    g_pages[camera].Rows.push_back({ "View", "Free moves like Fly: sticks to move and look, RT and LT for up and down, hold X to go faster.", [](int way) { Playground::s_view = (Playground::s_view + way + Playground::View_Count) % Playground::View_Count; }, []() { return Playground::VIEWS[Playground::s_view]; } });
    g_pages[camera].Rows.push_back(MakeSlider("Field of View", "", &Playground::s_fov, 40, 180, 5));
    g_pages[camera].Rows.push_back(MakeSlider("Distance", "", &Playground::s_distance, 40, 300, 10));
    g_pages[camera].Rows.push_back({ "Reset", "", [](int)
    {
        Playground::s_view = Playground::View_Normal;
        Playground::s_fov = Playground::s_distance = 100;
    } });
}

static void BuildAnimations()
{
    const auto animations = AddPage("Animations", 0);

    g_pages[animations].Rows.push_back(MakeTry("Reset", "Gives you back control.", []() { return Playground::ResetAnimation(); }));

    for (const auto& list : ANIMATION_LISTS)
    {
        const auto page = AddPage(list.pName, animations);

        for (const auto& animation : list.Animations)
            g_pages[page].Rows.push_back(MakeTry(animation.pName, "", [=]() { return Playground::PlayAnimation(animation.pFile); }));
    }

}

static void BuildLevelSelect()
{
    const auto select = AddPage("Level Select", 0);
    const auto stages = AddPage("Stages", select);

    for (const auto& stage : LevelSelect::GetStages())
    {
        const auto page = AddPage(stage.pName, stages);

        if (strcmp(stage.pKey, "end") != 0)
        {
            g_pages[page].Rows.push_back(MakeCharacter());
            g_pages[page].Rows.push_back({ "Mode", "", [](int way) { g_startMode = (g_startMode + way + 3) % 3; }, []() { return LevelSelect::MODES[g_startMode]; } });
        }

        for (const auto& section : stage.Sections)
            g_pages[page].Rows.push_back(MakeStart(section.pName, [&stage, &section]() { LevelSelect::StartSection(stage.pKey, section.Letter, LevelSelect::CHARACTERS[g_startCharacter], g_startMode); }));
    }

    const auto bosses = AddPage("Boss Battles", select);

    for (const auto& boss : LevelSelect::GetBosses())
    {
        const std::string name = boss.pName;
        const auto isOwnerKnown = !*boss.pOwner || name.find(" VS ") != std::string::npos;

        g_pages[bosses].Rows.push_back(MakeStart(isOwnerKnown ? name : fmt::format("{} ({})", name, boss.pOwner), [&boss]() { LevelSelect::StartBoss(boss); }));
    }

    const auto towns = AddPage("Hub Worlds", select);

    g_pages[towns].Rows.push_back(MakeCharacter());

    for (const auto& [letter, pName] : { std::pair{ 'a', "Castle Town" }, std::pair{ 'b', "New City" }, std::pair{ 'c', "Forest" } })
        g_pages[towns].Rows.push_back(MakeStart(pName, [letter]() { LevelSelect::StartTown(letter, LevelSelect::CHARACTERS[g_startCharacter]); }));

    const auto missions = AddPage("Missions", select);

    for (const auto pCharacter : { "Sonic", "Shadow", "Silver" })
    {
        const auto page = AddPage(pCharacter, missions);

        for (const auto& mission : LevelSelect::GetMissions(pCharacter))
            g_pages[page].Rows.push_back(MakeStart(mission.pTitle, [mission]() { LevelSelect::StartMission(mission); }));
    }

    g_pages[select].Rows.push_back(MakeStart("Restart", []()
    {
        if (LevelSelect::CanRestart())
            LevelSelect::Restart();
    }));
}

static void Build()
{
    static constexpr const char* s_speeds[] = { "100%", "75%", "50%", "25%" };

    AddPage("Main Menu", -1);

    const auto playerPage = AddPage("Player", 0);
    BuildModels(playerPage);
    BuildLevelSelect();
    BuildAI();
    BuildCamera();
    BuildAnimations();
    const auto worldPage = AddPage("World", 0);
    const auto objectPage = AddPage("Spawn Objects", worldPage);

    for (const auto& object : OBJECTS)
        g_pages[objectPage].Rows.push_back(MakeTry(object.pName, "", [=]() { return Playground::SpawnObject(object.pType, object.pValues); }));

    const auto positionPage = AddPage("Position", 0);

    g_pages[0].Rows.push_back(MakeStart("Title Screen", []() { LevelSelect::GoToTitle(); }));

    auto& player = g_pages[playerPage];
    player.Rows.push_back(MakeCheat("Invincible", "", &Config::AlwaysHaveInvincibility));
    player.Rows.push_back(MakeCheat("Super Speed", "", &Config::AlwaysHaveHighSpeed));
    player.Rows.push_back({ "Fly", "RT to go up, LT to go down, hold X to go faster.", [](int) { g_isFlying = !g_isFlying; Playground::s_isNoClip = false; g_flyingActor = 0; }, []() { return GetSwitch(g_isFlying); } });
    player.Rows.push_back({ "No Clip", "Goes through everything, like the Free camera.", [](int) { Playground::s_isNoClip = !Playground::s_isNoClip; g_isFlying = false; }, []() { return GetSwitch(Playground::s_isNoClip); } });
    player.Rows.push_back(MakeSwitch("Moon Jump", "", &g_isMoonJump));
    player.Rows.push_back(MakeSwitch("Infinite Gauge", "", &g_isGaugeFull));
    player.Rows.push_back(MakeAction("+100 Rings", "", [](Sonicteam::GameImp* pGame)
    {
        pGame->m_PlayerData[0].RingCount = std::min<uint32_t>(pGame->m_PlayerData[0].RingCount + 100, 999);
    }));
    player.Rows.push_back(MakeAction("99 Lives", "", [](Sonicteam::GameImp* pGame)
    {
        pGame->m_PlayerData[0].LifeCount = 99;
    }));

    auto& world = g_pages[worldPage];
    world.Rows.push_back({ "Game Speed", "", [](int way) { g_speed = (g_speed + (way < 0 ? 3 : 1)) % 4; }, []() { return s_speeds[g_speed]; } });
    world.Rows.push_back(MakeSwitch("Hide HUD", "", &AppMarathonRecomp::ms_RenderUI, true));
    world.Rows.push_back(MakeSwitch("Show FPS", "", &Config::ShowFPS.Value));

    auto& position = g_pages[positionPage];
    position.Rows.push_back(MakeAction("Save Position", "", [](Sonicteam::GameImp*)
    {
        std::copy(std::begin(g_position), std::end(g_position), g_savedPosition);
        g_savedArea = "set";
        g_notice = "Saved.";
    }));
    position.Rows.push_back(MakeAction("Load Position", "", [](Sonicteam::GameImp*)
    {
        if (g_savedArea.empty())
            g_notice = "Save one first.";
        else
            g_isGoingBack = true;
    }));
    position.Rows.push_back(MakeSwitch("Show Position", "", &g_isPositionShown));
}

static void Move(int way)
{
    auto& page = g_pages[g_page];
    const auto count = int(page.Rows.size());

    page.Current = (page.Current + way + count) % count;
    page.First = std::clamp(page.First, std::max(0, page.Current - VISIBLE_ROWS + 1), page.Current);
    g_notice.clear();
    g_rowTime = ImGui::GetTime();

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
        Game_PlaySound("main_deside");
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

    const auto held = MenuInput::GetHeld(false, s_isVisible);
    const auto pressed = g_input.Update(held, ImGui::GetTime());
    const auto isSticksPressed = (pressed & MenuInput::Sticks) != 0;
    const auto isKeyPressed = std::exchange(g_isKeyPressed, false);

    if (Config::DebugMenu && (isKeyPressed || isSticksPressed) && !OptionsMenu::s_isVisible)
    {
        s_isVisible = !s_isVisible;
        g_time = ImGui::GetTime();
        g_rowTime = g_time;
        g_notice.clear();
        Game_PlaySound(s_isVisible ? "window_open" : "window_close");
        LOGFN("[Debug menu] {}", s_isVisible ? "Opened" : "Closed");
    }
    else if (s_isVisible)
    {
        Press(pressed);
    }

    if (AppMarathonRecomp::ms_IsLoading)
    {
        g_savedArea.clear();
        g_flyingActor = 0;
        Playground::Reset();
    }

    LevelSelect::Update();
    UpdateSpeed(pDoc);
}

void DebugMenu::FilterInput(XAMINPUT_GAMEPAD& pad)
{
    Playground::FilterInput(pad);

    static constexpr uint16_t MENU_BUTTONS = XAMINPUT_GAMEPAD_DPAD_UP | XAMINPUT_GAMEPAD_DPAD_DOWN | XAMINPUT_GAMEPAD_DPAD_LEFT | XAMINPUT_GAMEPAD_DPAD_RIGHT |
        XAMINPUT_GAMEPAD_A | XAMINPUT_GAMEPAD_B | XAMINPUT_GAMEPAD_LEFT_THUMB | XAMINPUT_GAMEPAD_RIGHT_THUMB;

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

// The speed of a player belongs to the scripts of the physics mod, so these things happen there.
static void UpdateScripts(const Sonicteam::SoX::Input::PadState& rPadState)
{
    static std::string s_last{};
    static uint32_t s_frame{};

    const auto isRising = g_isMoonJump && !g_isFlying && rPadState.IsDown(Sonicteam::SoX::Input::PadButton_South);
    const auto values = fmt::format("Soleanna.gauge, Soleanna.fly, Soleanna.rise = {}, {}, {}", g_isGaugeFull, g_isFlying || Playground::s_isNoClip, isRising);

    // A new stage has new scripts, so tell them again from time to time.
    if (values != s_last || (s_frame++ % 30 == 0 && (g_isGaugeFull || g_isFlying || Playground::s_isNoClip || isRising)))
    {
        if (ScriptPatches::Run(values))
            s_last = values;
    }
}

void DebugMenu::BeforePlayerUpdate(Sonicteam::Player::Object* pPlayer, const Sonicteam::SoX::Input::PadState& rPadState, double deltaTime)
{
    const auto pPosture = pPlayer->m_spPostureControl.get();

    if (!pPosture)
        return;

    UpdateScripts(rPadState);
    ScriptPatches::Update();
    GameRoomPatches::Update();
    Playground::Update(pPlayer, deltaTime);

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
            const float x = -view.M[2][0];
            const float z = -view.M[2][2];
            const auto length = sqrtf(x * x + z * z);

            if (length > 0.001f)
            {
                forwardX = x / length;
                forwardZ = z / length;
            }
        }

        // The game turns the stick upside down.
        const float side = rPadState.LeftStickX;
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
}

void DebugMenu::AfterPlayerUpdate(Sonicteam::Player::Object* pPlayer)
{
    GameRoomPatches::AfterPlayerUpdate(pPlayer);
    const auto pPosture = pPlayer->m_spPostureControl.get();

    if (!pPosture)
        return;

    if (g_isFlying)
    {
        // The walls of the stage stop the player here.
        g_flyPosition[0] = pPosture->m_Position.X;
        g_flyPosition[1] = pPosture->m_Position.Y;
        g_flyPosition[2] = pPosture->m_Position.Z;
    }

    Playground::AfterPlayerUpdate(pPlayer);

    g_position[0] = pPosture->m_Position.X;
    g_position[1] = pPosture->m_Position.Y;
    g_position[2] = pPosture->m_Position.Z;
    g_forwardSpeed = pPosture->m_ForwardSpeed;
}

bool DebugMenu::IsNoClip()
{
    return Playground::s_isNoClip;
}

void DebugMenu::SwapTemporarySettings()
{
    for (auto& cheat : g_cheats)
        std::swap(cheat.Saved, cheat.pDef->Value);
}

void DebugMenu::Draw()
{
    GameRoomPatches::Draw();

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

        const auto nameEnd = x + width - padding - (row.Page >= 0 ? Scale(24, true) : 0.0f);

        if (!row.State && getWidth(row.Name) > nameEnd - x - padding)
        {
            SetShaderModifier(IMGUI_SHADER_MODIFIER_LOW_QUALITY_TEXT);
            DrawTextWithMarquee(g_pFntRodin, fontSize, { x + padding, textY }, { x + padding, y }, { nameEnd, y + rowHeight }, colour, row.Name.c_str(), g_rowTime, 0.8, isCurrent ? Scale(110, true) : 0.0f);
            SetShaderModifier(IMGUI_SHADER_MODIFIER_NONE);
        }
        else
        {
            drawText(g_pFntRodin, fontSize, x + padding, textY, colour, row.Name);
        }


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

    drawList->AddRectFilled({ x, y }, { x + width, y + Scale(2, true) }, IM_COL32(236, 82, 0, 255));
    y += Scale(2, true);

    if (about.empty())
        return;

    const auto aboutSize = Scale(17, true);
    const auto aboutHeight = g_pFntRodin->CalcTextSizeA(aboutSize, FLT_MAX, width - padding * 2, about.c_str()).y;

    drawList->AddRectFilled({ x, y }, { x + width, y + aboutHeight + Scale(14, true) }, IM_COL32(0, 8, 28, 240));

    SetShaderModifier(IMGUI_SHADER_MODIFIER_LOW_QUALITY_TEXT);
    drawList->AddText(g_pFntRodin, aboutSize, { x + padding, y + Scale(6, true) }, IM_COL32_WHITE, about.c_str(), nullptr, width - padding * 2);
    SetShaderModifier(IMGUI_SHADER_MODIFIER_NONE);
}
