#include "playground.h"
#include <hid/peripheral/mouse.h>
#include <ui/debug_menu.h>
#include <os/logger.h>
#include <patches/partner_swap.h>
#include <patches/script_patches.h>
#include <app.h>
#include <deque>
#include <set>

static constexpr const char* NO_STAGE = "You need to be in a stage for this.";
static constexpr const char* FAILED = "That didn't work here.";

static std::string g_model{};
static uint32_t g_modelActor{};
static bool g_isAnimated{};
static bool g_isAnimationHeld{};

static XAMINPUT_GAMEPAD g_pad{};
static float g_eye[3]{};
static float g_yaw{};
static float g_pitch{};
static int g_activeView{};

static float g_playerPosition[3]{};
static float g_forward[2]{ 0.0f, 1.0f };
static uint32_t g_playerActor{};

// The scripts that a new player starts need an aligned stack.
struct alignas(16) PlayerCount
{
    be<uint32_t> Value{ 1u };
};

static bool g_isSpawning{};
static std::string g_enemyType{};
static std::string g_enemyScript{};
static int g_enemyNumber{};
static std::vector<uint32_t> g_spawned{};
static std::vector<std::pair<uint32_t, uint32_t>> g_partners{};

// Everyone who follows the player. Only the towns have ways that the game's own partners can find,
// so these go where the player went before.
static std::vector<uint32_t> g_followers{};

struct Step
{
    float Position[3];
    float Rotation[4];
    float Distance;
    uint32_t Animation;
    bool IsGrounded;
};

static std::deque<Step> g_steps{};

struct Followed
{
    float Distance;
    float Offset[3];
    bool IsMoving;
};

static std::unordered_map<uint32_t, Followed> g_followed{};

// Partners come along into the next section, and after a restart.
static std::vector<std::string> g_wanted{};
static double g_wantedTime{};
static bool g_isReturning{};

// Where the character is while nothing can stop it.
static float g_ghost[3]{};
static uint32_t g_ghostActor{};

static Sonicteam::GameImp* GetStageGame()
{
    const auto pApp = AppMarathonRecomp::GetInstance();
    const auto pGame = pApp && pApp->m_pDoc ? pApp->GetGame() : nullptr;

    return pGame && pGame->m_State == Sonicteam::GameImp::GameState_Stage && !AppMarathonRecomp::ms_IsLoading ? pGame : nullptr;
}

static Sonicteam::Actor* FindActor(Sonicteam::GameImp* pGame, uint32_t actor)
{
    const auto pActor = pGame->m_spActorManager->Find(actor);

    return pActor && g_memory.MapVirtual(pActor) != 0xFFFFFFFF ? pActor : nullptr;
}

static void Remove(Sonicteam::GameImp* pGame, uint32_t actor)
{
    // The game takes a task with this flag away in the next frame.
    if (const auto pActor = FindActor(pGame, actor))
        pActor->m_TaskFlags = Sonicteam::SoX::Engine::Task::TaskFlags(pActor->m_TaskFlags | Sonicteam::SoX::Engine::Task::TaskFlags_Destroy);
}

// The list also has places for objects that don't exist yet: those have no actor, or -1.
static std::set<uint32_t> GetActors(Sonicteam::GameImp* pGame)
{
    const auto& rActors = *pGame->m_spActorManager.get();
    std::set<uint32_t> result{};

    for (uint32_t i = 0; i < rActors.m_LastActorIndex; i++)
    {
        if (rActors.m_Actors[i].ptr && rActors.m_Actors[i].ptr != 0xFFFFFFFF)
            result.insert(rActors.m_ActorIDs[i].get());
    }

    return result;
}

static std::string Spawn(const std::string& type, const std::string& values, float ahead, float side, float up)
{
    const auto pGame = GetStageGame();

    if (!pGame || !g_playerActor)
        return NO_STAGE;

    const auto x = g_playerPosition[0] + g_forward[0] * ahead - g_forward[1] * side;
    const auto y = g_playerPosition[1] + up;
    const auto z = g_playerPosition[2] + g_forward[1] * ahead + g_forward[0] * side;

    // They look at the player.
    const auto angle = atan2f(-g_forward[0], -g_forward[1]);
    const auto before = GetActors(pGame);

    g_isSpawning = true;
    const auto isDone = ScriptPatches::Run(fmt::format("Soleanna.Spawn(\"{}\", {{{}}}, {}, {}, {}, {})", type, values, x, y, z, angle));
    g_isSpawning = false;

    if (!isDone)
        return FAILED;

    for (const auto actor : GetActors(pGame))
    {
        if (!before.contains(actor))
            g_spawned.push_back(actor);
    }

    LOGFN("[Playground] {}: {} spawned objects", type, g_spawned.size());

    return {};
}

