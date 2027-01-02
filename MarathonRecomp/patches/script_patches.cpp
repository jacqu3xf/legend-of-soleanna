#include "script_patches.h"
#include <api/Marathon.h>
#include <os/logger.h>
#include <patches/playground.h>
#include <ui/debug_lists.h>
#include <ui/level_select.h>
#include <user/config.h>
#include <app.h>

static std::string g_mission{};
static std::string g_character{};
static uint32_t g_stageScripts{};
static bool g_isNewStage{};

// Commands for the debug menu. Khronos, which Legacy of Solaris needs, runs Custom.DebugSuite:Step in every frame.
static constexpr const char* STAGE_HELPERS = R"lua(
Soleanna = Soleanna or {}

function Soleanna.Recolour(name, is_super, is_guest)
  local hud, frame, icon = khronos.ui.NameToHUD(name)
  if hud == nil then return end
  if is_guest then name, hud, frame, icon = "sonic", "sonic", 0, 14 end
  if is_super then
    hud, frame, icon = "super", 3, ({ sonic = 10, shadow = 11, silver = 12 })[name] or 10
  elseif icon == 9 then
    icon = 14
  end
  local display = khronos.pointers.GetUIProject("maindisplay")
  if name ~= "knuckles" then
    -- The game leaves the gauge out for characters without one. Khronos brings it back like this after the snowboard.
    khronos.ui.ModifyKeyFrame(display, "power_bar_anime", "frame", 1)
    khronos.ui.ModifyKeyFrame(display, "power_bar_effect", "frame", 1)
    khronos.ui.ModifyKeyFrame(display, "bar_ue", "frame", 0)
    khronos.ui.ModifyKeyFrame(display, "custom_bar_anime", "frame", 0)
    khronos.ui.PlaySceneAnimation(display, "power_bar_anime", "power_anime_up")
  end
  if khronos.stage.GetCurrentStageName() == "Town" then
    -- Khronos would show the score and the time while the ring bank is empty.
    khronos.ui.ModifyKeyFrame(display, "power", "frame", frame)
    pcall(khronos.ui.ModifyKeyFrame, khronos.pointers.GetUIProject("towndisplay"), "ring", "frame", frame)
  else
    khronos.ui.SetHUDKeyFrame(frame)
  end
  khronos.ui.ModifySpriteIndex(display, "life", "character_icon", icon)
  khronos.ui.PlaySceneAnimation(display, "life", "in")
  khronos.ui.PlaySceneAnimation(display, "life_ber_anime", hud .. "_in")
end

function Soleanna.Swap(name, is_super, is_guest)
  if GetManagedFlag(g_flags.is_super) and ResetSuperAttributes ~= nil then pcall(ResetSuperAttributes) end
  khronos.player.Swap(name)
  if Custom.Physics ~= nil then Custom.Physics:RunPlayerSetup() end
  Soleanna.Recolour(khronos.player.GetName(), is_super, is_guest)
end

function Soleanna.Spawn(kind, values, x, y, z, angle)
  Game.NewActor(kind, values, { Position = Vector(x, y, z), Rotation = Vector(0, math.sin(angle / 2), 0, math.cos(angle / 2)) })
end

-- Plays an animation until the player does something, or until it gets another one.
function Soleanna.Animate(name)
  Soleanna.animation = name
  if name then
    khronos.physics.ResetPlayerSpeed()
    khronos.animation.SetAnimation(name)
  elseif khronos.player.IsGrounded() then
    khronos.player.SetState(StateID and StateID.WAIT or 0)
  end
end

function Soleanna.KeepAnimation()
  if not khronos.input.IsStickNeutral() or khronos.input.GetInput("a") or khronos.input.GetInput("x") then
    Soleanna.Animate(nil)
  elseif khronos.animation.GetAnimation() ~= Soleanna.animation then
    khronos.animation.SetAnimation(Soleanna.animation)
  end
end

-- Moves from the Game Room. The scripts of the physics mod are complete when the first frame runs.
function Soleanna.Install()
  if Soleanna.is_installed or ExecuteDropDash == nil or PlayerList == nil then return end
  Soleanna.is_installed = true
  local drop_dash = ExecuteDropDash
  function ExecuteDropDash()
    if Soleanna.drop_dash ~= false then drop_dash() end
  end
  for _, name in ipairs({ "Init", "Rolling" }) do
    local state = PlayerList.tails.states[name]
    local main = state.StateMain
    function state:StateMain()
      if Soleanna.tails_swipe ~= false then return main(self) end
      local get = khronos.input.GetInput
      khronos.input.GetInput = function(button, how)
        if button == "y" then return false end
        return get(button, how)
      end
      local ok, message = pcall(main, self)
      khronos.input.GetInput = get
      if not ok then error(message) end
    end
  end
