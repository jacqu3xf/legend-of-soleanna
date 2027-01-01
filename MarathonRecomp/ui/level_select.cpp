#include "level_select.h"
#include <api/Marathon.h>
#include <os/logger.h>
#include <patches/aspect_ratio_patches.h>
#include <ui/button_window.h>
#include <ui/common_menu.h>
#include <ui/imgui_utils.h>
#include <ui/menu_input.h>
#include <ui/options_menu.h>
#include <user/config.h>
#include <app.h>
#include <exports.h>

static constexpr int VISIBLE_TABS = 8;
static constexpr int VISIBLE_ROWS = 8;

// Only for this file: the other menu has types with the same names.
namespace
{
struct Row
{
    std::string Name;
    std::string About;
    std::function<void()> Act;
};

struct Tab
{
    std::string Name;
    std::string About;
    std::vector<Row> Rows;
};
}

static CommonMenu g_menu{};
static std::vector<Tab> g_tabs{};
static std::vector<std::string> g_stages{};
static int g_tab{};
static int g_row{};
static int g_firstTab{};
static int g_firstRow{};
static bool g_isInRows{};
static bool g_isClosing{};
static bool g_wasPaused{};
static bool g_isBlocking{};
static bool g_isTitleNext{};
static MenuInput g_input{};
static double g_time{};
static double g_cursorTime{};
static double g_arrowsTime{};
static ImVec2 g_mouse{};
static std::string g_next{};
static std::string g_last{};


static Sonicteam::DocMarathonState* GetDoc()
{
    const auto pApp = AppMarathonRecomp::GetInstance();

    return pApp ? static_cast<Sonicteam::DocMarathonState*>(pApp->m_pDoc.get()) : nullptr;
}

static const char* GetPlace(const std::string& name)
{
    static constexpr std::pair<const char*, const char*> s_places[] =
    {
        { "wvo", "Wave Ocean" }, { "dtd", "Dusty Desert" }, { "wap", "White Acropolis" }, { "csc", "Crisis City" }, { "flc", "Flame Core" }, { "rct", "Radical Train" },
        { "tpj", "Tropical Jungle" }, { "kdv", "Kingdom Valley" }, { "aqa", "Aquatic Base" }, { "end", "End of the World" }, { "twn", "Soleanna" }
    };

    for (const auto& [pKey, pName] : s_places)
    {
        if (name.starts_with(std::string(pKey) + "/"))
            return pName;
    }

    return "Boss battles";
}

static std::string GetStageName(const std::string& name)
{
    static constexpr std::pair<const char*, const char*> s_bosses[] =
    {
        { "eCerberus_sonic", "Egg Cerberus (Sonic)" }, { "eCerberus_shadow", "Egg Cerberus (Shadow)" }, { "eGenesis_sonic", "Egg Genesis (Sonic)" }, { "eGenesis_silver", "Egg Genesis (Silver)" }, { "eWyvern_sonic", "Egg Wyvern (Sonic)" },
        { "iblis01", "Iblis, first battle (Silver)" }, { "secondiblis_sonic", "Iblis, second battle (Sonic)" }, { "secondiblis_shadow", "Iblis, second battle (Shadow)" }, { "thirdiblis_silver", "Iblis, last battle (Silver)" },
        { "firstmefiress_shadow", "Mephiles, first battle (Shadow)" }, { "firstmefiress_omega", "Mephiles, first battle (Omega)" }, { "secondmefiress_shadow", "Mephiles, second battle (Shadow)" },
        { "boss/sonic_vs_silver", "Sonic against Silver" }, { "boss/silver_vs_sonic", "Silver against Sonic" }, { "boss/shadow_vs_silver", "Shadow against Silver" }, { "boss/silver_vs_shadow", "Silver against Shadow" }
    };

    for (const auto& [pKey, pName] : s_bosses)
    {
        if (name == pKey)
            return pName;
    }

    // Such as "csc/silver/f1"
    const auto first = name.find('/');
    const auto second = name.find('/', first + 1);

    if (first == std::string::npos || second == std::string::npos)
        return name;

    auto who = name.substr(first + 1, second - first - 1);
    auto part = name.substr(second + 1);

    who[0] = toupper(who[0]);
    part[0] = toupper(part[0]);

    if (name.starts_with("twn/"))
        return who + ", " + (part == "A" ? "Castle Town" : part == "B" ? "New City" : "Forest");

    return who + ", part " + part;
}