std::string Playground::SpawnEnemy(const char* pType, int number, const char* pScript, int count)
{
    const auto isFlying = strstr(pType, "(Fly)") || strstr(pType, "Flyer") || strstr(pType, "Bluster") || strstr(pType, "cTaker") || strstr(pType, "cTricker");

    g_enemyType = pType;
    g_enemyScript = pScript;
    g_enemyNumber = number;

    for (int i = 0; i < count; i++)
    {
        const auto side = (i - (count - 1) * 0.5f) * 300.0f;
        const auto result = Spawn("enemy", fmt::format("typeName = \"{}\", typeNumber = {}, scriptName = \"{}\", radius = 0", pType, number, pScript), 800.0f, side, isFlying ? 250.0f : 50.0f);

        if (!result.empty())
        {
            g_enemyType.clear();
            return result;
        }
    }

    g_enemyType.clear();

    return {};
}

std::string Playground::SpawnObject(const char* pType, const char* pValues)
{
    return Spawn(pType, pValues, 400.0f, 0.0f, 20.0f);
}

std::string Playground::SpawnPartner(const std::string& character)
{
    const auto pGame = GetStageGame();

    if (!pGame || !g_playerActor)
        return NO_STAGE;

    std::erase_if(g_partners, [=](const auto& partner) { return !FindActor(pGame, partner.second); });

    if (g_partners.size() >= MAX_PARTNERS)
        return "Two partners at most. Remove them first.";

    // A place that the stage doesn't use itself. Some have spots where the first ones take over.
    uint32_t index = 9;

    while (index < 15 && !pGame->m_PlayerInfo[index].RespawnPlayer.empty())
        index++;

    if (index >= 15)
        return FAILED;

    const auto side = g_partners.empty() ? 120.0f : -120.0f;
    const auto x = g_playerPosition[0] - g_forward[0] * 120.0f - g_forward[1] * side;
    const auto z = g_playerPosition[2] - g_forward[1] * 120.0f + g_forward[0] * side;

    if (!ScriptPatches::Run(fmt::format("Game.SetPlayer({}, {}, {}, {}, \"{}.lua\", {}, true)", x, g_playerPosition[1] + 30.0f, z, atan2f(g_forward[0], g_forward[1]) * 57.29578f, character, index)))
        return FAILED;

    // The game only creates the players when a stage starts. This is the part that does it.
    guest_stack_var<PlayerCount> count;
    GuestToHostFunction<void>(0x82174818, pGame, index, count.get());

    const auto actor = pGame->m_PlayerActorIDs[index].get();

    LOGFN("[Playground] Partner {} is player {}, actor {}", character, index, actor);

    if (!FindActor(pGame, actor))
        return FAILED;

    g_partners.push_back({ index, actor });

    if (!g_isReturning)
        g_wanted.push_back(character);

    g_followers.push_back(actor);

    return {};
}

std::string Playground::RemovePartners()
{
    const auto pGame = GetStageGame();

    if (!pGame)
        return NO_STAGE;

    auto count = 0;

    g_wanted.clear();

    for (const auto& [index, actor] : g_partners)
    {
        // After a change of characters this one may be the one with the controller.
        if (actor == g_playerActor)
            continue;

        Remove(pGame, actor);
        std::erase(g_followers, actor);
        pGame->m_PlayerInfo[index].RespawnPlayer = "";
        count++;
    }

    std::erase_if(g_partners, [](const auto& partner) { return partner.second != g_playerActor; });

    return count ? "" : "There's nobody to remove.";
}

std::string Playground::ClearSpawned()
{
    const auto pGame = GetStageGame();

    if (!pGame)
        return NO_STAGE;

    for (const auto actor : g_spawned)
        Remove(pGame, actor);

    g_spawned.clear();

    return {};
}

static bool IsGuestModel()
{
    return g_model.starts_with("pope") || g_model == "sonic_man" || g_model.starts_with("elise");
}

