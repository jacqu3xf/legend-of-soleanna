#include <api/Marathon.h>
#include <hid/hid.h>
#include <os/locale.h>
#include <patches/aspect_ratio_patches.h>
#include <patches/hud_colours.h>
#include <patches/partner_swap.h>
#include <ui/episode_groups.h>
#include <ui/level_select.h>
#include <patches/playground.h>
#include <ui/debug_menu.h>
#include <ui/imgui_utils.h>
#include <user/config.h>
#include <app.h>

static bool g_isStageSelectMultiplayer{};

PPC_FUNC_IMPL(__imp__sub_8259A638);
PPC_FUNC(sub_8259A638)
{
    // Scale debug menu text before handing off to device.
    ctx.r5.u32 = AspectRatioPatches::AlignX(Scale(ctx.r5.u32));
    ctx.r6.u32 = Scale(ctx.r6.u32);

    __imp__sub_8259A638(ctx, base);
}

// Sonicteam::SoX::Graphics::Xenon::DeviceXenon::DrawText
// TODO: check if this is called anywhere else besides the debug menu, as
// restoring this could display debug text anywhere else in the game too.
PPC_FUNC(sub_8289CB70)
{
    const auto pText = reinterpret_cast<const char*>(base + ctx.r4.u32);

    auto pTextSeek = pText;

    while (*pTextSeek++);

    uint32_t textLengthInChars = pTextSeek - pText;
    uint32_t textLengthInCharsNoTerminator = textLengthInChars - 1;

    if (textLengthInChars > 0x7FFFFFFF || !textLengthInCharsNoTerminator)
        return;

    const auto text = os::locale::ConvertToUTF8(os::locale::Encoding::ShiftJIS, std::string(pText, textLengthInCharsNoTerminator));
    const auto position = ImVec2(ctx.r5.u32, ctx.r6.u32);

    auto color = IM_COL32_WHITE;

    if (ctx.r7.u32)
    {
        const auto pColor = reinterpret_cast<Sonicteam::SoX::ARGB8*>(base + ctx.r7.u32);

        color = IM_COL32(pColor->R(), pColor->G(), pColor->B(), pColor->A());
    }

    Video::EnqueueImGuiDraw([=]()
    {
        ImGui::GetBackgroundDrawList()->AddText(g_pFntArialUni, Scale(12), position, color, text.c_str());
    });
}

void StageSelectMode_SetMultiplayerGameMode(PPCRegister& r3)
{
    const auto pStageSelectMode = reinterpret_cast<Sonicteam::StageSelectMode*>(g_memory.Translate(r3.u32));

    // The mods expect a mission, as in normal play, but the stage list starts stages without one.
    // Automated tests name the stage and mission here, such as "wvo/sonic/a:scripts/mission/0001/mission.lua".
    if (const char* pMission = std::getenv("SOLEANNA_TEST_MISSION"); pMission && *pMission)
    {
        LOGFN("Starting {} instead of {}", pMission, pStageSelectMode->m_pSelectedStageMap->m_Name.c_str());
        pStageSelectMode->m_pSelectedStageMap->m_Name = pMission;

        // These are single player tests, so the multiplayer check below isn't needed.
        return;
    }


#ifdef SOLEANNA_CORE
    // Without a mission, the mods' scripts crash. Give the stage one that starts there.
    static constexpr std::pair<std::string_view, const char*> s_missions[] =
    {
#include "debug_stages.inc"
    };

    if (const std::string stage = pStageSelectMode->m_pSelectedStageMap->m_Name.c_str(); stage.find(':') == std::string::npos)
    {
        for (const auto& [name, pMission] : s_missions)
        {
            if (name != stage)
                continue;

            const auto start = fmt::format("{}:scripts/mission/{}.lua", stage, pMission);
            LOGFN("Starting {}", start);
            pStageSelectMode->m_pSelectedStageMap->m_Name = start.c_str();
            break;
        }
    }
#endif
    const auto selectedStageParams = std::string_view(pStageSelectMode->m_pSelectedStageMap->m_Name.c_str());
    const auto delimiterPos = selectedStageParams.find(':');

    if (delimiterPos == std::string_view::npos)
        return;

    // Splits on the colon delimiter to get the Lua script path.
    // The left hand side is the area path, and the right hand side is the script path.
    const auto missionPath = selectedStageParams.substr(delimiterPos + 1);

    const auto pResourceManager = Sonicteam::SoX::ResourceManager::GetInstance();
    const auto pMissionScript = pResourceManager->LoadResource<Sonicteam::LuaSystem, Sonicteam::LuaSystemManager>(missionPath.data());

    if (!pMissionScript)
        return;

    if (const auto pMissionInfoTable = pMissionScript->GetTableNode("g_mission_information"))
    {
        if (const auto pRule = pMissionInfoTable->GetString("mission_userule"))
        {
            const auto pDoc = reinterpret_cast<Sonicteam::DocMarathonState*>(pStageSelectMode->m_pDoc.get());

            if (const auto pGameRuleContext = pDoc->m_spGameRuleContext)
            {
                if (strstr(pRule, "tag"))
                {
                    pGameRuleContext->m_GameMode = Sonicteam::GameRule::Context::GameMode_Tag;
                }
                else if (strstr(pRule, "battle"))
                {
                    pGameRuleContext->m_GameMode = Sonicteam::GameRule::Context::GameMode_Battle;
                }

                if (pGameRuleContext->m_GameMode != Sonicteam::GameRule::Context::GameMode_None)
                    g_isStageSelectMultiplayer = true;
            }
        }
    }

    pMissionScript->Destroy();
}