end

-- Silver lifts off when he runs as fast as he can.
function Soleanna.SoftFlight(delta)
  local is_silver = khronos.player.GetName() == "silver"
  local flying = false
  if is_silver and Soleanna.silver_soft_flight ~= false and khronos.player.IsGrounded() and khronos.player.GetState() == StateID.RUN then
    local top = khronos.lua.GetPlayerLuaValue("c_run_speed_max")
    flying = khronos.physics.GetPlayerSpeed("x", false) >= top * 0.97 and not khronos.input.IsStickNeutral()
  end
  if flying then
    Soleanna.flight_time = (Soleanna.flight_time or 0) + delta
    if Soleanna.flight_time > 0.4 then
      Soleanna.is_soft_flight = true
      khronos.player.SetContextValue("IsEspEffect", true)
      khronos.animation.SetAnimation("fly")
      khronos.physics.SetPlayerSpeed("x", math.min(600, (Soleanna.flight_time - 0.4) * 1200), true)
    end
  else
    if Soleanna.is_soft_flight then
      Soleanna.is_soft_flight = false
      if is_silver then
        khronos.player.SetContextValue("IsEspEffect", false)
        if khronos.player.GetState() == StateID.RUN then khronos.player.SetState(StateID.WAIT) end
      end
    end
    Soleanna.flight_time = 0
  end
end

local step = Custom.DebugSuite.Step
function Custom.DebugSuite:Step(delta)
  step(self, delta)
  if Custom.Physics ~= nil then
    Soleanna.Install()
    Soleanna.SoftFlight(delta)
  end
  if Soleanna.animation then Soleanna.KeepAnimation() end
  if Soleanna.rise and not khronos.player.IsGrounded() then
    khronos.physics.SetPlayerSpeed("y", 1200)
    khronos.physics.SetAccumulatedGravity(0)
  end
  if Soleanna.fly then
    khronos.physics.ResetPlayerSpeed()
    khronos.physics.SetAccumulatedGravity(0)
  end
  if Soleanna.gauge then
    khronos.player.SetGaugeParameter("c_gauge_value", 100)
    local name = khronos.player.GetName()
    local character = PlayerList and PlayerList[name]
    if character and character.custom_gauge_params and character.custom_gauge_params.current_action_gauge then
      character.custom_gauge_params.current_action_gauge = 1
    end
  end
end
)lua";

static int LoadText(uint32_t state, const std::string& text, const char* pName)
{
    const auto pText = static_cast<char*>(Guest_New(text.size() + 1));
    const auto pChunk = static_cast<char*>(Guest_New(strlen(pName) + 1));

    memcpy(pText, text.c_str(), text.size() + 1);
    strcpy(pChunk, pName);

    const auto result = GuestToHostFunction<int>(0x825D6FB8, state, pText, uint32_t(text.size()), pChunk);

    Guest_Delete(pText);
    Guest_Delete(pChunk);

    return result;
}

static bool RunText(uint32_t state, const std::string& text, const char* pName)
{
    const auto pState = reinterpret_cast<lua50::lua_State*>(g_memory.Translate(state));
    const auto top = lua50::lua_gettop(pState);
    auto result = LoadText(state, text, pName);

    if (result == 0)
        result = lua50::lua_pcall(pState, 0, 0, 0);

    if (result != 0)
        LOGFN_ERROR("[Scripts] {}: {}", pName, lua50::lua_isstring(pState, -1) ? lua50::lua_tostring(pState, -1) : "failed");

    lua50::lua_settop(pState, top);

    return result == 0;
}

void ScriptPatches::SetMission(std::string text)
{
    g_mission = std::move(text);
}

void ScriptPatches::SetCharacter(std::string name)
{
    g_character = std::move(name);
}

bool ScriptPatches::Run(const std::string& command)
{
    return g_stageScripts && !AppMarathonRecomp::ms_IsLoading && RunText(g_stageScripts, command, "=Soleanna");
}