bool Playground::IsGuest(Sonicteam::Player::Object* pPlayer)
{
    return g_modelActor == pPlayer->m_ActorID && IsGuestModel();
}

std::string Playground::SwapModel(const std::string& model, bool isSuper)
{
    const auto pGame = GetStageGame();

    if (!pGame)
        return NO_STAGE;

    // On rails, springs and in runs that the stage steers, the new character would lose the way.
    const auto pPlayer = static_cast<Sonicteam::Player::Object*>(FindActor(pGame, g_playerActor));
    const auto pPosture = pPlayer ? pPlayer->m_spPostureControl.get() : nullptr;

    if (!pPosture || (pPosture->m_CommonContextIFFlags.get() & Sonicteam::Player::CommonContextIFFlags_OutOfControl) != 0 || static_cast<Sonicteam::Player::PostureControl*>(pPosture)->m_spPathGuidePlugIn->IsActive())
        return "Wait until you can move again.";

    StopAnimation();

    // The scripts of some guests are changed while they load, so the name has to be there before.
    const auto last = std::exchange(g_model, model);

    if (!ScriptPatches::Run(fmt::format("Soleanna.Swap(\"{}\", {}, {})", GetScript(), isSuper, IsGuestModel())))
    {
        g_model = last;
        return FAILED;
    }

    g_modelActor = g_playerActor;

    return {};
}

const std::string& Playground::GetModel()
{
    return g_model;
}

std::string Playground::GetScript()
{
    return g_model;
}

std::string Playground::GetLender()
{
    return g_model == "silver_super" ? "silver" : g_model == "sonic_man" ? "pope_man" : "";
}

// Sonic Man is one of the people of the town and has the same skeleton as the priest.
// The game remembers files by their name, so the name has to be a new one wherever the contents are.
bool Playground::RedirectFile(std::string& name, std::string& path)
{
    static bool s_isOwnPackage{};
    const auto lender = GetLender();

    if (path.ends_with(".pkg"))
        s_isOwnPackage = false;

    if (lender.empty())
        return false;

    // The script, the package and the animations, and the same for the hat.
    for (const auto& [own, borrowed] : { std::pair("player/" + g_model + "_hat.", std::string("player/pope_hat.")), std::pair("player/" + g_model + ".", "player/" + lender + ".") })
    {
        if (!path.starts_with(own))
            continue;

        s_isOwnPackage = path.ends_with(".pkg");
        path.replace(0, own.size(), borrowed);
        return true;
    }

    if (!s_isOwnPackage)
        return false;

    // His own golden files can only fly, so he gets the golden body with the moves that he always has.
    if (g_model == "silver_super")
    {
        for (const auto pPart : { "Head01.xno", "Root.xno" })
        {
            if (path == std::string("player/silver/silver_") + pPart)
            {
                name = path = std::string("player/supersilver/ssilver_") + pPart;
                return true;
            }
        }

        // He floats like the other golden ones, with the moves from the last battle.
        static constexpr std::pair<std::string_view, const char*> MOVES[] =
        {
            { "sv_wait", "air_wait_l" }, { "sv_stand01", "air_wait_l" }, { "sv_walk_l", "air_wait_l" }, { "sv_run0", "fly_up_l" }
        };

        for (const auto& [own, golden] : MOVES)
        {
            if (path.ends_with(".xnm") && path.starts_with("player/silver/" + std::string(own)))
            {
                name = path = fmt::format("player/supersilver/ssv_{}.xnm", golden);
                return true;
            }
        }
    }

    if (g_model != "sonic_man")
        return false;

    static constexpr std::pair<std::string_view, std::string_view> PARTS[] =
    {
        { "priestmaster01/", "rivalman01/" }, { "cht_priestmaster01", "cht_rival01" }, { "priest01/", "rivalman01/" }, { "speak/cht_priest01.xno", "speak/cht_rival01_speak.xno" }, { "cht_priest01", "cht_rival01" }
    };

    const auto before = path;

    for (const auto& [from, to] : PARTS)
    {
        if (const auto place = path.find(from); place != std::string::npos)
            path.replace(place, from.size(), to);
    }

    if (path == before)
        return false;

    name = path;
    return true;
}

void Playground::ForgetModel()
{
    g_model.clear();
    g_wanted.clear();
}

