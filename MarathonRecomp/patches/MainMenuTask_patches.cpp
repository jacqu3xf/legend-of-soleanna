#include "MainMenuTask_patches.h"
#include <hid/message/messages.h>
#include <hid/hid.h>
#include <patches/aspect_ratio_patches.h>
#include <patches/csd_modifier.h>
#include <ui/achievement_menu.h>
#include <ui/button_window.h>
#include <ui/episode_groups.h>
#include <ui/game_window.h>
#include <ui/imgui_utils.h>
#include <ui/message_window.h>
#include <ui/options_menu.h>
#include <kernel/xam.h>
#include <locale/locale.h>
#include <user/config.h>
#include <user/paths.h>
#include <os/logger.h>
#include <app.h>
#include <exports.h>

static bool g_isMultiplayerP1KeyboardUser{};
static const char* g_pNotice{};

// The Game Room is a third entry in the extras, below the two that the game has.
static bool g_isInExtras{};
static bool g_isGameRoomSelected{};
static double g_cursorLoweredTime{};

// The text that became the one of the Game Room.
static Sonicteam::HudTextParts* g_pGameRoomText{};
static bool g_isGameRoomTitle{};

// The distance between two entries of the main menu.
static constexpr float ENTRY_HEIGHT = 60.0f;

// Where the game puts its own entries and titles.
static constexpr float ENTRY_OFFSET = -7.0f;
static constexpr float TITLE_OFFSET = -13.0f;
static constexpr float HIDDEN_OFFSET = -100000.0f;

enum MainMenuButtons : uint32_t
{
    MainMenuButtons_Up = 0x01,
    MainMenuButtons_Down = 0x02,
    MainMenuButtons_Accept = 0x10,
    MainMenuButtons_Back = 0x20
};

// The game counts the entries of every menu from a different number.
static constexpr uint32_t EXTRAS_CURSOR = 7 << 16;
static constexpr uint32_t THEATER_ROOM = 21 << 16;

static void SendMainMenuMessage(Sonicteam::MainMenuTask* pMainMenuTask, uint32_t state, uint32_t value)
{
    guest_stack_var<Sonicteam::Message::HUDMainMenu::MsgTransition> message(state, value);
    pMainMenuTask->m_spHUDMainMenu->ProcessMessage(message.get());
}

static void SetNativeText(Sonicteam::TextEntity* pText, const std::string& text)
{
    const auto wide = TransformUTF8ToWString(text);

    auto isSame = pText->m_Text.size() == wide.size();

    for (size_t i = 0; isSame && i < wide.size(); i++)
        isSame = ByteSwap(pText->m_Text.c_str()[i]) == wide[i];

    if (isSame)
        return;

    // The game copies the text and arranges its letters.
    const auto pGuestText = reinterpret_cast<be<char16_t>*>(Guest_New((wide.size() + 1) * sizeof(char16_t)));

    for (size_t i = 0; i <= wide.size(); i++)
        pGuestText[i] = wide.c_str()[i];

    GuestToHostFunction<void>(0x8262DB90, pText, pGuestText, nullptr);
    Guest_Delete(pGuestText);
}

static std::string GetNativeText(Sonicteam::TextEntity* pText)
{
    std::u16string text(pText->m_Text.c_str(), pText->m_Text.size());

    for (auto& c : text)
        c = ByteSwap(c);

    return std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t>().to_bytes(text);
}

// Gives one of the game's own texts other words. The game creates a text when it's first shown,
// so it stays out of sight until it has them.
static void SetNativeText(Sonicteam::HudTextParts* pText, const std::string& text, float offsetY)
{
    const auto pEntity = pText->m_spTextEntity.get();

    if (pEntity)
        SetNativeText(pEntity, text);

    pText->m_OffsetY = pEntity ? offsetY : HIDDEN_OFFSET;
}