void StageSelectMode_SetMultiplayerContext(PPCRegister& r3, PPCRegister& r4)
{
    // The game counts everybody who starts in a stage, even the rivals of the boss battles, and makes it a match for that many players.
    if (LevelSelect::s_isSession)
    {
        const auto pGame = reinterpret_cast<Sonicteam::GameImp*>(g_memory.Translate(r3.u32));

        if (const auto pDoc = reinterpret_cast<Sonicteam::DocMarathonState*>(pGame->m_pDoc.get()); pDoc && pDoc->m_spGameRuleContext)
        {
            pDoc->m_spGameRuleContext->m_GameMode = Sonicteam::GameRule::Context::GameMode_None;
            pDoc->m_spGameRuleContext->m_PlayerCount = 1;
        }

        r4.u32 = 1;
        return;
    }

    if (!g_isStageSelectMultiplayer)
        return;

    const auto pGame = reinterpret_cast<Sonicteam::GameImp*>(g_memory.Translate(r3.u32));
    const auto pDoc = reinterpret_cast<Sonicteam::DocMarathonState*>(pGame->m_pDoc.get());
    
    int i{};

    // GameRule::Context requires the player names to be
    // populated in order for specific game modes to work.
    for (const auto& rPlayerInfo : pGame->m_PlayerInfo)
    {
        if (i >= pDoc->m_spGameRuleContext->m_PlayerNames.Capacity())
            break;

        if (rPlayerInfo.StartPlayer.empty())
            continue;

        auto name = std::string(rPlayerInfo.StartPlayer.c_str());

        // Infer player name from Lua script.
        if (const auto extensionPos = name.find(".lua"); extensionPos != std::string::npos)
            name = name.substr(0, extensionPos);

        pDoc->m_spGameRuleContext->m_PlayerNames[i] = name.c_str();

        i++;
    }

    r4.u32 = pDoc->m_spGameRuleContext->m_PlayerCount = pGame->GetPlayerCount();

    g_isStageSelectMultiplayer = false;
}