std::string Playground::PlayAnimation(const std::string& name)
{
    if (!GetStageGame())
        return NO_STAGE;

    if (!ScriptPatches::Run(fmt::format("Soleanna.Animate(\"{}\")", name)))
        return FAILED;

    g_isAnimated = true;
    g_isAnimationHeld = true;

    return {};
}

// Also helps when a move of the game itself doesn't end.
std::string Playground::ResetAnimation()
{
    if (!GetStageGame())
        return NO_STAGE;

    g_isAnimated = false;

    return ScriptPatches::Run("Soleanna.Animate(nil)") ? std::string() : FAILED;
}

// Any button or stick gives the control back, after the ones that chose the animation were let go.
static void UpdateAnimation()
{
    constexpr int DEAD_ZONE = 9000;

    if (!g_isAnimated)
        return;

    const auto isUsed = g_pad.wButtons != 0 || g_pad.bLeftTrigger > 60 || g_pad.bRightTrigger > 60 || abs(int(g_pad.sThumbLX)) > DEAD_ZONE || abs(int(g_pad.sThumbLY)) > DEAD_ZONE;

    if (DebugMenu::s_isVisible)
        g_isAnimationHeld = true;
    else if (!isUsed)
        g_isAnimationHeld = false;
    else if (!g_isAnimationHeld)
        Playground::StopAnimation();
}

void Playground::StopAnimation()
{
    if (std::exchange(g_isAnimated, false))
        ScriptPatches::Run("Soleanna.Animate(nil)");
}

void Playground::FilterInput(XAMINPUT_GAMEPAD& pad)
{
    g_pad = pad;

    // The buttons move the camera and not the character. Start still pauses.
    if ((s_view == View_Free || s_isNoClip) && GetStageGame())
    {
        pad.wButtons &= XAMINPUT_GAMEPAD_START | XAMINPUT_GAMEPAD_LEFT_THUMB | XAMINPUT_GAMEPAD_RIGHT_THUMB;
        pad.bLeftTrigger = pad.bRightTrigger = 0;
        pad.sThumbLX = pad.sThumbLY = pad.sThumbRX = pad.sThumbRY = 0;
    }
}

static float GetStick(int value)
{
    const auto stick = value / 32767.0f;

    return fabsf(stick) < 0.2f ? 0.0f : stick;
}

static void MoveFreely(float (&rPosition)[3], double deltaTime)
{
    const auto time = float(deltaTime);

    g_yaw -= GetStick(g_pad.sThumbRX) * 2.2f * time;
    g_pitch += GetStick(g_pad.sThumbRY) * 1.6f * time;

    if (const auto pUser = HID::GetManager()->GetUser(0))
    {
        if (const auto pMouse = static_cast<HID::Mouse*>(pUser->Find(HID::Mouse::ID)))
        {
            g_yaw -= pMouse->RelativeX * 0.0025f;
            g_pitch -= pMouse->RelativeY * 0.0025f;
        }
    }

    g_pitch = std::clamp(g_pitch, -1.5f, 1.5f);

    const float forward[3] = { sinf(g_yaw) * cosf(g_pitch), sinf(g_pitch), cosf(g_yaw) * cosf(g_pitch) };
    const auto ahead = GetStick(g_pad.sThumbLY);
    const auto side = GetStick(g_pad.sThumbLX);
    const auto up = (g_pad.bRightTrigger > 60 ? 1.0f : 0.0f) - (g_pad.bLeftTrigger > 60 ? 1.0f : 0.0f);
    const auto distance = time * ((g_pad.wButtons & XAMINPUT_GAMEPAD_X) ? 9000.0f : 3000.0f);

    rPosition[0] += (forward[0] * ahead - cosf(g_yaw) * side) * distance;
    rPosition[1] += (forward[1] * ahead + up) * distance;
    rPosition[2] += (forward[2] * ahead + sinf(g_yaw) * side) * distance;
}

static void StartView(int view, const Sonicteam::SoX::Scenery::CameraImp* pCamera)
{
    // From where the camera is now.
    const auto& m = pCamera->m_ViewMatrix.M;

    for (int i = 0; i < 3; i++)
        g_eye[i] = -(m[0][i] * m[0][3] + m[1][i] * m[1][3] + m[2][i] * m[2][3]);

    g_yaw = atan2f(-m[2][0], -m[2][2]);
    g_pitch = asinf(std::clamp(-m[2][1], -1.0f, 1.0f));
}