// Missions come without a name, so this looks for something that only this one has.
static bool IsTestMission(const char* pText, size_t length)
{
    return std::string_view(pText, std::min<size_t>(length, 1000)).find("placement/dtd/chaos_test.xml") != std::string_view::npos;
}

// Runs the script that was just loaded. A script that calls it instead would end the game.
static void FinishScript(lua50::lua_State* pState, const char* pName)
{
    if (lua50::lua_pcall(pState, 0, 0, 0) != 0)
    {
        LOGFN_ERROR("[Scripts] {}: {}", pName, lua50::lua_isstring(pState, -1) ? lua50::lua_tostring(pState, -1) : "failed");
        lua50::lua_settop(pState, -2);
    }
}

// luaL_loadbuffer: every script goes through here.
PPC_FUNC_IMPL(__imp__sub_825D6FB8);
PPC_FUNC(sub_825D6FB8)
{
    const auto state = ctx.r3.u32;
    const auto pName = reinterpret_cast<const char*>(base + ctx.r6.u32);

    static const bool s_isLogged = std::getenv("SOLEANNA_TEST_SCRIPTS") != nullptr;

    if (s_isLogged)
        LOGFN("[Scripts] {}", pName);

    if (!g_mission.empty() && !*pName && IsTestMission(reinterpret_cast<const char*>(base + ctx.r4.u32), ctx.r5.u32))
    {
        static char* s_pText{};

        if (s_pText)
            Guest_Delete(s_pText);

        s_pText = static_cast<char*>(Guest_New(g_mission.size() + 1));
        memcpy(s_pText, g_mission.c_str(), g_mission.size() + 1);
        ctx.r4.u32 = g_memory.MapVirtual(s_pText);
        ctx.r5.u32 = uint32_t(g_mission.size());
    }

    if (strstr(pName, "stage/khronos/debug_suite"))
    {
        // The helpers go to the end of the same script, where everything that they use exists.
        static char* s_pText{};
        const auto text = std::string(reinterpret_cast<const char*>(base + ctx.r4.u32), ctx.r5.u32) + STAGE_HELPERS;

        if (s_pText)
            Guest_Delete(s_pText);

        s_pText = static_cast<char*>(Guest_New(text.size() + 1));
        memcpy(s_pText, text.c_str(), text.size() + 1);
        ctx.r4.u32 = g_memory.MapVirtual(s_pText);
        ctx.r5.u32 = uint32_t(text.size());
        g_stageScripts = state;
        g_isNewStage = true;
    }

    // The episodes of the DLC bring their own main script, which doesn't know the scripts of the mods.
    const std::string_view script(reinterpret_cast<const char*>(base + ctx.r4.u32), ctx.r5.u32);
    const auto isWithoutMods = script.find("g_gameScripts") != std::string_view::npos && script.find("khronos.lua") == std::string_view::npos;

    // The people of the town are made to follow someone.
    const auto lender = Playground::GetLender();
    const auto files = lender.empty() ? Playground::GetScript() : lender;
    const auto isOwnScript = !files.empty() && script.find("player/" + files) != std::string_view::npos && script.find("SetupModule") != std::string_view::npos;
    const auto isGuest = files.starts_with("pope_") && script.find("player/" + files) != std::string_view::npos && script.find("SetupModuleSub") != std::string_view::npos;

    // Automated tests can walk through the stories by themselves.
    static const char* s_pWalk = std::getenv("SOLEANNA_TEST_WALK");
    const auto isWalk = s_pWalk && *s_pWalk && strcmp(pName, "=walk") != 0 && script.find("g_mission_information") != std::string_view::npos && script.find("on_goal") != std::string_view::npos && script.find("on_event") != std::string_view::npos;

    __imp__sub_825D6FB8(ctx, base);

    if (isWalk && ctx.r3.u32 == 0)
    {
        static const auto s_walk = [] { std::ifstream file(s_pWalk); return std::string(std::istreambuf_iterator<char>(file), {}); }();

        FinishScript(reinterpret_cast<lua50::lua_State*>(base + state), "mission");
        ctx.r3.u32 = LoadText(state, fmt::format("walk_id = \"{}\"\n{}", ScriptPatches::s_lastMission, s_walk), "=walk");
        return;
    }

    if (isWithoutMods && ctx.r3.u32 == 0)
    {
        const auto pState = reinterpret_cast<lua50::lua_State*>(base + state);

        // It runs here already, and a script that adds them takes its place.
        FinishScript(pState, "game");

        LOGN("[Scripts] The mods join this episode");
        ctx.r3.u32 = LoadText(state, "table.insert(g_gameScripts, \"scripts/stage/khronos/khronos.lua\")\n", "=game");
    }

    // Models that borrow the files of another character have a package with a name of their own.
    if (isOwnScript && !lender.empty() && ctx.r3.u32 == 0)
    {
        FinishScript(reinterpret_cast<lua50::lua_State*>(base + state), lender.c_str());
        // The people of the town name their body twice, and wear a hat.
        auto packages = fmt::format("c_model_package = \"player/{}\"\n", Playground::GetModel());

        if (lender.starts_with("pope_"))
            packages += fmt::format("c_model_package_princess = c_model_package\nc_model_package_hair = \"player/{}_hat\"\n", Playground::GetModel());

        ctx.r3.u32 = LoadText(state, packages, "=model");
    }

    if (isGuest && ctx.r3.u32 == 0)
    {
        const auto pState = reinterpret_cast<lua50::lua_State*>(base + state);

        FinishScript(pState, Playground::GetModel().c_str());

        LOGFN("[Scripts] {} gets the controller", Playground::GetModel());

        // With this part they collect rings, get hurt and can lose a life.
        ctx.r3.u32 = LoadText(state, R"(
            c_input_system = input_system_normal
            local setup = SetupModuleSub
            function SetupModuleSub(module)
                OpenGameMaster(module, gamemaster_module_player)
                setup(module)
            end
        )", "=guest");
    }
}