// The Game Room is an entry that the game has, but never uses. It follows the one of the theater, one line lower.
static void UpdateGameRoomTexts(Sonicteam::HUDMainMenu* pHUDMainMenu)
{
    static constexpr const char* UNUSED_ENTRY = "download";
    static constexpr const char* THEATER_ENTRY = "movietheater";

    const auto pRoot = pHUDMainMenu->m_spHudTextRoot.Get();

    if (!pRoot)
        return;

    if (const auto pUnused = pRoot->Find("main_menu", UNUSED_ENTRY))
    {
        pUnused->m_CastName = THEATER_ENTRY;
        g_pGameRoomText = pUnused;
    }

    for (auto pText = pRoot; pText; pText = pText->m_spNext.Get())
    {
        if (pText == g_pGameRoomText)
            SetNativeText(pText, Localise("GameRoom_Name"), ENTRY_OFFSET + ENTRY_HEIGHT);
    }

    // Its page has the title of the theater's page.
    static std::string s_theaterTitle{};

    if (const auto pTitle = pRoot->Find("movietheater_select", THEATER_ENTRY))
    {
        const auto pEntity = pTitle->m_spTextEntity.get();

        if (MainMenuTaskPatches::s_state == Sonicteam::MainMenuTask::MainMenuState_TheaterRoom)
            g_isGameRoomTitle = false;

        if (g_isGameRoomTitle)
        {
            if (pEntity && s_theaterTitle.empty())
            {
                std::u16string original(pEntity->m_Text.c_str(), pEntity->m_Text.size());

                for (auto& c : original)
                    c = ByteSwap(c);

                s_theaterTitle = std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t>().to_bytes(original);
            }

            SetNativeText(pTitle, Localise("GameRoom_Name"), TITLE_OFFSET);
        }
        else
        {
            if (pEntity && !s_theaterTitle.empty())
                SetNativeText(pEntity, s_theaterTitle);

            s_theaterTitle.clear();
            pTitle->m_OffsetY = TITLE_OFFSET;
        }
    }
}

// Lends a text of the game other words, until it gets its own back.
static void LendNativeText(Sonicteam::HudTextParts* pText, const char* pWords, float offset)
{
    static std::map<std::string, std::string> s_originals{};
    const auto pEntity = pText->m_spTextEntity.get();

    if (!pEntity)
        return;

    auto& rOriginal = s_originals[std::string(pText->m_SceneName.c_str()) + "/" + pText->m_CastName.c_str()];

    if (!pWords)
    {
        if (!rOriginal.empty())
            SetNativeText(pEntity, rOriginal);

        rOriginal.clear();
        pText->m_OffsetY = offset;
        return;
    }

    if (rOriginal.empty())
        rOriginal = GetNativeText(pEntity);

    SetNativeText(pText, Localise(pWords), offset);
}

// The page with the groups of episodes is the trial select with other words and a third line. It goes one line
// up, to where the trial select itself is, because it belongs to the episode select above.
static void UpdateGroupTexts(Sonicteam::HUDMainMenu* pHUDMainMenu)
{
    static Sonicteam::HudTextParts* s_pThird{};
    const auto pRoot = pHUDMainMenu->m_spHudTextRoot.Get();

    if (!pRoot)
        return;

    // The game never uses this one.
    if (const auto pUnused = pRoot->Find("main_menu", "ranking"))
    {
        pUnused->m_CastName = "town_trial";
        s_pThird = pUnused;
    }

    const auto isPage = EpisodeGroups::s_isPage;

    for (auto pText = pRoot; pText; pText = pText->m_spNext.Get())
    {
        const auto isMenu = pText->m_SceneName == "main_menu";

        if (pText == s_pThird)
        {
            if (isPage)
                SetNativeText(pText, Localise(EpisodeGroups::GetName(2)), ENTRY_OFFSET);
            else
                pText->m_OffsetY = HIDDEN_OFFSET;
        }
        else if (isMenu && pText->m_CastName == "act_trial")
            LendNativeText(pText, isPage ? EpisodeGroups::GetName(0) : nullptr, isPage ? ENTRY_OFFSET - ENTRY_HEIGHT : ENTRY_OFFSET);
        else if (isMenu && pText->m_CastName == "town_trial")
            LendNativeText(pText, isPage ? EpisodeGroups::GetName(1) : nullptr, isPage ? ENTRY_OFFSET - ENTRY_HEIGHT : ENTRY_OFFSET);
        else if (isMenu && pText->m_CastName == "trial_select")
            pText->m_OffsetY = isPage ? HIDDEN_OFFSET : ENTRY_OFFSET;
    }
}

// The text at the bottom. It fades to the one of this entry, or to nothing.
static void SetExtrasDescription(Sonicteam::MainMenuTask* pMainMenuTask, int index)
{
    const auto pExposition = pMainMenuTask->m_spMainMenuExpositionTask.Get();

    if (index < 0)
        GuestToHostFunction<void>(0x824FDB20, pExposition);
    else
        GuestToHostFunction<void>(0x824FDBC0, pExposition, reinterpret_cast<uint8_t*>(pMainMenuTask) + 564 + index * 8);
}

// Shows why something can't be opened, until the player has read it.
static bool UpdateNotice(Sonicteam::MainMenuTask* pMainMenuTask)
{
    static int s_result = -1;

    if (!g_pNotice)
        return false;

    pMainMenuTask->m_PressedButtons = 0;

    if (MessageWindow::Open(Localise(g_pNotice), &s_result) == MSG_CLOSED)
    {
        // It can be shown again.
        g_pNotice = nullptr;
        s_result = -1;
    }

    return true;
}