static int GetOrder(const std::string& name)
{
    static constexpr const char* s_order[] = { "sonic", "shadow", "silver", "tails", "knuckles", "amy", "rouge", "omega", "blaze" };

    for (int i = 0; i < std::size(s_order); i++)
    {
        if (name.find(std::string("/") + s_order[i] + "/") != std::string::npos)
            return i;
    }

    return int(std::size(s_order));
}

void LevelSelect::Close()
{
    if (!s_isVisible || g_isClosing)
        return;

    g_isClosing = true;
    g_time = ImGui::GetTime();
    ButtonWindow::Close();

    if (const auto pDoc = GetDoc(); pDoc && !g_wasPaused)
        pDoc->SetPause(false);
}

static void Build()
{
    static constexpr std::pair<std::string_view, const char*> s_missions[] =
    {
#include <patches/debug_stages.inc>
    };

    struct Stage { std::string Name, Mission; };
    std::vector<Stage> stages{};

    for (const auto& [name, pMission] : s_missions)
        stages.push_back({ std::string(name), pMission });

    std::stable_sort(stages.begin(), stages.end(), [](const Stage& a, const Stage& b) { return GetOrder(a.Name) < GetOrder(b.Name); });

    for (const auto pPlace : { "Wave Ocean", "Dusty Desert", "White Acropolis", "Crisis City", "Flame Core", "Radical Train", "Tropical Jungle", "Kingdom Valley", "Aquatic Base", "End of the World", "Soleanna", "Boss battles" })
    {
        Tab tab{ pPlace, "Choose a character and where to start." };

        for (const auto& stage : stages)
        {
            if (strcmp(GetPlace(stage.Name), pPlace) != 0)
                continue;

            const auto path = fmt::format("{}:scripts/mission/{}.lua", stage.Name, stage.Mission);

            g_stages.push_back(path);
            tab.Rows.push_back({ GetStageName(stage.Name), "Your story save stays as it is.", [path]() { g_next = path; } });
        }

        g_tabs.push_back(std::move(tab));
    }
}

// Runs between two frames, where the game isn't doing anything with the current stage.
static void StartStage(const std::string& path)
{
    const auto pDoc = GetDoc();

    LOGFN("[Level select] Starting {}", path);

    LevelSelect::s_isSession = true;
    g_last = path;
    pDoc->SetPause(false);

    static auto s_pName = static_cast<char*>(Guest_New(256));
    strncpy(s_pName, path.c_str(), 255);
    s_pName[255] = 0;

    // The game's own way into a stage. It goes back to the title screen after it.
    GuestToHostFunction<void>(static_cast<Sonicteam::DocMarathonState::Vftable*>(pDoc->m_pVftable.get())->fpChangeArea, pDoc, s_pName);
    pDoc->SetDocState(GuestToHostFunction<Sonicteam::DocState*>(0x821611D0));
}

// Automated tests: SOLEANNA_TEST_STAGES="first step seconds" goes through the stages of the menu.
static void UpdateTest()
{
    static const char* s_pTest = std::getenv("SOLEANNA_TEST_STAGES");
    static int s_index{ -1 };
    static int s_step{ 1 };
    static double s_seconds{ 12 };
    static double s_nextTime{};
    static bool s_wasLoading{};

    if (!s_pTest || !*s_pTest || !g_next.empty())
        return;

    // Real time: the time of the game goes faster while its window is minimized.
    const auto time = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();

    if (AppMarathonRecomp::ms_IsLoading)
    {
        s_wasLoading = true;
        return;
    }

    // Every stage gets the same time after it has been loaded.
    if (std::exchange(s_wasLoading, false) && s_index >= 0 && s_nextTime != DBL_MAX)
        s_nextTime = time + s_seconds;

    if (s_index == -1)
    {
        s_index = 0;
        sscanf(s_pTest, "%d %d %lf", &s_index, &s_step, &s_seconds);
        s_nextTime = time + 8;
    }

    if (time < s_nextTime)
        return;

    // One stage by name, such as "wvo/sonic/a:scripts/mission/0001/mission.lua".
    if (strchr(s_pTest, ':'))
    {
        g_next = s_pTest;
        s_nextTime = DBL_MAX;
        s_index = INT_MIN / 2;
        return;
    }

    if (s_index >= int(g_stages.size()))
    {
        LOGN("[Level select] Test finished");
        AppMarathonRecomp::Exit();
        s_nextTime = DBL_MAX;
        return;
    }

    LOGFN("[Level select] Test {}", s_index);
    g_next = g_stages[s_index];
    s_index += s_step;
    s_nextTime = time + s_seconds + 5;
}