// Creates one of the players of a stage, the first time and after a death.
PPC_FUNC_IMPL(__imp__sub_82174818);
PPC_FUNC(sub_82174818)
{
    const auto pGame = reinterpret_cast<Sonicteam::GameImp*>(base + ctx.r3.u32);

    if (std::getenv("SOLEANNA_TEST_SCRIPTS"))
        LOGFN("[Scripts] mode {} count {} player {}: {}, {}", pGame->m_pDoc->m_spGameRuleContext ? int(pGame->m_pDoc->m_spGameRuleContext->m_GameMode.get()) : -1, pGame->m_pDoc->m_spGameRuleContext ? pGame->m_pDoc->m_spGameRuleContext->m_PlayerCount.get() : 0, ctx.r4.u32, pGame->m_PlayerInfo[ctx.r4.u32].RespawnPlayer.c_str(), pGame->m_PlayerInfo[ctx.r4.u32].FieldC0);

    if (LevelSelect::s_isSession && !g_character.empty() && ctx.r4.u32 < 15)
    {
        auto& rInfo = pGame->m_PlayerInfo[ctx.r4.u32];
        const std::string script = rInfo.RespawnPlayer.c_str();

        // Only the one with the controller. The game has other versions of some characters for the fast sections.
        if (rInfo.FieldC0 && !script.empty())
        {
            const auto isFast = script.find("_fast") != std::string::npos;
            auto name = g_character;

            if (name == "sonic")
                name = script.find("sonic") != std::string::npos || script.starts_with("princess") || script.starts_with("snow_board") ? script : isFast ? "sonic_fast.lua" : "sonic_new.lua";
            else if (isFast && (name == "shadow" || name == "blaze"))
                name += "_fast.lua";
            else
                name += ".lua";

            if (name != script)
            {
                LOGFN("[Level select] {} instead of {}", name, script);
                rInfo.RespawnPlayer = name.c_str();
            }
        }
    }

    // Nobody follows themselves: the leader of the team takes their place.
    if (LevelSelect::s_isSession && !g_character.empty() && ctx.r4.u32 < 15)
    {
        auto& rInfo = pGame->m_PlayerInfo[ctx.r4.u32];

        if (!rInfo.FieldC0 && g_character + ".lua" == rInfo.RespawnPlayer.c_str())
        {
            const auto isSonic = g_character == "tails" || g_character == "knuckles";
            const auto isShadow = g_character == "rouge" || g_character == "omega";
            const auto pLeader = isSonic ? "sonic_new.lua" : isShadow ? "shadow.lua" : "silver.lua";

            LOGFN("[Level select] {} follows instead of {}", pLeader, g_character);
            rInfo.RespawnPlayer = pLeader;
        }
    }

    // Somebody else who follows, to try how the characters change.
    if (const auto pPartner = std::getenv("SOLEANNA_TEST_PARTNER"); pPartner && *pPartner && ctx.r4.u32 < 15)
    {
        auto& rInfo = pGame->m_PlayerInfo[ctx.r4.u32];

        if (!rInfo.FieldC0 && *rInfo.RespawnPlayer.c_str())
            rInfo.RespawnPlayer = fmt::format("{}.lua", pPartner).c_str();
    }

    // The next mission of the story starts with its own character.
    static std::string s_mission{};

    if (const auto pMachine = pGame->m_pMissionCore ? pGame->m_pMissionCore->m_pVirtualMachine.get() : nullptr)
    {
        const std::string mission = pMachine->m_MissionName.c_str();

        if (mission != s_mission)
        {
            s_mission = mission;
            Playground::ForgetModel();
        }
    }

    auto& rPlayer = pGame->m_PlayerInfo[std::min(ctx.r4.u32, 14u)];
    const std::string normal = rPlayer.RespawnPlayer.c_str();
    const auto isKept = ctx.r4.u32 < 15 && rPlayer.FieldC0 && !normal.empty() && !Playground::GetModel().empty();

    // The model from the debug menu stays for the whole stage, also after a death. The parts at full speed keep their own.
    if (isKept && normal.find("_fast") == std::string::npos && !normal.starts_with("snow_board"))
    {
        LOGFN("[Playground] {} instead of {}", Playground::GetModel(), normal);
        rPlayer.RespawnPlayer = (Playground::GetScript() + ".lua").c_str();
    }

    __imp__sub_82174818(ctx, base);

    if (isKept)
        rPlayer.RespawnPlayer = normal.c_str();
}