// A finished story fills the theater. The game can't show it while it's empty.
static bool IsTheaterEmpty(Sonicteam::MainMenuTask* pMainMenuTask)
{
    const auto& rFlags = pMainMenuTask->GetDoc<Sonicteam::DocMarathonState>()->m_SaveData.GlobalFlags;
    return rFlags[4145] == 0 && rFlags[4146] == 0 && rFlags[4147] == 0;
}

static void SetDescription(Sonicteam::MainMenuTask* pMainMenuTask, const std::string& text)
{
    const auto pExposition = pMainMenuTask->m_spMainMenuExpositionTask.Get();
    const auto pEntity = pExposition ? pExposition->m_spDescriptionEntity.get() : nullptr;

    if (!pEntity || text.empty() || GetNativeText(pEntity) == text)
        return;

    SetNativeText(pEntity, text);

    // The game knows the width after it has arranged the letters.
    pEntity->m_FieldDD = true;
    pEntity->Update();
    pEntity->m_X = (1280.0f - pEntity->m_Width) / 2.0f;
}

// The pages of the single player menu have their descriptions at fixed places.
static void ShowPageDescription(Sonicteam::MainMenuTask* pMainMenuTask, int offset)
{
    GuestToHostFunction<void>(0x824FDB20, pMainMenuTask->m_spMainMenuExpositionTask.Get());
    GuestToHostFunction<void>(0x824FDBC0, pMainMenuTask->m_spMainMenuExpositionTask.Get(), reinterpret_cast<uint8_t*>(pMainMenuTask) + offset);
}

static void SelectGameRoom(Sonicteam::MainMenuTask* pMainMenuTask)
{
    // The cursor of the theater, one line lower.
    MainMenuTaskPatches::s_cursorOffsetY = ENTRY_HEIGHT;
    SendMainMenuMessage(pMainMenuTask, 100, EXTRAS_CURSOR | 1);

    SetExtrasDescription(pMainMenuTask, -1);
    SetExtrasDescription(pMainMenuTask, 1);
    SetDescription(pMainMenuTask, Localise("GameRoom_Description"));
}

static void UpdateExtras(Sonicteam::MainMenuTask* pMainMenuTask)
{
    if (!g_isInExtras)
    {
        g_isInExtras = true;
        g_isGameRoomSelected = false;
    }

    if (UpdateNotice(pMainMenuTask))
        return;

    const auto buttons = pMainMenuTask->m_PressedButtons.get();

    if (OptionsMenu::s_isVisible || !buttons)
        return;

    auto& rIndex = pMainMenuTask->m_ExtrasSelectedIndex;

    if (!g_isGameRoomSelected && rIndex == 1 && (buttons & MainMenuButtons_Accept) != 0 && IsTheaterEmpty(pMainMenuTask))
    {
        Game_PlaySound("cannot_deside");
        g_pNotice = "MainMenu_Theater_Empty";
        pMainMenuTask->m_PressedButtons = 0;
        return;
    }

    if (!g_isGameRoomSelected)
    {
        // One entry further than the game goes.
        if ((buttons & (MainMenuButtons_Accept | MainMenuButtons_Back)) == 0 && ((rIndex == 1 && (buttons & MainMenuButtons_Down) != 0) || (rIndex == 0 && (buttons & MainMenuButtons_Up) != 0)))
        {
            rIndex = 1;
            SelectGameRoom(pMainMenuTask);
            Game_PlaySound("move");

            g_isGameRoomSelected = true;
            pMainMenuTask->m_PressedButtons = 0;
        }

        return;
    }

    if ((buttons & MainMenuButtons_Accept) != 0)
    {
        OptionsMenu::s_pMainMenuTask = pMainMenuTask;
        OptionsMenu::Open(false, true);

        Game_PlaySound("main_deside");

        // The entries make room, like they do for the theater.
        g_isGameRoomTitle = true;
        SendMainMenuMessage(pMainMenuTask, Sonicteam::HUDMainMenu::HUDMainMenuState_GoldMedalResultsCursorOutro, EXTRAS_CURSOR | 1);
        SendMainMenuMessage(pMainMenuTask, 21, EXTRAS_CURSOR | 1);
        SetExtrasDescription(pMainMenuTask, -1);

        pMainMenuTask->m_PressedButtons = 0;
    }
    else if ((buttons & MainMenuButtons_Back) != 0)
    {
        // The game does the rest.
        g_isGameRoomSelected = false;
    }
    else
    {
        if ((buttons & (MainMenuButtons_Up | MainMenuButtons_Down)) != 0)
        {
            rIndex = (buttons & MainMenuButtons_Up) != 0 ? 1 : 0;
            MainMenuTaskPatches::s_cursorOffsetY = 0.0f;
            SendMainMenuMessage(pMainMenuTask, 100, EXTRAS_CURSOR | rIndex.get());
            SetExtrasDescription(pMainMenuTask, -1);
            SetExtrasDescription(pMainMenuTask, rIndex);
            Game_PlaySound("move");
            g_isGameRoomSelected = false;
        }

        pMainMenuTask->m_PressedButtons = 0;
    }
}