static void SetPlace(Sonicteam::Player::Object* pPlayer, const float* pPosition, const float* pRotation)
{
    const auto pPosture = pPlayer->m_spPostureControl.get();

    pPosture->m_Position.X = pPosition[0];
    pPosture->m_Position.Y = pPosition[1];
    pPosture->m_Position.Z = pPosition[2];
    pPosture->m_Rotation.X = pRotation[0];
    pPosture->m_Rotation.Y = pRotation[1];
    pPosture->m_Rotation.Z = pRotation[2];
    pPosture->m_Rotation.W = pRotation[3];
    pPosture->m_ForwardSpeed = 0.0f;
    pPosture->m_VerticalSpeed = 0.0f;
}

static void SetGhostPlace(Sonicteam::Player::Object* pPlayer)
{
    const float rotation[4] = { 0.0f, sinf(g_yaw / 2), 0.0f, cosf(g_yaw / 2) };

    SetPlace(pPlayer, g_ghost, rotation);
}

// Remembers the way of the player for those who follow.
static void AddStep(Sonicteam::Player::Object* pPlayer)
{
    constexpr float LENGTH = 2500.0f;
    const auto pPosture = pPlayer->m_spPostureControl.get();

    Step step
    {
        { pPosture->m_Position.X, pPosture->m_Position.Y, pPosture->m_Position.Z },
        { pPosture->m_Rotation.X, pPosture->m_Rotation.Y, pPosture->m_Rotation.Z, pPosture->m_Rotation.W },
        0.0f,
        pPlayer->GetAnimationID(),
        (pPosture->m_PostureFlags.get() & Sonicteam::Player::PostureControlFlags_Grounded) != 0
    };

    if (!g_steps.empty())
    {
        const auto& rLast = g_steps.back();
        const auto x = step.Position[0] - rLast.Position[0];
        const auto y = step.Position[1] - rLast.Position[1];
        const auto z = step.Position[2] - rLast.Position[2];
        const auto length = sqrtf(x * x + y * y + z * z);

        // Standing still adds nothing, except for the landing.
        if (length < 1.0f)
        {
            if (step.IsGrounded)
                g_steps.back().IsGrounded = true;

            return;
        }

        step.Distance = rLast.Distance + length;

        // After a teleport there is no way to run along.
        if (length > 2000.0f)
        {
            g_steps.clear();
            g_followed.clear();
        }
    }

    g_steps.push_back(step);

    while (g_steps.size() > 2 && g_steps.back().Distance - g_steps[1].Distance > LENGTH)
        g_steps.pop_front();
}

void Playground::AfterPlayerUpdate(Sonicteam::Player::Object* pPlayer)
{
    if (!pPlayer->m_spPostureControl.get())
        return;

    if (s_isNoClip && g_ghostActor == pPlayer->m_ActorID)
        SetGhostPlace(pPlayer);

    if (!g_followers.empty())
        AddStep(pPlayer);
}