// Commands for automated tests: SOLEANNA_TEST_LUA="seconds|command;;seconds|command", counted from the first frame of a stage.
static void RunTestCommands()
{
    static const char* s_pCommands = std::getenv("SOLEANNA_TEST_LUA");

    if (!s_pCommands || !*s_pCommands)
        return;

    static const auto s_start = std::chrono::steady_clock::now();
    static std::string s_rest = s_pCommands;

    const auto seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - s_start).count();
    const auto bar = s_rest.find('|');

    if (bar == std::string::npos || seconds < atof(s_rest.c_str()))
        return;

    const auto end = s_rest.find(";;", bar);
    const auto command = s_rest.substr(bar + 1, end == std::string::npos ? end : end - bar - 1);

    s_rest = end == std::string::npos ? "" : s_rest.substr(end + 2);

    std::string result{};
    std::istringstream words(command);
    std::string verb, a, b;

    words >> verb >> a >> b;

    if (verb == "model")
        result = Playground::SwapModel(a, b == "super");
    else if (verb == "partner")
        result = Playground::SpawnPartner(a);
    else if (verb == "enemy")
        {
        int number{};
        words >> number;
        result = Playground::SpawnEnemy(a.c_str(), number, b.c_str(), 3);
    }
    else if (verb == "object")
        result = Playground::SpawnObject(DebugLists::OBJECTS[atoi(a.c_str())].pType, DebugLists::OBJECTS[atoi(a.c_str())].pValues);
    else if (verb == "noclip")
        Playground::s_isNoClip = !Playground::s_isNoClip;
    else if (verb == "view")
        Playground::s_view = atoi(a.c_str());
    else if (verb == "remove")
        result = Playground::RemovePartners();
    else if (verb == "clear")
        result = Playground::ClearSpawned();
    else if (verb == "freeze")
        Playground::s_areEnemiesFrozen = !Playground::s_areEnemiesFrozen;
    else if (verb == "animation")
        result = Playground::PlayAnimation(a);
    else
        result = ScriptPatches::Run(command) ? "" : "failed";

    LOGFN("[Test] {}: {}", command, result.empty() ? "ok" : result);
}

void ScriptPatches::Update()
{
    RunTestCommands();

    static std::string s_last{};

    const auto values = fmt::format("Soleanna.drop_dash, Soleanna.tails_swipe, Soleanna.silver_soft_flight = {}, {}, {}",
        Config::DropDash.Value, Config::TailsSwipe.Value, Config::SilverSoftFlight.Value);

    if ((g_isNewStage || values != s_last) && Run(values))
    {
        s_last = values;
        g_isNewStage = false;
    }
}