void MainMenuTaskPatches::ReturnFromGameRoom(Sonicteam::MainMenuTask* pMainMenuTask)
{
    SendMainMenuMessage(pMainMenuTask, 89, THEATER_ROOM);
    SelectGameRoom(pMainMenuTask);
}

// Writes the save next to the old one first, so that nothing is lost if this goes wrong.
static bool WriteSave(Sonicteam::DocMarathonState* pDoc)
{
    const auto path = GetSaveFilePath(true);
    auto temporary = path;
    temporary += ".new";

    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);

    std::ofstream file(temporary, std::ios::binary);
    file.write(reinterpret_cast<const char*>(&pDoc->m_SaveData), sizeof(Sonicteam::SaveData));
    file.close();

    if (file)
        std::filesystem::rename(temporary, path, ec);

    if (!file || ec)
    {
        LOGFN_ERROR("[Save] Slot {} can't be written", g_saveSlot + 1);
        return false;
    }

    return true;
}

// A new game has its place from the start, and not only after the first save in the story.
static void ClaimSlot(Sonicteam::DocMarathonState* pDoc)
{
    static int s_slot = -1;
    const auto path = GetSaveFilePath(true);

    if (std::exchange(s_slot, g_saveSlot) == g_saveSlot || std::filesystem::exists(path) || !WriteSave(pDoc))
        return;

    XamSelectSave(path);
    LOGFN("[Save] Slot {} belongs to this game now", g_saveSlot + 1);
}

// Every step of the mode that the main menu belongs to.
// The game only reads the list of side stories and extras when it continues a save, and not for a new game.
PPC_FUNC_IMPL(__imp__sub_824A6408);
PPC_FUNC(sub_824A6408)
{
    constexpr uint32_t STEP_MENU = 6;

    const auto pMode = reinterpret_cast<be<uint32_t>*>(base + ctx.r3.u32);

    __imp__sub_824A6408(ctx, base);

    const auto pDoc = reinterpret_cast<Sonicteam::DocMarathonState*>(g_memory.Translate(pMode[22].get()));

    // The menu makes its figures from this list, so it has to be there before the menu.
    if (pMode[21] != STEP_MENU || !pDoc->GetDownloadContext()->m_Episodes.empty())
        return;

    const auto result = ctx.r3;

    // The game puts its work with files between these two calls.
    const auto setBusy = [=](int isBusy)
    {
        const auto pVftable = reinterpret_cast<be<uint32_t>*>(g_memory.Translate(reinterpret_cast<be<uint32_t>*>(pDoc)->get()));
        GuestToHostFunction<void>(pVftable[50].get(), pDoc, isBusy);
    };

    setBusy(1);
    GuestToHostFunction<void>(0x82165B80, pDoc->GetDownloadContext());
    setBusy(0);

    LOGFN("[Episodes] {} read for a new game", pDoc->GetDownloadContext()->m_Episodes.size());
    ctx.r3 = result;
}

constexpr int SINGLE_PLAYER = 1 << 16;
constexpr int EPISODES = 3 << 16;
constexpr int TRIALS = 4 << 16;
constexpr int DESCRIPTION_TRIALS = 420;

static int GetSelectedEpisode(Sonicteam::MainMenuTask* pMainMenuTask, int place = 180)
{
    const auto pBytes = reinterpret_cast<uint8_t*>(pMainMenuTask);

    return GuestToHostFunction<int>(0x824C5880, pBytes + 88, reinterpret_cast<be<uint32_t>*>(pBytes + place)->get());
}

static void SetState(Sonicteam::MainMenuTask* pMainMenuTask, int state)
{
    pMainMenuTask->m_State = Sonicteam::MainMenuTask::MainMenuState(state);
    pMainMenuTask->m_IsChangingState = 0;
    pMainMenuTask->m_PressedButtons = 0;
}

static void ShowGroup(Sonicteam::MainMenuTask* pMainMenuTask, int message)
{
    const auto index = EpisodeGroups::s_index;

    // The third line has the cursor of the second one, a line lower.
    MainMenuTaskPatches::s_cursorOffsetY = index == 2 ? 0.0f : -ENTRY_HEIGHT;
    SendMainMenuMessage(pMainMenuTask, message, TRIALS | std::min(index, 1));
    ShowPageDescription(pMainMenuTask, DESCRIPTION_TRIALS + std::min(index, 1) * 8);
    SetDescription(pMainMenuTask, Localise(EpisodeGroups::GetDescription(index)));
}