void Playground::AfterPartnerUpdate(Sonicteam::Player::Object* pPartner, double deltaTime)
{
    constexpr float GAP = 200.0f;
    constexpr float SPEED = 2200.0f;
    constexpr float SIDE = 85.0f;
    constexpr float JUMP_LENGTH = 1500.0f;
    constexpr uint32_t WAIT = 0x00, WALK = 0x04, RUN = 0x05, FALL = 0x0C, JUMP = 0x0E;

    const auto follower = std::find(g_followers.begin(), g_followers.end(), pPartner->m_ActorID.get());
    const auto pPosture = pPartner->m_spPostureControl.get();

    if (follower == g_followers.end() || !pPosture || !GetStageGame())
        return;

    // The game only moves the bodies of players and of those who have this.
    pPartner->m_IsAmigo = true;
    PartnerSwap::KeepApart(pPartner);

    if (g_steps.empty() || deltaTime <= 0.0)
        return;

    // How far behind the player this one runs. The one who has the controller doesn't count.
    auto place = 1;

    for (auto other = g_followers.begin(); other != follower; ++other)
        place += *other != g_playerActor;

    const auto first = g_steps.front().Distance;
    auto target = g_steps.back().Distance - GAP * place;
    auto [entry, isNew] = g_followed.try_emplace(pPartner->m_ActorID.get(), Followed{ std::max(target, first) });
    auto& rFollowed = entry->second;
    const auto before = rFollowed.Distance;

    const auto aim = std::find_if(g_steps.begin(), g_steps.end(), [=](const Step& rStep) { return rStep.Distance >= target; });
    const auto landing = std::find_if(aim, g_steps.end(), [](const Step& rStep) { return rStep.IsGrounded; });

    if (landing != g_steps.end())
    {
        // Nobody stops in the air: they come down to where the player stands.
        target = landing->Distance;
    }
    else if (g_steps.back().Distance - rFollowed.Distance < JUMP_LENGTH)
    {
        // While the player is in the air, they wait where the jump began. Only on long ways through the air they come along.
        for (auto step = aim; step != g_steps.begin();)
        {
            if (!(--step)->IsGrounded)
                continue;

            if (step->Distance >= rFollowed.Distance - 1.0f)
                target = step->Distance;

            break;
        }
    }

    // They wait where they are until the player has gone ahead.
    if (!rFollowed.IsMoving && target <= rFollowed.Distance)
        return;

    // A little faster than the player after a jump, but without a leap.
    if (target > rFollowed.Distance)
        rFollowed.Distance = std::min(target, rFollowed.Distance + std::max(SPEED * float(deltaTime), (target - rFollowed.Distance) * 0.1f));

    rFollowed.Distance = std::max(rFollowed.Distance, first);

    const auto next = std::find_if(g_steps.begin(), g_steps.end(), [&](const Step& rStep) { return rStep.Distance >= rFollowed.Distance; });

    if (next == g_steps.end())
        return;

    auto step = *next;

    if (next != g_steps.begin())
    {
        const auto& rLast = *std::prev(next);
        const auto part = (rFollowed.Distance - rLast.Distance) / std::max(next->Distance - rLast.Distance, 0.001f);

        for (int i = 0; i < 3; i++)
            step.Position[i] = rLast.Position[i] + (next->Position[i] - rLast.Position[i]) * part;
    }

    // One on the left and one on the right.
    const auto& q = step.Rotation;
    const auto side = place % 2 ? SIDE : -SIDE;

    step.Position[0] += (1.0f - 2.0f * (q[1] * q[1] + q[2] * q[2])) * side;
    step.Position[1] += 2.0f * (q[0] * q[1] + q[2] * q[3]) * side;
    step.Position[2] += 2.0f * (q[0] * q[2] - q[1] * q[3]) * side;

    const float place3[3] ={ pPosture->m_Position.X, pPosture->m_Position.Y, pPosture->m_Position.Z };
    const auto speed = (rFollowed.Distance - before) / float(deltaTime);

    // From where they stood they run over to the way of the player.
    for (int i = 0; i < 3; i++)
    {
        if (!rFollowed.IsMoving)
            rFollowed.Offset[i] = place3[i] - step.Position[i];
        else
            rFollowed.Offset[i] *= std::max(0.0f, 1.0f - std::max(speed, 300.0f) * float(deltaTime) / 250.0f);

        step.Position[i] += rFollowed.Offset[i];
    }

    rFollowed.IsMoving = true;
    SetPlace(pPartner, step.Position, step.Rotation);

    // For automated tests.
    if (static const auto s_isLogged = std::getenv("SOLEANNA_TEST_INPUT") != nullptr; s_isLogged)
    {
        static uint32_t s_frame{};
        const auto& rPlayer = g_steps.back();

        if (s_frame++ % 12 < 2)
            LOGFN("[Follower] {} height {:.0f} behind {:.0f}, player height {:.0f} on ground {}", place, step.Position[1], rPlayer.Distance - rFollowed.Distance, rPlayer.Position[1], rPlayer.IsGrounded);
    }

    const auto pMachine = pPartner->GetStateMachine<Sonicteam::Player::State::Machine2>();
    const auto pContext = pMachine ? pMachine->GetContext<Sonicteam::Player::State::ICommonContext>() : nullptr;

    if (!pContext)
        return;

    const auto isRolling = step.Animation == JUMP || step.Animation == 0x46 || step.Animation == 0x47 || (step.Animation >= 0x51 && step.Animation <= 0x53);

    pContext->m_AnimationID = !step.IsGrounded ? (isRolling ? JUMP : FALL) : speed < 20.0f ? WAIT : speed < 500.0f ? WALK : RUN;
}

