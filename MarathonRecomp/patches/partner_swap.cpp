// Lets the player take over a partner that is in the stage at any time, and lets the character that was played before stay as the new partner.
#include <api/Marathon.h>
#include <os/logger.h>
#include <patches/partner_swap.h>
#include <app.h>
#include <exports.h>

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

bool PartnerSwap::IsRecent()
{
    return std::chrono::steady_clock::now() - g_lastSwap < std::chrono::seconds(1);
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
        Speak(pNext->m_Name.c_str());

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