// Single Player > Episode Select > Main Story, Side Story or Extras > the episodes of this group.
static void UpdateEpisodeGroups(Sonicteam::MainMenuTask* pMainMenuTask)
{
    using State = Sonicteam::MainMenuTask;

    const auto state = int(pMainMenuTask->m_State.get());
    const auto buttons = pMainMenuTask->m_PressedButtons.get();

    static std::string s_notice{};
    static int s_result = -1;
    static bool s_isReturning{};

    if (!s_notice.empty())
    {
        pMainMenuTask->m_PressedButtons = 0;

        if (MessageWindow::Open(s_notice, &s_result) == MSG_CLOSED)
        {
            s_notice.clear();
            s_result = -1;
        }

        return;
    }

    static int s_lastState{};

    if (static const auto s_isLogged = std::getenv("SOLEANNA_TEST_INPUT") != nullptr; s_isLogged && state != s_lastState)
        LOGFN("[Menu] State {} at {:.2f}", state, ImGui::GetTime());

    // Between the trial select and the list of acts. The list of characters is the one of the episodes.
    if (!EpisodeGroups::s_isPage && state >= State::MainMenuState_TrialSelect && state <= State::MainMenuState_TownTrial + 1)
    {
        EpisodeGroups::s_group = pMainMenuTask->m_FieldBC == 0 ? EpisodeGroups::Group_ActTrial : EpisodeGroups::Group_TownTrial;

        if (state == State::MainMenuState_TrialSelect && s_lastState != state)
            EpisodeGroups::NameEpisodes();
    }

    s_lastState = state;
    MainMenuTaskPatches::s_isHurrying = EpisodeGroups::s_isPage ? state == 8 || state == 12 || state == 7 || state == 5 : s_isReturning;

    switch (state)
    {
        case State::MainMenuState_MainMenu:
            EpisodeGroups::s_isPage = false;
            EpisodeGroups::s_group = EpisodeGroups::Group_None;
            s_notice = EpisodeGroups::TakeNews();

            // Otherwise the same news would come again until the next save in the story.
            if (!s_notice.empty())
                WriteSave(static_cast<Sonicteam::DocMarathonState*>(pMainMenuTask->m_pDoc.get()));

            break;

        case State::MainMenuState_SinglePlayer:
            EpisodeGroups::s_group = EpisodeGroups::Group_None;
            EpisodeGroups::s_isPage = false;
            EpisodeGroups::s_face = -1;

            if (!s_isReturning && ((buttons & MainMenuButtons_Accept) == 0 || pMainMenuTask->m_SinglePlayerSelectedIndex != 0))
                break;

            if (!s_isReturning)
            {
                Game_PlaySound("main_deside");
                EpisodeGroups::s_index = 0;
            }

            s_isReturning = false;
            EpisodeGroups::s_isPage = true;
            EpisodeGroups::NameEpisodes();
            SendMainMenuMessage(pMainMenuTask, 101, SINGLE_PLAYER | 1);
            SendMainMenuMessage(pMainMenuTask, 8, TRIALS | 1);
            pMainMenuTask->m_FieldBC = 0;
            SetExtrasDescription(pMainMenuTask, -1);
            SetState(pMainMenuTask, 12);
            break;

        // The page appears.
        case 12:
            if (!EpisodeGroups::s_isPage || !pMainMenuTask->m_IsChangingState)
                break;

            EpisodeGroups::s_group = EpisodeGroups::Group_None;
            ShowGroup(pMainMenuTask, 102);
            SetState(pMainMenuTask, State::MainMenuState_TrialSelect);
            break;

        case State::MainMenuState_TrialSelect:
        {
            if (!EpisodeGroups::s_isPage || !buttons)
                break;

            auto& rIndex = EpisodeGroups::s_index;

            if ((buttons & MainMenuButtons_Accept) != 0)
            {
                Game_PlaySound("main_deside");
                EpisodeGroups::s_group = rIndex;
                *reinterpret_cast<be<uint32_t>*>(reinterpret_cast<uint8_t*>(pMainMenuTask) + 180) = 0;
                *reinterpret_cast<be<uint32_t>*>(reinterpret_cast<uint8_t*>(pMainMenuTask) + 184) = 0;

                // The page itself remembers the place in the last list, and this one may be shorter.
                if (pMainMenuTask->m_spHUDMainMenu)
                    *reinterpret_cast<be<uint32_t>*>(reinterpret_cast<uint8_t*>(pMainMenuTask->m_spHUDMainMenu.Get()) + 584) = 0;

                SendMainMenuMessage(pMainMenuTask, 103, TRIALS | std::min(rIndex, 1));
                SendMainMenuMessage(pMainMenuTask, 10, EPISODES);
                SendMainMenuMessage(pMainMenuTask, 8, EPISODES);
                MainMenuTaskPatches::s_cursorOffsetY = 0.0f;
                SetExtrasDescription(pMainMenuTask, -1);
                SetState(pMainMenuTask, 8);
            }
            else if ((buttons & MainMenuButtons_Back) != 0)
            {
                // The game goes back to the single player menu by itself.
                MainMenuTaskPatches::s_cursorOffsetY = 0.0f;
                pMainMenuTask->m_FieldBC = 0;
            }
            else
            {
                if ((buttons & (MainMenuButtons_Up | MainMenuButtons_Down)) != 0)
                {
                    rIndex = (rIndex + ((buttons & MainMenuButtons_Down) != 0 ? 1 : 2)) % 3;
                    Game_PlaySound("move");
                    ShowGroup(pMainMenuTask, 28);
                }

                pMainMenuTask->m_PressedButtons = 0;
            }

            break;
        }

        case State::MainMenuState_SelectCharacter:
        {
            const auto episode = GetSelectedEpisode(pMainMenuTask, 196);

            if (EpisodeGroups::IsMainStory(episode))
                break;

            SetDescription(pMainMenuTask, EpisodeGroups::GetEpisodeDescription(episode));

            if ((buttons & MainMenuButtons_Accept) != 0 && !EpisodeGroups::IsUnlocked(episode))
            {
                Game_PlaySound("cannot_deside");
                s_notice = EpisodeGroups::GetLockedText(episode);
                pMainMenuTask->m_PressedButtons = 0;
            }

            break;
        }

        case State::MainMenuState_EpisodeSelect:
        {
            if (EpisodeGroups::s_group == EpisodeGroups::Group_None)
                break;

            const auto episode = GetSelectedEpisode(pMainMenuTask);

            SetDescription(pMainMenuTask, EpisodeGroups::GetEpisodeDescription(episode));
            EpisodeGroups::s_face = EpisodeGroups::GetFace(episode);

            if ((buttons & MainMenuButtons_Accept) != 0 && !EpisodeGroups::IsUnlocked(episode))
            {
                Game_PlaySound("cannot_deside");
                s_notice = EpisodeGroups::GetLockedText(episode);
                pMainMenuTask->m_PressedButtons = 0;
            }
            else if ((buttons & MainMenuButtons_Back) != 0)
            {
                // The game goes back to the single player menu, and from there to the three groups.
                s_isReturning = true;
            }

            break;
        }
    }
}