static void MoveTo(int tab, int row, bool isInRows)
{
    if (tab == g_tab && row == g_row && isInRows == g_isInRows)
        return;

    if (tab != g_tab)
        g_firstRow = 0;

    g_tab = tab;
    g_row = row;
    g_isInRows = isInRows;
    g_firstTab = std::clamp(g_firstTab, std::max(0, g_tab - VISIBLE_TABS + 1), g_tab);
    g_firstRow = std::clamp(g_firstRow, std::max(0, g_row - VISIBLE_ROWS + 1), g_row);
    g_cursorTime = ImGui::GetTime();

    Game_PlaySound("move");
}

static void Go()
{
    if (!g_isInRows)
    {
        Game_PlaySound("main_deside");
        g_isInRows = true;
        g_row = 0;
        g_firstRow = 0;
        g_cursorTime = ImGui::GetTime();
        return;
    }

    Game_PlaySound("deside");
    g_tabs[g_tab].Rows[g_row].Act();
}

static void Back()
{
    Game_PlaySound("window_close");

    if (g_isInRows)
        g_isInRows = false;
    else
        LevelSelect::Close();
}

static void UpdateButtons(uint32_t pressed)
{
    const auto tabCount = int(g_tabs.size());
    const auto rowCount = int(g_tabs[g_tab].Rows.size());

    if (pressed & (MenuInput::Up | MenuInput::Down))
    {
        const auto way = (pressed & MenuInput::Up) ? -1 : 1;

        if (g_isInRows)
            MoveTo(g_tab, (g_row + way + rowCount) % rowCount, true);
        else
            MoveTo((g_tab + way + tabCount) % tabCount, 0, false);
    }
    else if (pressed & MenuInput::Back)
    {
        Back();
    }
    else if ((pressed & MenuInput::Go) || ((pressed & MenuInput::Right) && !g_isInRows))
    {
        Go();
    }
    else if ((pressed & MenuInput::Left) && g_isInRows)
    {
        MoveTo(g_tab, 0, false);
    }
}

void LevelSelect::Open()
{
    const auto pDoc = GetDoc();

    if (!pDoc || s_isVisible || AppMarathonRecomp::ms_IsLoading || AppMarathonRecomp::ms_IsSaving || OptionsMenu::s_isVisible)
        return;

    if (IsSceneRunning())
    {
        Game_PlaySound("cannot_deside");
        return;
    }

    LOGN("[Level select] Opened");

    g_menu = CommonMenu("LEVEL SELECT", "", true);
    g_menu.Open();
    g_wasPaused = (pDoc->m_UpdateFlags.get() & Sonicteam::DocMarathonImp::UpdateFlags_Pause) != 0;
    g_isClosing = false;
    g_isBlocking = true;
    g_time = ImGui::GetTime();
    g_cursorTime = g_time;
    g_arrowsTime = g_time;
    g_mouse = ImGui::GetIO().MousePos;
    s_isVisible = true;
    pDoc->SetPause(true);
    Game_PlaySound("window_open");
}

// The game doesn't clean up a scene that is cut off: the stage after it would start without a player.
bool LevelSelect::IsSceneRunning()
{
    const auto pGame = AppMarathonRecomp::GetInstance()->GetGame();

    return pGame && (pGame->m_State == Sonicteam::GameImp::GameState_Event || pGame->m_State == Sonicteam::GameImp::GameState_Movie);
}

bool LevelSelect::CanRestart()
{
    return !g_last.empty();
}

void LevelSelect::Restart()
{
    g_next = g_last;
}

void LevelSelect::GoToTitle()
{
    g_isTitleNext = true;
}

