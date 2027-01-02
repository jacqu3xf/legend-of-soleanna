#include "level_select.h"
#include <api/Marathon.h>
#include <os/logger.h>
#include <patches/playground.h>
#include <patches/script_patches.h>
#include <user/config.h>
#include <app.h>

namespace
{
struct StageSection
{
    int Mode;
    const char* pStage;
    const char* pRoute;
    char Letter;
    const char* pArea;
    const char* pTerrain;
    const char* pLayout;
    const char* pMission;
    const char* pPath;
};

using TownMission = LevelSelect::Mission;

#include <patches/level_select_data.inc>

struct Start
{
    std::string Path;
    std::string Mission;
    std::string Character;
};
}

static Start g_next{};
static Start g_last{};
static bool g_isTitleNext{};

static Sonicteam::DocMarathonState* GetDoc()
{
    const auto pApp = AppMarathonRecomp::GetInstance();

    return pApp ? static_cast<Sonicteam::DocMarathonState*>(pApp->m_pDoc.get()) : nullptr;
}

// The sections have the names of their songs in the Audio Room.
const std::vector<LevelSelect::Stage>& LevelSelect::GetStages()
{
    static const std::vector<Stage> s_stages
    {
        { "wvo", "Wave Ocean", { { 'a', "The Water's Edge" }, { 'b', "The Inlet" } } },
        { "dtd", "Dusty Desert", { { 'a', "Quicksand" }, { 'b', "The Ruins" } } },
        { "wap", "White Acropolis", { { 'a', "Snowy Peak" }, { 'b', "The Base" } } },
        { "csc", "Crisis City", { { 'a', "The Flame" }, { 'b', "Skyscraper" }, { 'c', "Highway" }, { 'd', "Restored Section" }, { 'e', "Whirlwind" }, { 'f', "Tornado" } } },
        { "flc", "Flame Core", { { 'a', "Volcano" }, { 'b', "The Cavern" } } },
        { "rct", "Radical Train", { { 'a', "The Abandoned Mine" }, { 'b', "The Chase" } } },
        { "tpj", "Tropical Jungle", { { 'a', "The Jungle" }, { 'b', "The Swamp" }, { 'c', "The Ruins" } } },
        { "kdv", "Kingdom Valley", { { 'a', "Wind" }, { 'd', "Lakeside" }, { 'c', "Water" }, { 'b', "The Castle" } } },
        { "aqa", "Aquatic Base", { { 'a', "Level 1" }, { 'b', "Level 2" } } },
        { "end", "End of the World", { { 'a', "Tails | Yellow" }, { 'b', "Omega | Green" }, { 'c', "Knuckles | Light Blue" }, { 'd', "Silver | White" }, { 'e', "Rouge | Purple" }, { 'f', "Amy | Blue" }, { 'g', "Shadow | Red" } } }
    };

    return s_stages;
}

const std::vector<LevelSelect::Boss>& LevelSelect::GetBosses()
{
    static const std::vector<Boss> s_bosses
    {
        { "Sonic", "Egg Cerberus", "eCerberus_sonic", "2000/mission_2011" },
        { "Sonic", "Sonic VS Silver", "boss/sonic_vs_silver", "2000/mission_2031" },
        { "Sonic", "Iblis - Phase 2", "secondiblis_sonic", "2000/mission_2071" },
        { "Sonic", "Egg Genesis", "eGenesis_sonic", "2000/mission_2091" },
        { "Sonic", "Egg Wyvern", "eWyvern_sonic", "2000/mission_20E1" },
        { "Shadow", "Egg Cerberus", "eCerberus_shadow", "2100/mission_2111" },
        { "Shadow", "Iblis - Phase 2", "secondiblis_shadow", "2100/mission_2151" },
        { "Shadow", "Mephiles - Phase 1", "firstmefiress_shadow", "2100/mission_2171" },
        { "Shadow", "Shadow VS Silver", "boss/shadow_vs_silver", "2100/mission_2191" },
        { "Shadow", "Mephiles - Phase 2", "secondmefiress_shadow", "2100/mission_21D1" },
        { "Silver", "Iblis - Phase 1", "iblis01", "2200/mission_2211" },
        { "Silver", "Silver VS Sonic", "boss/silver_vs_sonic", "2200/mission_2251" },
        { "Silver", "Egg Genesis", "eGenesis_silver", "2200/mission_2271" },
        { "Silver", "Silver VS Shadow", "boss/silver_vs_shadow", "2200/mission_2291" },
        { "Silver", "Iblis - Phase 3", "thirdiblis_silver", "2200/mission_22D1" },
        { "", "Solaris - Phase 1", "solaris01", "2300/mission_2311" },
        { "", "Solaris - Phase 2", "solaris02", "2300/mission_2311" }
    };

    return s_bosses;
}