// Sonicteam::DocMarathonState::StartMainMode
PPC_FUNC_IMPL(__imp__sub_82161AB8);
PPC_FUNC(sub_82161AB8)
{
    if (!Config::BootDirectlyToDevTitle)
    {
        __imp__sub_82161AB8(ctx, base);
        return;
    }

    const auto pDoc = reinterpret_cast<Sonicteam::DocMarathonState*>(base + ctx.r3.u32);

    GuestToHostFunction<int>(sub_825E9E28, ctx.r3.u32, ctx.r4.u32);

#ifdef SOLEANNA_CORE
    // Legacy of Solaris uses the space of the developer menu's confirm code for its own
    // data, so nothing can be chosen there. Go to its first entry, StageSelect, instead.
    struct MenuEntry { xpointer<const char> pName; xpointer<Sonicteam::DocState> pState; };
    const auto pEntries = reinterpret_cast<const MenuEntry*>(base + 0x82B10A40);

    LOGFN("Opening {}", pEntries[0].pName.get());
    ctx.r3.u32 = g_memory.MapVirtual(pDoc->SetDocState(pEntries[0].pState.get()));
#else
    ctx.r3.u32 = g_memory.MapVirtual(pDoc->SetDocState(StateDevTitle::GetInstance()));
#endif
}

// Sonicteam::Player::Object::Update
PPC_FUNC_IMPL(__imp__sub_82195500);
PPC_FUNC(sub_82195500)
{
    const auto pPlayer = reinterpret_cast<Sonicteam::Player::Object*>(base + ctx.r3.u32);
    const auto pInputManager = pPlayer->GetInputManager();

    if (pPlayer->m_IsPlayer)
    {
        EpisodeGroups::s_face = -1;
        HudColours::SetCharacter(Playground::IsGuest(pPlayer) ? "sonic" : pPlayer->m_Name.c_str());
    }

    if (const auto pPosture = pPlayer->m_spPostureControl.get(); pPosture && pPlayer->m_IsPlayer)
    {
        float x = pPosture->m_Position.X, y = pPosture->m_Position.Y, z = pPosture->m_Position.Z;

        if (LevelSelect::GetStart(x, y, z))
        {
            pPosture->m_Position.X = x;
            pPosture->m_Position.Y = y;
            pPosture->m_Position.Z = z;
        }
    }

    // Automated tests can log the player's movement.
    if (static const bool s_logMovement = std::getenv("SOLEANNA_TEST_INPUT") && *std::getenv("SOLEANNA_TEST_INPUT"); s_logMovement && pPlayer->m_IsPlayer)
    {
        static uint32_t s_frame{};

        // Moves the player, "frame x y z; ...", such as to the goal of a stage. Each part is for the next
        // player that appears, and the frame counts from when it did.
        static const char* s_warp = std::getenv("SOLEANNA_TEST_WARP");
        static const void* s_warpPlayer{};
        static uint32_t s_warpFrame{};
        static bool s_warped{};
        uint32_t warpFrame{};
        float x{}, y{}, z{};

        if (s_warpPlayer != pPlayer)
        {
            s_warpPlayer = pPlayer;
            s_warpFrame = 0;
            s_warped = false;
            LOGN("[Player] appeared");
        }

        if (const auto pPosture = pPlayer->m_spPostureControl.get(); pPosture && !s_warped && s_warp && sscanf(s_warp, "%u %f %f %f", &warpFrame, &x, &y, &z) == 4 && s_warpFrame++ >= warpFrame)
        {
            LOGFN("[Player] moved to {} {} {}", x, y, z);
            pPosture->m_Position.X = x;
            pPosture->m_Position.Y = y;
            pPosture->m_Position.Z = z;
            s_warped = true;
            s_warp = strchr(s_warp, ';');
            s_warp = s_warp ? s_warp + 1 : nullptr;
        }

        if (const auto pPosture = pPlayer->m_spPostureControl.get(); pPosture && s_frame++ % 15 == 0)
        {
            LOGFN("[Player] {} {} position {:.0f} {:.0f} {:.0f} speed {:.0f} {:.0f} state {} animation {:X} stick {:.1f} {:.1f}", s_frame - 1, pPlayer->m_Name.c_str(), pPosture->m_Position.X.get(), pPosture->m_Position.Y.get(),
                pPosture->m_Position.Z.get(), pPosture->m_ForwardSpeed.get(), pPosture->m_VerticalSpeed.get(), pPlayer->GetStateMachine<Sonicteam::Player::State::Machine2>() ? pPlayer->GetStateMachine<Sonicteam::Player::State::Machine2>()->m_StateID.get() : 0, pPlayer->GetAnimationID(),
                pInputManager ? pInputManager->PadState.LeftStickX.get() : 9.0f, pInputManager ? pInputManager->PadState.LeftStickY.get() : 9.0f);
        }
    }

    if (pPlayer->m_IsPlayer && pInputManager)
    {
        PartnerSwap::Update(pPlayer, pInputManager->PadState);
        DebugMenu::BeforePlayerUpdate(pPlayer, pInputManager->PadState, ctx.f1.f64);

        if (Config::EnableDebugMode)
        {
            switch (pPlayer->m_SetupModuleIndexPostfix)
            {
                case 1:
                {
                    // Toggle debug posture on Select press.
                    if (pPlayer->m_SetupModuleIndexPrefix == 1 && pInputManager->PadState.IsPressed(Sonicteam::SoX::Input::PadButton_Back))
                    {
                        pPlayer->m_SetupModuleIndexPostfix = 2;
                        LOGN("Debug Mode: Enabled");
                    }

                    break;
                }

                case 2:
                {
                    // Toggle camera volume collision on B press.
                    if (pInputManager->PadState.IsPressed(Sonicteam::SoX::Input::PadButton_East))
                    {
                        const auto pGame = AppMarathonRecomp::GetInstance()->GetGame();
                        const auto pZock = pPlayer->FindPlugIn<Sonicteam::Player::Zock>("zock");
                        const auto collisionFilterInfo = pZock->m_spPhantomA->m_pRigidBody->m_collidable.m_broadPhaseHandle.m_collisionFilterInfo == 6 ? 0x383 : 6;

                        LOGFN("Camera Volumes: {}", collisionFilterInfo != 6 ? "Enabled" : "Disabled");

                        pZock->m_spPhantomA->m_pRigidBody->m_collidable.m_broadPhaseHandle.m_collisionFilterInfo = collisionFilterInfo;
                        pGame->GetPhysicsWorld<Sonicteam::SoX::Physics::Havok::WorldHavok>()->m_pWorld->updateCollisionFilterOnWorld(1, 1);
                    }

                    break;
                }
            }
        }
    }

    const auto deltaTime = ctx.f1.f64 * pPlayer->m_DeltaTime;

    __imp__sub_82195500(ctx, base);

    if (pPlayer->m_IsPlayer)
        DebugMenu::AfterPlayerUpdate(pPlayer);
    else
        Playground::AfterPartnerUpdate(pPlayer, deltaTime);
}

