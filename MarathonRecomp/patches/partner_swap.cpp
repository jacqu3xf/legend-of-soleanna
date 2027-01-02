// Lets the player take over a partner that is in the stage at any time, and lets the character that was played before stay as the new partner.
#include <api/Marathon.h>
#include <os/logger.h>
#include <patches/partner_swap.h>
#include <app.h>
#include <exports.h>
#include <unordered_set>

namespace
{
    // Asks a player whether it may change now. The game sends this before every change of characters.
    // Messages take up 16 bytes here, because the scripts that a change starts need an aligned stack.
    struct alignas(16) MsgCanChange : Sonicteam::SoX::Message<0x1300E>
    {
        bool Result{};
    };

    struct alignas(16) MsgChange : Sonicteam::Message::Player::MsgAmigoChange {};

    // The address of an object's function table tells what it is.
    uint32_t GetType(const Sonicteam::Actor* pActor)
    {
        return *reinterpret_cast<const be<uint32_t>*>(pActor);
    }

    // The part of a player that lets it run after a leader, or nothing if it doesn't have one.
    uint8_t* GetFollowing(Sonicteam::Player::Object* pPlayer)
    {
        for (auto& spPlugIn : pPlayer->m_PlugIns)
        {
            const auto pPlugIn = reinterpret_cast<uint8_t*>(spPlugIn.get());

            if (pPlugIn && *reinterpret_cast<be<uint32_t>*>(pPlugIn) == 0x820105DC)
                return pPlugIn + 0x20;
        }

        return nullptr;
    }

    // As long as a character has a leader, it runs after it and doesn't listen to the controller.
    void SetLeader(Sonicteam::Player::Object* pPlayer, Sonicteam::Player::Object* pLeader)
    {
        const auto pFollowing = GetFollowing(pPlayer);

        if (!pFollowing)
            return;

        if (pLeader)
        {
            // Sonicteam::Player::AI::Amigo: takes the leader that it should follow, and switches the way finding on.
            GuestToHostFunction<void>(0x8226C970, pFollowing, 0, static_cast<Sonicteam::SoX::MessageReceiver*>(pLeader));
            return;
        }

        GuestToHostFunction<void>(0x82581608, pFollowing + 0x34, 0);

        if (const auto pNavigation = reinterpret_cast<xpointer<be<uint32_t>>*>(pFollowing + 0x74)->get())
            GuestToHostFunction<void>(reinterpret_cast<be<uint32_t>*>(g_memory.Translate(pNavigation->get()))[6].get(), pNavigation, 0);
    }

    constexpr float MaxDistance = 5000.0f;

    bool g_isSwapping{};
    std::chrono::steady_clock::time_point g_lastSwap;

    // The new character says one of the game's own lines for this, such as "I'll take it from here!".
    void Speak(const char* pName)
    {
        static constexpr std::pair<const char*, const char*> s_characters[] =
        {
            { "sonic", "sn" }, { "shadow", "sd" }, { "silver", "sv" }, { "tails", "tl" }, { "knuckles", "kn" }, { "rouge", "rg" }, { "omega", "om" }, { "amy", "am" }, { "blaze", "bz" }
        };

        static constexpr const char* s_lines[] = { "all07_a03", "all07_a00", "all01_e02" };
        static uint32_t s_next{};
        static std::chrono::steady_clock::time_point s_lastLine;

        const auto now = std::chrono::steady_clock::now();

        if (now - s_lastLine < std::chrono::seconds(5))
            return;

        for (const auto& [pCharacter, pSuffix] : s_characters)
        {
            if (!strstr(pName, pCharacter))
                continue;

            auto pLine = s_lines[s_next++ % std::size(s_lines)];

            // Omega doesn't have the first line.
            if (pLine == s_lines[0] && !strcmp(pSuffix, "om"))
                pLine = s_lines[1];

            const auto line = fmt::format("{}_{}", pLine, pSuffix);

            Game_PlaySound("voice_all", line.c_str());
            s_lastLine = now;
            return;
        }
    }

    bool IsAvailable(const Sonicteam::Player::Object* pPlayer, const Sonicteam::Player::Object* pPartner, float& distance)
    {
        const auto pFrom = pPlayer->m_spPostureControl.get();
        const auto pTo = pPartner->m_spPostureControl.get();

        if (!pFrom || !pTo || pPartner->m_IsPlayer)
            return false;

        const auto x = pTo->m_Position.X - pFrom->m_Position.X;
        const auto y = pTo->m_Position.Y - pFrom->m_Position.Y;
        const auto z = pTo->m_Position.Z - pFrom->m_Position.Z;

        distance = sqrtf(x * x + y * y + z * z);

        return true;
    }
}

static std::unordered_set<uint32_t> g_keptApart{};

void PartnerSwap::KeepApart(Sonicteam::Player::Object* pPartner)
{
    g_keptApart.insert(pPartner->m_ActorID);
}

bool PartnerSwap::IsKeptApart(Sonicteam::Player::Object* pPartner)
{
    return !g_isSwapping && g_keptApart.contains(pPartner->m_ActorID);
}