std::vector<LevelSelect::Mission> LevelSelect::GetMissions(const char* pCharacter)
{
    const auto number = strcmp(pCharacter, "Sonic") == 0 ? '0' : strcmp(pCharacter, "Shadow") == 0 ? '1' : '2';
    std::vector<Mission> missions{};

    for (const auto& mission : s_townMissions)
    {
        if (mission.pFolder[1] == number)
            missions.push_back(mission);
    }

    return missions;
}

static std::string ToLower(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return char(tolower(c)); });

    return text;
}

static const char* GetTeam(const std::string& character)
{
    return character == "sonic" || character == "tails" || character == "knuckles" ? "sonic" : character == "shadow" || character == "rouge" || character == "omega" ? "shadow" : "silver";
}

static std::string MakeStart(const char* pMission, const char* pArea, const char* pTerrain, const char* pLayout, const char* pPath = "*")
{
    // What moves along a path needs the right file, or the game crashes.
    const auto path = strcmp(pPath, "*") == 0 ? std::string() : fmt::format("g_mission_information.mission_path_default = {}\n", *pPath ? fmt::format("\"{}\"", pPath) : "nil");

    return fmt::format("script.reload(\"scripts/mission/{}.lua\")\n"
        "g_mission_information.mission_area = \"{}\"\n"
        "g_mission_information.mission_terrain = \"{}\"\n"
        "g_mission_information.mission_set_default = \"{}\"\n"
        "g_mission_information.mission_event_start = \"\"\n"
        // Everything from the shop. None of this gets saved.
        "local start = main\n"
        "function main(mission)\n"
        "  for flag = 6000, 6020 do SetGlobalFlag(mission, flag, 1) end\n"
        "  if start ~= nil then start(mission) end\n"
        "end\n", pMission, pArea, pTerrain, pLayout) + path;
}

static std::string GetCarrier(const char* pArea)
{
    return fmt::format("{}:{}", pArea, ScriptPatches::MISSION);
}

void LevelSelect::StartSection(const std::string& stage, char letter, const std::string& name, int mode)
{
    const auto character = ToLower(name);
    const StageSection* pBest{};
    int bestScore = -1;

    // Their own way through the stage, or the one of their team, or any other way that has this section.
    for (const auto& section : s_sections)
    {
        if (stage != section.pStage || letter != section.Letter)
            continue;

        const auto score = (section.Mode == mode ? 8 : section.Mode == 0 ? 0 : -8) + (character == section.pRoute ? 4 : strcmp(GetTeam(character), section.pRoute) == 0 ? 3 : strcmp(section.pRoute, "sonic") == 0 ? 1 : 0);

        if (score > bestScore)
        {
            pBest = &section;
            bestScore = score;
        }
    }

    if (!pBest)
        return;

    auto mission = MakeStart(pBest->pMission, pBest->pArea, pBest->pTerrain, pBest->pLayout, pBest->pPath);

    // The next sections of the hard mode get their own layouts too.
    if (pBest->Mode == 1)
    {
        mission += "local layouts = {\n";

        for (const auto& [pStory, pHard] : s_hardLayouts)
            mission += fmt::format("[\"{}\"] = \"{}\",\n", pStory, pHard);

        mission += "}\nlocal change = ChangeArea\nfunction ChangeArea(mission, area)\n"
            "  local layout = g_mission_information.mission_set_default\n"
            "  g_mission_information.mission_set_default = layouts[layout] or layout\n"
            "  return change(mission, area)\nend\n";
    }

    // The sections at the end of the world choose the character themselves.
    g_next = { GetCarrier(pBest->pArea), mission, stage == "end" ? "" : character };
}

void LevelSelect::StartTown(char letter, const std::string& name)
{
    const auto character = ToLower(name);
    const std::string team = GetTeam(character);

    // What the town is like when the story is over. There are no scenes, and the way to the other parts of it is open.
    const auto pMission = team == "sonic" ? "0015" : team == "shadow" ? "0110" : "0212";
    const auto area = fmt::format("twn/{}/{}", team, letter);

    const auto mission = MakeStart(fmt::format("{}/mission", pMission).c_str(), area.c_str(), fmt::format("stage/twn/{}/", letter).c_str(), fmt::format("scripts/mission/{}/set_mission_{}{}.XML", pMission, pMission, letter).c_str()) +
        fmt::format("g_mission_information.mission_startup = \"\"\ng_mission_information.mission_area_text = \"msg_solleanna_{}\"\n", letter);

    g_next = { GetCarrier(area.c_str()), mission, character };
}