void LevelSelect::Update(uint32_t held)
{
    const auto pDoc = GetDoc();

    if (g_tabs.empty())
        Build();

    static const bool s_isTest = std::getenv("SOLEANNA_TEST_STAGES") != nullptr;

    if (s_isTest)
        UpdateTest();

    const auto pressed = g_input.Update(held, ImGui::GetTime());

    if (s_isVisible && !g_isClosing)
        UpdateButtons(pressed);

    // The button that closed the menu isn't for the game either.
    if (!s_isVisible && held == 0)
        g_isBlocking = false;

    if (AppMarathonRecomp::ms_IsLoading || AppMarathonRecomp::ms_IsSaving || IsSceneRunning())
        return;

    if (!g_next.empty())
    {
        const auto next = std::exchange(g_next, {});

        Close();
        StartStage(next);
    }
    else if (std::exchange(g_isTitleNext, false))
    {
        LOGN("[Level select] Going to the title screen");
        pDoc->SetPause(false);
        pDoc->SetDocState(GuestToHostFunction<Sonicteam::DocState*>(0x82161150));
    }
}

bool LevelSelect::IsBlockingInput()
{
    return g_isBlocking;
}

static bool IsUnderMouse(const ImVec2& min, const ImVec2& max)
{
    const auto& mouse = ImGui::GetIO().MousePos;

    return mouse.x >= min.x && mouse.x < max.x && mouse.y >= min.y && mouse.y < max.y;
}