void PartnerSwap::ForgetKeptApart()
{
    g_keptApart.clear();
}

bool PartnerSwap::IsRecent()
{
    return std::chrono::steady_clock::now() - g_lastSwap < std::chrono::seconds(1);
}

void PartnerSwap::SetFollowing(bool isFollowing)
{
    const auto pGame = AppMarathonRecomp::GetInstance()->GetGame();

    if (!pGame || pGame->m_State != Sonicteam::GameImp::GameState_Stage)
        return;

    const auto& rActors = *pGame->m_spActorManager.get();
    Sonicteam::Player::Object* pPlayer{};
    std::vector<Sonicteam::Player::Object*> partners{};

    for (const auto& rActorID : pGame->m_PlayerActorIDs)
    {
        // Player 0 may not be the one with the controller after a change.
        const auto pActor = rActors.Find<Sonicteam::Player::Object>(rActorID.get());

        if (!pActor || g_memory.MapVirtual(pActor) == 0xFFFFFFFF)
            continue;

        if (pActor->m_IsPlayer)
            pPlayer = pActor;
        else
            partners.push_back(pActor);
    }

    if (!pPlayer)
        return;

    for (const auto pPartner : partners)
        SetLeader(pPartner, isFollowing ? pPlayer : nullptr);
}

void PartnerSwap::Update(Sonicteam::Player::Object* pPlayer, const Sonicteam::SoX::Input::PadState& rPadState)
{
    const auto pPosture = pPlayer->m_spPostureControl.get();

    if (!pPlayer->m_IsPlayer || !pPosture)
        return;

    // The new character is updated in the same frame and would see the same press.
    const auto now = std::chrono::steady_clock::now();
    static std::chrono::steady_clock::time_point s_lastPress;

    if (now - g_lastSwap < std::chrono::milliseconds(250))
        return;

    if (rPadState.IsPressed(Sonicteam::SoX::Input::PadButton_LeftShoulder))
        s_lastPress = now;

    if (now - s_lastPress > std::chrono::milliseconds(1500))
        return;

    // A character that is left behind in the air would stay there, so wait for the landing.
    if ((pPosture->m_PostureFlags.get() & Sonicteam::Player::PostureControlFlags_Grounded) == 0)
        return;

    s_lastPress = {};

    const auto pGame = AppMarathonRecomp::GetInstance()->GetGame();

    if (!pGame || pGame->m_State != Sonicteam::GameImp::GameState_Stage)
        return;

    // Take the next partner in the order of the actors, so that repeated presses go through all of them.
    const auto& rActors = *pGame->m_spActorManager.get();
    Sonicteam::Player::Object* pFirst{};
    Sonicteam::Player::Object* pNext{};
    std::vector<Sonicteam::Player::Object*> followers{ pPlayer };

    for (uint32_t i = 0; i < rActors.m_LastActorIndex; i++)
    {
        // Unused entries are 0 or -1.
        if (!rActors.m_Actors[i].ptr || rActors.m_Actors[i].ptr == 0xFFFFFFFF)
            continue;

        const auto pActor = rActors.m_Actors[i].get();

        if (pActor == pPlayer || GetType(pActor) != GetType(pPlayer))
            continue;

        const auto pPartner = static_cast<Sonicteam::Player::Object*>(pActor);
        float distance{};
        const auto isAvailable = IsAvailable(pPlayer, pPartner, distance);

        if (!isAvailable || distance > MaxDistance)
            continue;

        followers.push_back(pPartner);

        if (!pFirst)
            pFirst = pPartner;

        if (!pNext && pPartner->m_ActorID > pPlayer->m_ActorID)
            pNext = pPartner;
    }

    if (!pNext)
        pNext = pFirst;

    if (!pNext)
        return;

    guest_stack_var<MsgCanChange> msgCanChange;
    pPlayer->ProcessMessage(msgCanChange.get());

    if (!msgCanChange->Result)
    {
        LOGN("[Partner] can't change now");
        return;
    }

    guest_stack_var<MsgChange> msgAmigoChange;
    msgAmigoChange->pPlayer = static_cast<Sonicteam::SoX::MessageReceiver*>(pPlayer);
    msgAmigoChange->Field08 = false; // Don't remove the character that was played before.

    g_isSwapping = true;
    const auto result = pNext->ProcessMessage(msgAmigoChange.get());
    g_isSwapping = false;
    g_lastSwap = now;

    if (result)
    {
        SetLeader(pNext, nullptr);

        for (const auto pFollower : followers)
        {
            if (pFollower != pNext)
                SetLeader(pFollower, pNext);
        }

        Speak(pNext->m_Name.c_str());
    }

    LOGFN("[Partner] {} -> {}: {}", pPlayer->m_Name.c_str(), pNext->m_Name.c_str(), result);
}

// Sonicteam::Player::AI::Amigo: tells whether the partner is following. The game only lets partners change that stand and wait.
PPC_FUNC_IMPL(__imp__sub_8226C730);
PPC_FUNC(sub_8226C730)
{
    if (g_isSwapping)
    {
        ctx.r3.u64 = 0;
        return;
    }

    __imp__sub_8226C730(ctx, base);
}