void LevelSelect::StartBoss(const Boss& rBoss)
{
    // The mission starts with the first battle.
    if (strcmp(rBoss.pArea, "solaris02") == 0)
        g_next = { GetCarrier(rBoss.pArea), MakeStart(rBoss.pMission, rBoss.pArea, "stage/boss/solaris_last/", "scripts/mission/0301/set_solaris02_super3.XML"), "" };
    else
        g_next = { fmt::format("{}:scripts/mission/{}.lua", rBoss.pArea, rBoss.pMission), "", "" };
}

void LevelSelect::StartMission(const Mission& rMission)
{
    g_next = { fmt::format("{}:scripts/mission/{}/mission.lua", rMission.pArea, rMission.pFolder), "", "" };
}

// Runs between two frames, where the game isn't doing anything with the current stage.
static void StartStage(const Start& rStart)
{
    const auto pDoc = GetDoc();

    LOGFN("[Level select] Starting {} {}", rStart.Path, rStart.Character);

    Playground::ForgetModel();
    LevelSelect::s_isSession = true;
    ScriptPatches::SetMission(rStart.Mission);
    ScriptPatches::SetCharacter(rStart.Character);
    g_last = rStart;
    pDoc->SetPause(false);

    // The DLC brings its own general scripts, which stay open after the main menu and don't fit these stages.
    // The game opens them again on its way to the main menu.
    if (const auto pDownloads = pDoc->GetDownloadContext())
    {
        for (auto& spArchive : pDownloads->m_ArcHandles)
            spArchive.Reset();
    }

    static auto s_pName = static_cast<char*>(Guest_New(256));
    strncpy(s_pName, rStart.Path.c_str(), 255);
    s_pName[255] = 0;

    // The game's own way into a stage. It goes back to the title screen after it.
    GuestToHostFunction<void>(static_cast<Sonicteam::DocMarathonState::Vftable*>(pDoc->m_pVftable.get())->fpChangeArea, pDoc, s_pName);
    pDoc->SetDocState(GuestToHostFunction<Sonicteam::DocState*>(0x821611D0));
}

// Automated tests, one after the other, such as "stage wvo b Tails 0; town b Silver; boss 3; mission 1001; twn/sonic/b:scripts/mission/0007/mission.lua".
// "all first step" goes through everything.
static std::vector<std::string> GetTests(const char* pText)
{
    std::vector<std::string> tests{};
    int first{};
    int step{ 1 };

    if (sscanf(pText, "all %d %d", &first, &step) < 1)
    {
        std::istringstream stream(pText);

        for (std::string test; std::getline(stream, test, ';');)
            tests.push_back(test.substr(test.find_first_not_of(' ')));

        return tests;
    }

    std::vector<std::string> all{};

    for (const auto& stage : LevelSelect::GetStages())
    {
        for (const auto& section : stage.Sections)
        {
            for (int mode = 0; mode < (strcmp(stage.pKey, "end") == 0 ? 1 : 3); mode++)
            {
                for (const auto pCharacter : LevelSelect::CHARACTERS)
                {
                    if (const auto isMain = strcmp(GetTeam(ToLower(pCharacter)), ToLower(pCharacter).c_str()) == 0; (mode == 0 || isMain) && (strcmp(stage.pKey, "end") != 0 || strcmp(pCharacter, "Sonic") == 0))
                        all.push_back(fmt::format("stage {} {} {} {}", stage.pKey, section.Letter, pCharacter, mode));
                }
            }
        }
    }

    for (const auto letter : { 'a', 'b', 'c' })
    {
        for (const auto pCharacter : LevelSelect::CHARACTERS)
            all.push_back(fmt::format("town {} {}", letter, pCharacter));
    }

    for (int i = 0; i < int(LevelSelect::GetBosses().size()); i++)
        all.push_back(fmt::format("boss {}", i));

    for (const auto& mission : s_townMissions)
        all.push_back(fmt::format("mission {}", mission.pFolder));

    for (int i = first; i < int(all.size()); i += step)
        tests.push_back(all[i]);

    return tests;
}