// A new section has new players, without those who came along.
static void ReturnPartners(double deltaTime)
{
    constexpr double DELAY = 1.5;

    // Start Over makes new players without loading, and the partners from before are gone.
    if (const auto pGame = GetStageGame())
    {
        // Their places are free again.
        for (const auto& [index, actor] : g_partners)
        {
            if (!FindActor(pGame, actor))
                pGame->m_PlayerInfo[index].RespawnPlayer = "";
        }

        std::erase_if(g_partners, [=](const auto& partner) { return !FindActor(pGame, partner.second); });
        std::erase_if(g_followers, [=](const auto actor) { return !FindActor(pGame, actor); });
    }

    if (g_wanted.empty() || !g_partners.empty() || !GetStageGame())
    {
        g_wantedTime = 0.0;
        return;
    }

    g_wantedTime += deltaTime;

    if (g_wantedTime < DELAY)
        return;

    g_wantedTime = 0.0;
    g_isReturning = true;

    for (const auto& rCharacter : g_wanted)
        Playground::SpawnPartner(rCharacter);

    g_isReturning = false;
}

void Playground::Update(Sonicteam::Player::Object* pPlayer, double deltaTime)
{
    const auto pPosture = pPlayer->m_spPostureControl.get();

    if (!pPosture)
        return;

    g_playerPosition[0] = pPosture->m_Position.X;
    g_playerPosition[1] = pPosture->m_Position.Y;
    g_playerPosition[2] = pPosture->m_Position.Z;

    // Forward of the character, from its rotation.
    const auto& q = pPosture->m_Rotation;
    const float x = 2.0f * (q.X * q.Z + q.W * q.Y);
    const float z = 1.0f - 2.0f * (q.X * q.X + q.Y * q.Y);

    if (const auto length = sqrtf(x * x + z * z); length > 0.001f)
    {
        g_forward[0] = x / length;
        g_forward[1] = z / length;
    }

    const auto isNewPlayer = g_playerActor != pPlayer->m_ActorID;

    // After a change of characters, the one before follows the new one.
    if (isNewPlayer && !g_followers.empty())
    {
        if (g_playerActor && std::find(g_followers.begin(), g_followers.end(), g_playerActor) == g_followers.end())
            g_followers.push_back(g_playerActor);

        // They meet where they are now.
        g_steps.clear();
        g_followed.clear();
    }

    g_playerActor = pPlayer->m_ActorID;
    ReturnPartners(deltaTime);
    UpdateAnimation();

    const auto spCamera = static_cast<Sonicteam::DocMarathonState*>(pPlayer->m_pDoc.get())->GetCamera(Sonicteam::SoX::Scenery::CameraType_Main);

    if (!spCamera)
        return;

    // No Clip has its own camera, which nothing stops either.
    const auto view = s_isNoClip ? int(View_Count) : s_view;

    if (view != g_activeView || (isNewPlayer && view != View_Normal))
    {
        if (view == View_Normal)
            ScriptPatches::Run("khronos.camera.ReleaseFixCamera()");
        else if (g_activeView != View_Free || view != View_FirstPerson || isNewPlayer)
            StartView(view, static_cast<Sonicteam::SoX::Scenery::CameraImp*>(spCamera.get()));

        g_activeView = view;
    }

    if (!s_isNoClip)
        g_ghostActor = 0;

    const auto reach = s_distance / 100.0f;
    float eye[3]{};
    float target[3] = { g_playerPosition[0], g_playerPosition[1] + 60.0f, g_playerPosition[2] };

    switch (view)
    {
        case View_Count:
        {
            if (g_ghostActor != pPlayer->m_ActorID)
            {
                g_ghostActor = pPlayer->m_ActorID;
                std::copy(std::begin(g_playerPosition), std::end(g_playerPosition), g_ghost);
            }

            MoveFreely(g_ghost, deltaTime);
            SetGhostPlace(pPlayer);

            const float forward[3] = { sinf(g_yaw) * cosf(g_pitch), sinf(g_pitch), cosf(g_yaw) * cosf(g_pitch) };

            for (int i = 0; i < 3; i++)
            {
                target[i] = g_ghost[i] + (i == 1 ? 80.0f : 0.0f);
                eye[i] = target[i] - forward[i] * 420.0f * reach;
            }

            break;
        }

        case View_Free:
            MoveFreely(g_eye, deltaTime);
            std::copy(std::begin(g_eye), std::end(g_eye), eye);
            target[0] = eye[0] + sinf(g_yaw) * cosf(g_pitch) * 100.0f;
            target[1] = eye[1] + sinf(g_pitch) * 100.0f;
            target[2] = eye[2] + cosf(g_yaw) * cosf(g_pitch) * 100.0f;
            break;

        case View_FirstPerson:
            eye[0] = g_playerPosition[0] + g_forward[0] * 35.0f;
            eye[1] = g_playerPosition[1] + 85.0f;
            eye[2] = g_playerPosition[2] + g_forward[1] * 35.0f;
            target[0] = eye[0] + g_forward[0] * 100.0f;
            target[1] = eye[1] - 5.0f;
            target[2] = eye[2] + g_forward[1] * 100.0f;
            break;

        case View_TopDown:
            eye[0] = target[0];
            eye[1] = target[1] + 1400.0f * reach;
            eye[2] = target[2] + 300.0f * reach;
            break;

        case View_Side:
            eye[0] = target[0] + 900.0f * reach;
            eye[1] = target[1] + 120.0f;
            eye[2] = target[2];
            break;

        case View_FixedSpot:
            std::copy(std::begin(g_eye), std::end(g_eye), eye);
            break;

        default:
            return;
    }

    ScriptPatches::Run(fmt::format("khronos.camera.SetFixCamera({{{}, {}, {}}}, {{{}, {}, {}}})", eye[0], eye[1], eye[2], target[0], target[1], target[2]));
}