// Which episodes there are. The pages count their places in this list.
PPC_FUNC_IMPL(__imp__sub_824C5658);
PPC_FUNC(sub_824C5658)
{
    const auto pList = reinterpret_cast<be<uint32_t>*>(base + ctx.r4.u32);

    __imp__sub_824C5658(ctx, base);

    if (EpisodeGroups::s_group == EpisodeGroups::Group_None || !pList[1])
        return;

    const auto pFirst = reinterpret_cast<be<uint32_t>*>(base + pList[1].get());
    std::vector<uint32_t> episodes(pFirst, pFirst + (pList[2] - pList[1]) / 4);

    EpisodeGroups::Filter(episodes, (pList[3] - pList[1]) / 4);

    for (size_t i = 0; i < episodes.size(); i++)
        pFirst[i] = episodes[i];

    pList[2] = pList[1] + uint32_t(episodes.size() * 4);
}

// The episode at a place in this list. The game stops with a fatal error when the list is shorter than that.
PPC_FUNC_IMPL(__imp__sub_824C5880);
PPC_FUNC(sub_824C5880)
{
    if (EpisodeGroups::s_group != EpisodeGroups::Group_None)
    {
        guest_stack_var<std::array<be<uint32_t>, 4>> list{};
        auto& rList = *list.get();

        for (auto& rValue : rList)
            rValue = 0;

        GuestToHostFunction<void>(sub_824C5658, ctx.r3.u32, list.get(), 1);

        const auto count = (rList[2] - rList[1]) / 4;

        if (rList[1])
            GuestToHostFunction<void>(0x82186190, rList[1].get());

        if (ctx.r4.u32 >= count)
        {
            LOGFN_WARNING("[Episodes] Place {} of {} in group {}", ctx.r4.u32, count, EpisodeGroups::s_group);

            ctx.r4.u32 = 0;

            if (!count)
            {
                ctx.r3.u32 = 0;
                return;
            }
        }
    }

    __imp__sub_824C5880(ctx, base);
}