// Add missing SetupModuleDebug to table.
void PlayerDebugMode_RegisterLuaSetup(PPCRegister& str, PPCRegister& index)
{
    if (!Config::EnableDebugMode)
        return;

    const auto pString = reinterpret_cast<stdx::string*>(g_memory.Translate(str.u32));

    switch (index.u32)
    {
        case 0:
            *pString = "SetupModuleDebug";
            break;

        case 1:
            *pString = "SetupModule";
            break;

        case 2:
            *pString = "SetupModuleDebug";
            break;
    }
}

bool PlayerDebugMode_RemapDebugExitButton(PPCRegister& r30)
{
    const auto pPadState = reinterpret_cast<Sonicteam::SoX::Input::PadState*>(g_memory.Translate(r30.u32));

    if (pPadState->IsPressed(Sonicteam::SoX::Input::PadButton_Back))
    {
        LOGN("Debug Mode: Disabled");
        return true;
    }

    return false;
}

#if _DEBUG
// SpkHeapAlloc
PPC_FUNC_IMPL(__imp__sub_825E7918);
PPC_FUNC(sub_825E7918)
{
    os::logger::Log(fmt::format("Allocated {} bytes", ctx.r3.u32), os::logger::ELogType::Utility, "SpkHeap");
    __imp__sub_825E7918(ctx, base);
}

// SpkHeapFree
PPC_FUNC_IMPL(__imp__sub_825E7958);
PPC_FUNC(sub_825E7958)
{
    os::logger::Log(fmt::format("Freed 0x{:08X}", ctx.r3.u32), os::logger::ELogType::Utility, "SpkHeap");
    __imp__sub_825E7958(ctx, base);
}
#endif