void Playground::Reset()
{
    PartnerSwap::ForgetKeptApart();
    g_spawned.clear();
    g_partners.clear();
    g_followers.clear();
    g_steps.clear();
    g_followed.clear();
    g_ghostActor = 0;
    g_isAnimated = false;
    g_playerActor = 0;
}

// Sonicteam::Enemy::EnemyBase::Update
PPC_FUNC_IMPL(__imp__sub_8238EA08);
PPC_FUNC(sub_8238EA08)
{
    // They stand still, and can still be hit.
    if (Playground::s_areEnemiesFrozen)
        ctx.f1.f64 = 0.0;

    __imp__sub_8238EA08(ctx, base);
}

// Khronos creates objects with all numbers as fractions, and the game reads some of them as whole ones.
PPC_FUNC_IMPL(__imp__sub_82459D80);
PPC_FUNC(sub_82459D80)
{
    const auto pResult = reinterpret_cast<be<uint32_t>*>(base + ctx.r5.u32);

    __imp__sub_82459D80(ctx, base);

    if (g_isSpawning && ctx.r3.u32)
        *pResult = uint32_t(int32_t(std::bit_cast<float>(pResult->get())));
}

// Creates an enemy. Khronos doesn't say that nobody placed it, and the game would look for who did.
PPC_FUNC_IMPL(__imp__sub_8238FCB0);
PPC_FUNC(sub_8238FCB0)
{
    if (!g_isSpawning)
    {
        __imp__sub_8238FCB0(ctx, base);
        return;
    }

    const auto pPlace = reinterpret_cast<be<uint32_t>*>(base + ctx.r5.u32 + 32);
    const auto place = pPlace->get();

    *pPlace = 0;
    __imp__sub_8238FCB0(ctx, base);
    *pPlace = place;
}

// Names of spawned enemies. The game keeps the pointers, and Khronos frees its own copies.
static uint32_t GetName(const std::string& name)
{
    static std::unordered_map<std::string, uint32_t> s_names{};

    auto& rAddress = s_names[name];

    if (!rAddress)
    {
        const auto pName = static_cast<char*>(g_memory.AllocPhysical(name.size() + 1));

        memcpy(pName, name.c_str(), name.size() + 1);
        rAddress = g_memory.MapVirtual(pName);
    }

    return rAddress;
}

// Describes an enemy before it's created.
PPC_FUNC_IMPL(__imp__sub_8238E2C0);
PPC_FUNC(sub_8238E2C0)
{
    if (g_isSpawning && !g_enemyType.empty())
    {
        LOGFN("[Playground] Enemy {} {} {}", ctx.r6.u32 ? (const char*)(base + ctx.r6.u32) : "-", ctx.r7.s32, ctx.r8.u32 ? (const char*)(base + ctx.r8.u32) : "-");

        ctx.r6.u64 = GetName(g_enemyType);
        ctx.r7.s64 = g_enemyNumber;
        ctx.r8.u64 = GetName(g_enemyScript);
    }

    __imp__sub_8238E2C0(ctx, base);
}