// Sonicteam::MainMenuTask::Update
PPC_FUNC_IMPL(__imp__sub_824FFCF8);
PPC_FUNC(sub_824FFCF8)
{
    const auto pMainMenuTask = reinterpret_cast<Sonicteam::MainMenuTask*>(base + ctx.r3.u32);
    const auto pHUDMainMenu = pMainMenuTask->m_spHUDMainMenu;
    const auto pDoc = pMainMenuTask->GetDoc<Sonicteam::DocMarathonState>();

#ifdef MARATHON_RECOMP_OPTIONS_MENU
    if (pHUDMainMenu)
    {
        // Hide original "OPTIONS" title.
        if (const auto pOptionsSelect = pHUDMainMenu->m_spHudTextRoot->Find("options_select", "options"))
            pOptionsSelect->m_Priority = -1.0f;

        UpdateGameRoomTexts(pHUDMainMenu.Get());
        UpdateGroupTexts(pHUDMainMenu.Get());

        // The extras are open from the start, so their title isn't grey.
        for (auto pText = pHUDMainMenu->m_spHudTextRoot.Get(); pText; pText = pText->m_spNext.Get())
        {
            if (pText->m_CastName == "extra")
                pText->m_AlignmentFlags = pText->m_AlignmentFlags.get() & ~0x10;
            else if (pText->m_SceneName == "main_menu" && pText->m_CastName == "movietheater" && pText != g_pGameRoomText)
                pText->m_AlignmentFlags = (pText->m_AlignmentFlags.get() & ~0x10) | (IsTheaterEmpty(pMainMenuTask) ? 0x10 : 0);
        }

        // Apply life counter hint to save data text.
        const auto pSaveDataText02 = pHUDMainMenu->m_spHudTextRoot->Find("savedate", "savedata_text02");
        if (pSaveDataText02 && pSaveDataText02->m_spTextEntity)
            SetTextEntityModifier(pSaveDataText02->m_spTextEntity.get(), CSD_LIFE_COUNTER);
    }

    ClaimSlot(pDoc);
    UpdateEpisodeGroups(pMainMenuTask);

    auto isOpeningExtras = false;

    if (pMainMenuTask->m_State == Sonicteam::MainMenuTask::MainMenuState_Extras)
    {
        UpdateExtras(pMainMenuTask);
        g_cursorLoweredTime = ImGui::GetTime();
    }
    else
    {
        g_isInExtras = false;

        // The cursor fades out where it was, and then other menus use it.
        if (!EpisodeGroups::s_isPage && ImGui::GetTime() - g_cursorLoweredTime > 0.5)
            MainMenuTaskPatches::s_cursorOffsetY = 0.0f;
    }

    switch (pMainMenuTask->m_State)
    {
        case Sonicteam::MainMenuTask::MainMenuState_MainMenu:
        {
            if (UpdateNotice(pMainMenuTask))
                break;

            // Not adapted to the mods yet.
            if (pMainMenuTask->m_MainMenuSelectedIndex == 1 && (pMainMenuTask->m_PressedButtons.get() & MainMenuButtons_Accept) != 0)
            {
                Game_PlaySound("main_deside");
                g_pNotice = "MainMenu_Multiplayer_NotYet";
                pMainMenuTask->m_PressedButtons = 0;
                break;
            }

            // The extras are open from the start. The game looks at these flags, which a finished story sets.
            if (pMainMenuTask->m_MainMenuSelectedIndex == 2 && (pMainMenuTask->m_PressedButtons.get() & MainMenuButtons_Accept) != 0)
                isOpeningExtras = true;

            if (pMainMenuTask->m_MainMenuSelectedIndex != 3)
                break;

            if (!OptionsMenu::s_isVisible && (pMainMenuTask->m_PressedButtons.get() & 0x10) != 0)
            {
                OptionsMenu::s_pMainMenuTask = pMainMenuTask;
                OptionsMenu::Open();

                Game_PlaySound("main_deside");

                pMainMenuTask->m_State = Sonicteam::MainMenuTask::MainMenuState_MainMenu;
                pMainMenuTask->m_PressedButtons = 0;

                guest_stack_var<Sonicteam::Message::HUDMainMenu::MsgSetCursor> msgSetCursor
                (
                    Sonicteam::HUDMainMenu::HUDMainMenuState_MainCursorOutro,
                    pMainMenuTask->m_MainMenuSelectedIndex
                );

                // Play cursor outro animation.
                pHUDMainMenu->ProcessMessage(msgSetCursor.get());

                guest_stack_var<Sonicteam::Message::HUDMainMenu::MsgTransition> msgTransition
                (
                    Sonicteam::HUDMainMenu::HUDMainMenuState_OptionsOutro, 3
                );

                // Play main menu -> options transition.
                pHUDMainMenu->ProcessMessage(msgTransition.get());
            }

            break;
        }

        case Sonicteam::MainMenuTask::MainMenuState_Multiplayer:
        {
            const auto& rPadState = pDoc->m_InputManagers[0]->PadState;

            if (rPadState.IsPressed(Sonicteam::SoX::Input::PadButton_South) ||
                rPadState.IsPressed(Sonicteam::SoX::Input::PadButton_West))
            {
                const auto pMutator = HID::GetManager()->GetMutator();

                // Assign keyboard to Player 1, if they entered the character select via the keyboard.
                if (pMutator && pMutator->GetType() != HID::PeripheralType::Gamepad)
                {
                    HID::GetManager()->ProcessMessage<HID::MsgSetKeyboardUser>(0);
                    HID::GetManager()->GetUser(0)->Lock();
                    g_isMultiplayerP1KeyboardUser = true;
                }
            }

            break;
        }

        case Sonicteam::MainMenuTask::MainMenuState_Tag:
        case Sonicteam::MainMenuTask::MainMenuState_Battle:
        {
            if (pDoc->m_InputManagers[0]->PadState.IsPressed(Sonicteam::SoX::Input::PadButton_East))
            {
                if (g_isMultiplayerP1KeyboardUser)
                {
                    // Restore original gamepad locations from keyboard assignment.
                    HID::GetManager()->ProcessMessage<HID::MsgPopGamepads>(0);
                    HID::GetManager()->GetUser(0)->Unlock();
                    g_isMultiplayerP1KeyboardUser = false;
                }
            }

            break;
        }
    }

    static bool s_isReturningFromOptionsMenu{};

    if (OptionsMenu::s_isVisible)
    {
        pMainMenuTask->m_PressedButtons = 0;

        if (OptionsMenu::s_state == OptionsMenuState::Closing)
            s_isReturningFromOptionsMenu = true;
    }
    else if (s_isReturningFromOptionsMenu)
    {
        if ((pHUDMainMenu->m_CursorFlags.get() & 2) != 0)
        {
            // Prevent inputs leaking from the
            // options menu to the main menu.
            pMainMenuTask->m_PressedButtons = 0;
        }
        else
        {
            s_isReturningFromOptionsMenu = false;
        }
    }
#endif

#ifdef MARATHON_RECOMP_ACHIEVEMENT_MENU
    if (pHUDMainMenu)
    {
        // Hide original "GOLD MEDAL RESULTS" title.
        if (const auto pGoldMedalResultSelect = pHUDMainMenu->m_spHudTextRoot->Find("goldmedalresult_select", "goldmedalresult"))
            pGoldMedalResultSelect->m_Priority = -1.0f;
    }

    if (pMainMenuTask->m_State == Sonicteam::MainMenuTask::MainMenuState_GoldMedalResultsOpen)
        AchievementMenu::Open(pMainMenuTask);
#endif

    const auto pHUDButtonWindow = pMainMenuTask->m_pButtonWindowTask->m_spHUDButtonWindow.Get();

    // Hide duplicate button guide.
    SetTextEntityModifier(pHUDButtonWindow->m_spTextEntity.get(), CSD_SKIP);

    static float s_buttonWindowTextOffsetY{};
    auto& rButtonWindowTextOffsetY = pHUDButtonWindow->m_spHudTextParts->m_OffsetY;

    if (MainMenuTaskPatches::s_hideButtonWindow)
    {
        static constexpr double HIDE_TEXT_OFFSET = -100000.0f;

        if (rButtonWindowTextOffsetY != HIDE_TEXT_OFFSET)
        {
            // Move original button window text very far off screen to hide it.
            s_buttonWindowTextOffsetY = rButtonWindowTextOffsetY;
            rButtonWindowTextOffsetY = HIDE_TEXT_OFFSET;
        }
    }
    else
    {
        // Restore original button window text offset.
        rButtonWindowTextOffsetY = s_buttonWindowTextOffsetY;
    }

    MainMenuTaskPatches::s_state = Sonicteam::MainMenuTask::MainMenuState(pMainMenuTask->m_State.get());

    for (auto& event : MainMenuTaskPatches::s_events)
        event->Update(pMainMenuTask, ctx.f1.f64);

    auto& rExtrasFlag = pDoc->m_SaveData.GlobalFlags[4145];
    const auto extrasFlag = rExtrasFlag.get();

    if (isOpeningExtras)
        rExtrasFlag = 1;

    __imp__sub_824FFCF8(ctx, base);

    if (isOpeningExtras)
        rExtrasFlag = extrasFlag;
}

bool HUDGoldMedal_ShouldDestroyTable()
{
    return AchievementMenu::s_state == AchievementMenuState::ClosingGoldMedals ||
           AchievementMenu::s_state == AchievementMenuState::ClosingAchievements;
}

bool MainMenuTask_GoldMedalResults_SkipOutro()
{
    return AchievementMenu::s_state == AchievementMenuState::ClosingAchievements;
}