void LevelSelect::Draw()
{
    if (!s_isVisible)
        return;

    auto drawList = ImGui::GetBackgroundDrawList();
    auto& io = ImGui::GetIO();
    auto& res = io.DisplaySize;

    ImVec2 min = { g_horzCentre, g_vertCentre };
    ImVec2 max = { res.x - min.x, res.y - min.y };

    const auto alpha = float(ComputeLinearMotion(g_time, 0, 10, g_isClosing));
    const auto top = IM_COL32(0, 103, 255, 195 * alpha);
    const auto bottom = IM_COL32(0, 41, 100, 215 * alpha);

    drawList->AddRectFilledMultiColor({ 0.0f, g_vertCentre }, { res.x, res.y - g_vertCentre }, top, top, bottom, bottom);

    if (g_isClosing)
    {
        if (g_menu.Close() >= 1.0)
        {
            s_isVisible = false;
            return;
        }
    }
    else
    {
        DrawArrows({ 0, 0 }, res, g_arrowsTime);
        ButtonWindow::Open("Button_SelectBack", false);
    }

    const auto isMouseMoved = fabs(io.MousePos.x - g_mouse.x) + fabs(io.MousePos.y - g_mouse.y) > 2.0f;
    const auto isClicked = !g_isClosing && ImGui::IsMouseClicked(ImGuiMouseButton_Left);

    if (isMouseMoved)
        g_mouse = io.MousePos;

    const auto white = IM_COL32(255, 255, 255, 255 * alpha);
    const auto& tab = g_tabs[g_tab];

    // Places
    for (int i = g_firstTab; i < std::min(int(g_tabs.size()), g_firstTab + VISIBLE_TABS); i++)
    {
        const auto isCurrent = i == g_tab;
        const auto uvs = PIXELS_TO_UV_COORDS(1024, 1024, 443, isCurrent ? 524 : 579, 560, 47);

        ImVec2 tabMin = { min.x + Scale(-28, true), min.y + Scale(147 + 48 * (i - g_firstTab), true) };
        ImVec2 tabMax = { tabMin.x + Scale(560, true), tabMin.y + Scale(47, true) };

        SetHorizontalGradient(tabMin, tabMax, white, IM_COL32_WHITE_TRANS);
        drawList->AddImage(g_upTexMainMenu7.get(), tabMin, tabMax, GET_UV_COORDS(uvs));
        ResetGradient();

        if (isCurrent && !g_isInRows)
            DrawArrowCursor({ tabMin.x + Scale(80, true), tabMin.y + Scale(8, true) }, g_cursorTime, true, false, g_isClosing);

        SetShaderModifier(IMGUI_SHADER_MODIFIER_LOW_QUALITY_TEXT);
        drawList->AddText(g_pFntRodin, g_fntRodinSize, { tabMin.x + Scale(129, true), tabMin.y + Scale(6, true) }, white, g_tabs[i].Name.c_str());
        SetShaderModifier(IMGUI_SHADER_MODIFIER_NONE);

        if (!g_isClosing && IsUnderMouse(tabMin, { min.x + Scale(400, true), tabMax.y }))
        {
            if (isClicked)
            {
                MoveTo(i, 0, false);
                Go();
            }
            else if (isMouseMoved && !g_isInRows)
            {
                MoveTo(i, 0, false);
            }

            if (io.MouseWheel != 0.0f)
                MoveTo(std::clamp(g_tab - int(io.MouseWheel > 0 ? 1 : -1), 0, int(g_tabs.size()) - 1), 0, false);
        }
    }

    // What is in the chosen place
    ImVec2 boxMin = { min.x + Scale(470, true), min.y + Scale(142, true) };
    ImVec2 boxMax = { max.x - Scale(64, true), min.y + Scale(536, true) };

    drawList->AddRectFilledMultiColor(boxMin, boxMax, IM_COL32(0, 16, 44, 175 * alpha), IM_COL32(0, 16, 44, 175 * alpha), IM_COL32(0, 8, 26, 215 * alpha), IM_COL32(0, 8, 26, 215 * alpha));
    drawList->AddRect(boxMin, boxMax, IM_COL32(255, 255, 255, 90 * alpha), 0.0f, 0, Scale(1.5f, true));

    const auto rowCount = int(tab.Rows.size());

    for (int i = g_firstRow; i < std::min(rowCount, g_firstRow + VISIBLE_ROWS); i++)
    {
        const auto& row = tab.Rows[i];
        const auto isCurrent = g_isInRows && i == g_row;

        ImVec2 rowMin = { boxMin.x + Scale(12, true), boxMin.y + Scale(11 + 47 * (i - g_firstRow), true) };
        ImVec2 rowMax = { boxMax.x - Scale(26, true), rowMin.y + Scale(43, true) };

        drawList->AddRectFilledMultiColor(rowMin, rowMax, isCurrent ? IM_COL32(20, 130, 225, 235 * alpha) : IM_COL32(0, 0, 8, 150 * alpha), IM_COL32(0, 40, 100, (isCurrent ? 90 : 20) * alpha),
            IM_COL32(0, 40, 100, (isCurrent ? 90 : 20) * alpha), isCurrent ? IM_COL32(8, 84, 170, 235 * alpha) : IM_COL32(0, 0, 8, 150 * alpha));

        if (isCurrent)
            DrawArrowCursor({ rowMin.x + Scale(8, true), rowMin.y + Scale(5, true) }, g_cursorTime, true, false, g_isClosing);

        const auto textY = rowMin.y + Scale(4, true);

        SetShaderModifier(IMGUI_SHADER_MODIFIER_LOW_QUALITY_TEXT);
        drawList->AddText(g_pFntRodin, g_fntRodinSize, { rowMin.x + Scale(56, true), textY }, white, row.Name.c_str());

        SetShaderModifier(IMGUI_SHADER_MODIFIER_NONE);

        if (!g_isClosing && IsUnderMouse(rowMin, rowMax))
        {
            if (isMouseMoved || isClicked)
                MoveTo(g_tab, i, true);

            if (isClicked)
                Go();

            if (io.MouseWheel != 0.0f)
                MoveTo(g_tab, std::clamp(g_row - int(io.MouseWheel > 0 ? 1 : -1), 0, rowCount - 1), true);
        }
    }

    // How far the list goes on
    if (rowCount > VISIBLE_ROWS)
    {
        const auto height = boxMax.y - boxMin.y - Scale(24, true);
        const auto x = boxMax.x - Scale(16, true);
        const auto y = boxMin.y + Scale(12, true) + height * g_firstRow / rowCount;

        drawList->AddRectFilled({ x, y }, { x + Scale(6, true), y + height * VISIBLE_ROWS / rowCount }, IM_COL32(112, 250, 255, 170 * alpha), Scale(3, true));
    }

    g_menu.SetDescription(g_isInRows ? g_tabs[g_tab].Rows[g_row].About : g_tabs[g_tab].About, false);
    g_menu.Draw();
}