static void UpdateTest(const char* pText)
{
    static const auto s_tests = GetTests(pText);
    static const double s_wait = std::getenv("SOLEANNA_TEST_WAIT") ? atof(std::getenv("SOLEANNA_TEST_WAIT")) : 12;
    static size_t s_index{};
    static double s_nextTime{};
    static bool s_wasLoading{};

    // Real time: the time of the game goes faster while its window is minimized.
    const auto time = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();

    if (s_nextTime == 0)
        s_nextTime = time + 8;

    if (AppMarathonRecomp::ms_IsLoading)
    {
        s_wasLoading = true;
        return;
    }

    // Every stage gets the same time after it has been loaded.
    if (std::exchange(s_wasLoading, false) && s_index > 0)
        s_nextTime = time + s_wait;

    if (time < s_nextTime || !g_next.Path.empty() || LevelSelect::IsSceneRunning())
        return;

    if (s_index >= s_tests.size())
    {
        if (s_index++ == s_tests.size() && s_tests.size() > 1)
        {
            LOGN("[Level select] Test finished");

            if (strncmp(pText, "all", 3) == 0)
                AppMarathonRecomp::Exit();
        }

        return;
    }

    const auto& test = s_tests[s_index++];
    std::istringstream words(test);
    std::string kind, place, letter, character;
    int mode{};

    LOGFN("[Level select] Test: {}", test);
    s_nextTime = time + s_wait + 10;
    words >> kind;

    if (kind == "stage" && words >> place >> letter >> character >> mode)
        LevelSelect::StartSection(place, letter[0], character, mode);
    else if (kind == "town" && words >> letter >> character)
        LevelSelect::StartTown(letter[0], character);
    else if (kind == "boss" && words >> mode)
        LevelSelect::StartBoss(LevelSelect::GetBosses()[mode]);
    else if (kind == "mission" && words >> place)
    {
        for (const auto& mission : s_townMissions)
        {
            if (place == mission.pFolder)
                LevelSelect::StartMission(mission);
        }
    }
    else if (kind.find(':') != std::string::npos)
        g_next = { kind, "", "" };
}

// The game doesn't clean up a scene that is cut off: the stage after it would start without a player.
bool LevelSelect::IsSceneRunning()
{
    const auto pGame = AppMarathonRecomp::GetInstance()->GetGame();

    return pGame && (pGame->m_State == Sonicteam::GameImp::GameState_Event || pGame->m_State == Sonicteam::GameImp::GameState_Movie);
}

// Some missions begin where the player stands when they accept them. Started from here, they would begin in the sea.
bool LevelSelect::GetStart(float& x, float& y, float& z)
{
    struct Place { float SeaX, SeaZ, X, Y, Z; };

    static constexpr Place s_places[] =
    {
        { 6293, -17780, 15074, 201, 4647 },    // Castle Town, Sonic
        { 39609, 36191, -13984, 1, 2799 },     // New City, Sonic
        { 16939, 21245, -13728, 1, 2865 },     // New City, Shadow and Silver
        { 40610, -59848, 54967, 4235, -71412 } // Forest
    };

    if (!s_isSession)
        return false;

    for (const auto& place : s_places)
    {
        if (std::abs(x - place.SeaX) < 50 && std::abs(z - place.SeaZ) < 50)
        {
            x = place.X;
            y = place.Y;
            z = place.Z;
            return true;
        }
    }

    return false;
}

bool LevelSelect::CanRestart()
{
    return !g_last.Path.empty();
}

void LevelSelect::Restart()
{
    g_next = g_last;
}

void LevelSelect::GoToTitle()
{
    g_isTitleNext = true;
}

void LevelSelect::Update()
{
    const auto pDoc = GetDoc();

    static const char* s_pTest = std::getenv("SOLEANNA_TEST_STAGES");

    if (s_pTest && *s_pTest)
        UpdateTest(s_pTest);

    if (AppMarathonRecomp::ms_IsLoading || AppMarathonRecomp::ms_IsSaving || IsSceneRunning())
        return;

    if (!g_next.Path.empty())
    {
        StartStage(std::exchange(g_next, {}));
    }
    else if (std::exchange(g_isTitleNext, false))
    {
        LOGN("[Level select] Going to the title screen");
        pDoc->SetPause(false);
        pDoc->SetDocState(GuestToHostFunction<Sonicteam::DocState*>(0x82161150));
    }
}
