#include "installer_wizard.h"

#include <sstream>
#include <apu/embedded_player.h>
#include <gpu/video.h>
#include <gpu/imgui/imgui_snapshot.h>
#include <hid/hid.h>
#include <install/game_builder.h>
#include <install/installer.h>
#include <locale/locale.h>
#include <patches/aspect_ratio_patches.h>
#include <ui/button_window.h>
#include <ui/common_menu.h>
#include <ui/fader.h>
#include <ui/game_window.h>
#include <ui/imgui_utils.h>
#include <ui/message_window.h>
#include <utils/host_thread.h>
#include <decompressor.h>
#include <exports.h>
#include <nfd.h>
#include <sdl_listener.h>

#include <res/images/installer/install_001.dds.h>
#include <res/images/installer/install_002.dds.h>
#include <res/images/installer/install_003.dds.h>
#include <res/images/installer/install_004.dds.h>
#include <res/images/installer/install_005.dds.h>
#include <res/images/installer/install_006.dds.h>
#include <res/images/installer/install_007.dds.h>
#include <res/images/installer/install_008.dds.h>
#include <res/images/installer/install_009.dds.h>
#include <res/images/common/sonicnext-dev.dds.h>
#include <res/credits.h>

static constexpr float COMMON_MENU_INTRO_TIME = 10.0f;
static constexpr float COMMON_FADE_TIME = 25.0f;

static constexpr float NAV_BUTTON_OFFSET_Y = 39.0f;
static constexpr float NAV_BUTTON_MARGIN = 48.0f;

static CommonMenu g_commonMenu{};

static std::array<std::unique_ptr<GuestTexture>, 9> g_installTextures{};
static std::unique_ptr<GuestTexture> g_upTexSonicNextDev{};

static double g_chevronTime{};
static double g_cursorArrowsTime{};
static double g_appearTime{};

static double g_alphaTime{};
static double g_alphaMotion{};

static bool g_isIntroAnim{ true };
static bool g_isDisappearing{};
static bool g_isQuitting{};

static std::filesystem::path g_installPath{};
static std::filesystem::path g_gameSourcePath{};
static std::array<std::filesystem::path, int(DLC::Count)> g_dlcSourcePaths{};
static std::array<bool, int(DLC::Count)> g_dlcInstalled{};
static bool g_isGameInstalled{};
static GameBuilder::Sources g_modSources{};
static bool g_isNewMod{};

// Looks through the chosen files on a thread of its own, because opening archives takes a moment.
static std::unique_ptr<HostThread> g_scanThread{};
static std::atomic<bool> g_isScanFinished{};
static std::vector<std::filesystem::path> g_scanPlaces{};
static std::filesystem::path g_scanGame{};
static std::array<std::filesystem::path, int(DLC::Count)> g_scanDLC{};
static GameBuilder::Sources g_scanMods{};

static Journal g_installerJournal{};
static Installer::Sources g_installerSources{};
static uint64_t g_installerAvailableSize{};
static std::unique_ptr<HostThread> g_installerThread{};
static double g_installerStartTime{};
static double g_installerEndTime{ DBL_MAX };
static float g_installerProgressRatioCurrent{};
static std::atomic<float> g_installerProgressRatioTarget{};
static std::atomic<bool> g_installerFinished{};
static std::atomic<bool> g_installerHalted{};
static std::atomic<bool> g_installerCancelled{};
static bool g_installerFailed{};
static std::string g_installerErrorMessage{};

struct InstallPicture
{
    int Texture;
    ImVec2 Position;
};

// The order in which the characters appear.
static constexpr std::array<InstallPicture, 9> g_installPictures =
{{
    { 0, {  90.0f,  90.0f } }, // Sonic
    { 1, { -20.0f,  90.0f } }, // Shadow
    { 2, { 100.0f,  10.0f } }, // Silver
    { 3, {   0.0f,  80.0f } }, // Tails
    { 6, {  40.0f,  90.0f } }, // Knuckles
    { 4, {  20.0f,  90.0f } }, // Rouge
    { 7, {-155.0f, 132.0f } }, // Omega
    { 8, {  70.0f,  20.0f } }, // Blaze
    { 5, {  60.0f,  90.0f } }  // Amy
}};

const char* g_languageText[] =
{
    "English",  // English
    "日本語",    // Japanese
    "Deutsch",  // German
    "Français", // French
    "Español",  // Spanish
    "Italiano"  // Italian
};

const ELanguage g_languageEnum[] =
{
    ELanguage::English,
    ELanguage::Japanese,
    ELanguage::German,
    ELanguage::French,
    ELanguage::Spanish,
    ELanguage::Italian
};

enum class WizardPage
{
    SelectLanguage,
    Introduction,
    SelectGame,
    GetMods,
    CheckSpace,
    Installing,
    InstallSucceeded,
    InstallFailed,
};

enum class MessagePromptSource
{
    Unknown,
    Next,
    Back
};

static WizardPage g_firstPage{};
static WizardPage g_currentPage = g_firstPage;

static std::string g_currentMessagePrompt{};

// A short message below the box, which leaves everything else in view.
static std::string g_banner{};
static double g_bannerTime{};

static MessagePromptSource g_currentMessagePromptSource{};
static bool g_currentMessagePromptConfirmation{};
static int g_currentMessageResult{ -1 };

static std::list<std::filesystem::path> g_currentPickerResults{};
static std::atomic<bool> g_currentPickerResultsReady{};
static std::string g_currentPickerErrorMessage{};
static std::unique_ptr<HostThread> g_currentPickerThread{};

static bool g_currentPickerVisible{};
static bool g_currentPickerFolderMode{};

static int g_currentCursorIndex{ -1 };
static int g_currentCursorDefault{};
static bool g_currentCursorAccepted{};
static bool g_currentCursorBack{};
static std::vector<std::pair<ImVec2, ImVec2>> g_currentCursorRects{};

static std::string g_creditsStr{};

static void SetMusic(bool isOn, float volume)
{
    EmbeddedPlayer::s_isMusicOn = isOn;
    EmbeddedPlayer::s_musicVolume = std::clamp(volume, 0.0f, 1.0f);
    EmbeddedPlayer::UpdateMusicVolume();
}

// The music can be changed on every page.
static void ChangeMusic(int direction)
{
    if (direction == 0)
        SetMusic(!EmbeddedPlayer::s_isMusicOn, EmbeddedPlayer::s_musicVolume);
    else
        SetMusic(true, std::round(EmbeddedPlayer::s_musicVolume * 10.0f + direction) / 10.0f);

    Game_PlaySound("move");
}

class SDLEventListenerForInstaller : public SDLEventListener
{
    ImVec2 m_joypadAxis = {};

public:
    bool OnSDLEvent(SDL_Event* event) override
    {
        if (!InstallerWizard::s_isVisible || g_isDisappearing)
            return false;

        auto noModals = g_currentMessagePrompt.empty() && !g_currentPickerVisible;

        if (event->type == SDL_EVENT_QUIT && g_currentPage == WizardPage::Installing)
        {
            // Pretend the back button was pressed if the user tried quitting during installation.
            // This condition is above the rest of the event processing as we want to block the exit
            // button while there's confirmation message is open as well.
            if (noModals)
                g_currentCursorBack = true;

            return true;
        }

        if (!noModals || !HID::IsInputAllowed())
            return false;

        // Any of the usual buttons closes the message.
        if (!g_banner.empty())
        {
            const auto isKey = event->type == SDL_EVENT_KEY_DOWN && (event->key.scancode == SDL_SCANCODE_RETURN || event->key.scancode == SDL_SCANCODE_KP_ENTER || event->key.scancode == SDL_SCANCODE_ESCAPE);
            const auto isButton = event->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && (event->gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH || event->gbutton.button == SDL_GAMEPAD_BUTTON_EAST);
            const auto isClick = event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && event->button.button == SDL_BUTTON_LEFT;

            if (isKey || isButton || isClick)
            {
                g_banner.clear();
                Game_PlaySound("main_deside");
            }

            return false;
        }

        constexpr auto axisValueRange = 32767.0f;
        constexpr auto axisTapRange = 0.5f;
        auto newCursorIndex = -1;
        auto tapDirection = ImVec2();

        switch (event->type)
        {
            case SDL_EVENT_KEY_DOWN:
            {
                switch (event->key.scancode)
                {
                    case SDL_SCANCODE_LEFT:
                    case SDL_SCANCODE_RIGHT:
                        tapDirection.x = (event->key.scancode == SDL_SCANCODE_RIGHT) ? 1.0f : -1.0f;
                        break;

                    case SDL_SCANCODE_UP:
                    case SDL_SCANCODE_DOWN:
                        tapDirection.y = (event->key.scancode == SDL_SCANCODE_DOWN) ? 1.0f : -1.0f;
                        break;

                    case SDL_SCANCODE_RETURN:
                    case SDL_SCANCODE_KP_ENTER:
                        g_currentCursorAccepted = (g_currentCursorIndex >= 0);
                        break;

                    case SDL_SCANCODE_ESCAPE:
                        g_currentCursorBack = true;
                        break;

                    case SDL_SCANCODE_M:
                        ChangeMusic(0);
                        break;

                    case SDL_SCANCODE_MINUS:
                    case SDL_SCANCODE_KP_MINUS:
                        ChangeMusic(-1);
                        break;

                    case SDL_SCANCODE_EQUALS:
                    case SDL_SCANCODE_KP_PLUS:
                        ChangeMusic(1);
                        break;
                }

                break;
            }

            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            {
                switch (event->gbutton.button)
                {
                    case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
                        tapDirection = { -1.0f, 0.0f };
                        break;

                    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
                        tapDirection = { 1.0f, 0.0f };
                        break;

                    case SDL_GAMEPAD_BUTTON_DPAD_UP:
                        tapDirection = { 0.0f, -1.0f };
                        break;

                    case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
                        tapDirection = { 0.0f, 1.0f };
                        break;

                    case SDL_GAMEPAD_BUTTON_SOUTH:
                        g_currentCursorAccepted = (g_currentCursorIndex >= 0);
                        break;

                    case SDL_GAMEPAD_BUTTON_EAST:
                        g_currentCursorBack = true;
                        break;

                    case SDL_GAMEPAD_BUTTON_NORTH:
                        ChangeMusic(0);
                        break;

                    case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
                        ChangeMusic(-1);
                        break;

                    case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
                        ChangeMusic(1);
                        break;
                }

                break;
            }

            case SDL_EVENT_GAMEPAD_AXIS_MOTION:
            {
                if (event->gaxis.axis < 2)
                {
                    auto newAxisValue = event->gaxis.value / axisValueRange;
                    auto sameDirection = (newAxisValue * m_joypadAxis[event->gaxis.axis]) > 0.0f;
                    auto wasInRange = abs(m_joypadAxis[event->gaxis.axis]) > axisTapRange;
                    auto isInRange = abs(newAxisValue) > axisTapRange;

                    if (sameDirection && !wasInRange && isInRange)
                        tapDirection[event->gaxis.axis] = newAxisValue;

                    m_joypadAxis[event->gaxis.axis] = newAxisValue;
                }

                break;
            }

            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_MOTION:
            {
                for (size_t i = 0; i < g_currentCursorRects.size(); i++)
                {
                    auto &currentRect = g_currentCursorRects[i];

                    if (ImGui::IsMouseHoveringRect(currentRect.first, currentRect.second, false))
                    {
                        newCursorIndex = int(i);

                        if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && event->button.button == SDL_BUTTON_LEFT)
                            g_currentCursorAccepted = true;

                        break;
                    }
                }

                if (newCursorIndex < 0)
                    g_currentCursorIndex = -1;

                break;
            }
        }

        if (tapDirection.x != 0.0f || tapDirection.y != 0.0f)
        {
            if (g_currentCursorIndex >= g_currentCursorRects.size() || g_currentCursorIndex < 0)
            {
                newCursorIndex = g_currentCursorDefault;
            }
            else
            {
                auto& currentRect = g_currentCursorRects[g_currentCursorIndex];

                auto currentPoint = ImVec2
                (
                    (currentRect.first.x + currentRect.second.x) / 2.0f + tapDirection.x * (currentRect.second.x - currentRect.first.x) / 2.0f,
                    (currentRect.first.y + currentRect.second.y) / 2.0f + tapDirection.y * (currentRect.second.y - currentRect.first.y) / 2.0f
                );

                auto closestDistance = FLT_MAX;

                for (size_t i = 0; i < g_currentCursorRects.size(); i++)
                {
                    if (g_currentCursorIndex == i)
                        continue;

                    auto& targetRect = g_currentCursorRects[i];

                    auto targetPoint = ImVec2
                    (
                        (targetRect.first.x + targetRect.second.x) / 2.0f + tapDirection.x * (targetRect.first.x - targetRect.second.x) / 2.0f,
                        (targetRect.first.y + targetRect.second.y) / 2.0f + tapDirection.y * (targetRect.first.y - targetRect.second.y) / 2.0f
                    );

                    auto delta = ImVec2(targetPoint.x - currentPoint.x, targetPoint.y - currentPoint.y);
                    auto projectedDistance = delta.x * tapDirection.x + delta.y * tapDirection.y;
                    auto manhattanDistance = abs(delta.x) + abs(delta.y);

                    if (projectedDistance > 0.0f && manhattanDistance < closestDistance)
                    {
                        newCursorIndex = int(i);
                        closestDistance = manhattanDistance;
                    }
                }
            }
        }

        if (newCursorIndex >= 0)
        {
            if (g_currentCursorIndex != newCursorIndex)
            {
                Game_PlaySound("move");
                g_cursorArrowsTime = ImGui::GetTime();
            }

            g_currentCursorIndex = newCursorIndex;
        }

        return false;
    }
}
g_sdlEventListenerForInstaller;

static void LeaveInstallerWizard(bool isQuitting = false)
{
    g_isDisappearing = true;

    Fader::FadeOut
    (
        1.0f,

        [=]()
        {
            g_isQuitting = isQuitting;
            InstallerWizard::s_isVisible = false;
        }
    );
}

static int DLCIndex(DLC dlc)
{
    assert(dlc != DLC::Unknown);

    return (int)(dlc) - 1;
}

static void SetCurrentPage(WizardPage page)
{
    g_currentPage = page;
    g_cursorArrowsTime = ImGui::GetTime();

    if (g_currentPage == WizardPage::InstallSucceeded)
    {
        ButtonWindow::Open("Button_Select");
    }
    else if (g_currentPage != WizardPage::Installing)
    {
        auto key = "Button_SelectBack";

        if (g_currentPage == g_firstPage || g_currentPage == WizardPage::InstallFailed)
            key = "Button_SelectQuit";

        ButtonWindow::Open(key);
    }
    else if (g_currentPage == WizardPage::Installing)
    {
        ButtonWindow::Open("Button_Cancel");
    }
    else
    {
        ButtonWindow::Close();
    }
}

static bool PushCursorRect(ImVec2 min, ImVec2 max, bool& isPressed, bool isDefault = false)
{
    auto currentIndex = int(g_currentCursorRects.size());

    g_currentCursorRects.emplace_back(min, max);

    if (isDefault)
        g_currentCursorDefault = currentIndex;

    if (g_currentCursorIndex == currentIndex)
    {
        if (g_currentCursorAccepted)
        {
            isPressed = true;
            g_currentCursorAccepted = false;
        }

        return true;
    }

    return false;
}

static void DrawProgressBar(ImVec2 originMin, ImVec2 originMax, float progress)
{
    auto& res = ImGui::GetIO().DisplaySize;
    auto  drawList = ImGui::GetBackgroundDrawList();

    auto pos = ImVec2(originMin.x, originMax.y - Scale(NAV_BUTTON_OFFSET_Y, true));
    auto edgeUVs = PIXELS_TO_UV_COORDS(256, 256, 1, 0, 51, 45);
    auto stretchUVs = PIXELS_TO_UV_COORDS(256, 256, 51, 0, 51, 45);
    auto edgeWidth = Scale(50, true);
    auto edgeHeight = Scale(45, true);
    auto colour = IM_COL32(255, 255, 255, 255 * g_alphaMotion);

    auto leftEdgeMin = pos;
    auto leftEdgeMax = ImVec2(leftEdgeMin.x + edgeWidth, leftEdgeMin.y + edgeHeight);
    auto stretchMin = ImVec2(leftEdgeMax.x, leftEdgeMin.y);
    auto stretchMax = ImVec2(originMax.x - edgeWidth, leftEdgeMax.y);
    auto rightEdgeMin = ImVec2(stretchMax.x, stretchMin.y);
    auto rightEdgeMax = ImVec2(rightEdgeMin.x + edgeWidth, rightEdgeMin.y + edgeHeight);

    drawList->AddImage(g_upTexMainMenu8.get(), leftEdgeMin, leftEdgeMax, GET_UV_COORDS(edgeUVs), colour);
    drawList->AddImage(g_upTexMainMenu8.get(), stretchMin, stretchMax, GET_UV_COORDS(stretchUVs), colour);
    AddImageFlipped(g_upTexMainMenu8.get(), rightEdgeMin, rightEdgeMax, GET_UV_COORDS(edgeUVs), colour, true);

    auto gaugeOffsetX = Scale(41, true);
    auto gaugeHeight = Scale(11, true);
    auto gaugeMin = ImVec2(leftEdgeMin.x + gaugeOffsetX, (rightEdgeMin.y + edgeHeight / 2) - (gaugeHeight / 2) + Scale(1, true));
    auto gaugeMax = ImVec2(rightEdgeMax.x - gaugeOffsetX, gaugeMin.y + gaugeHeight / 2);

    drawList->AddRectFilled(gaugeMin, gaugeMax, IM_COL32(0, 0, 0, 255 * g_alphaMotion), Scale(10, true));
    drawList->AddRectFilled(gaugeMin, { gaugeMin.x + (gaugeMax.x - gaugeMin.x) * progress, gaugeMax.y }, IM_COL32(112, 250, 255, 255 * g_alphaMotion), Scale(10, true));
}

static bool ConvertPathSet(const nfdpathset_t *pathSet, std::list<std::filesystem::path> &filePaths)
{
    nfdpathsetsize_t pathSetCount = 0;

    if (NFD_PathSet_GetCount(pathSet, &pathSetCount) != NFD_OKAY)
        return false;

    for (nfdpathsetsize_t i = 0; i < pathSetCount; i++)
    {
        nfdnchar_t* pathSetPath = nullptr;

        if (NFD_PathSet_GetPathN(pathSet, i, &pathSetPath) != NFD_OKAY)
        {
            filePaths.clear();
            return false;
        }

        filePaths.emplace_back(std::filesystem::path(pathSetPath));

        NFD_PathSet_FreePathN(pathSetPath);
    }

    return true;
}

static void PickerThreadProcess()
{
    if (const auto pFolder = std::getenv("SOLEANNA_TEST_FOLDER"); pFolder && *pFolder)
    {
        g_currentPickerResults.emplace_back(pFolder);
        g_currentPickerResultsReady = true;
        return;
    }

    auto result = NFD_ERROR;

    const nfdpathset_t* pathSet;

    if (g_currentPickerFolderMode)
    {
        result = NFD_PickFolderMultipleN(&pathSet, nullptr);
    }
    else
    {
        result = NFD_OpenDialogMultipleN(&pathSet, nullptr, 0, nullptr);
    }
    
    if (result == NFD_OKAY)
    {
        auto pathsConverted = ConvertPathSet(pathSet, g_currentPickerResults);

        NFD_PathSet_Free(pathSet);
    }
    else if (result == NFD_ERROR)
    {
        g_currentPickerErrorMessage = NFD_GetError();
    }

    g_currentPickerResultsReady = true;
}

static void PickerStart(bool folderMode)
{
    if (g_currentPickerThread != nullptr)
    {
        g_currentPickerThread->Join();
        g_currentPickerThread.reset();
    }

    g_currentPickerResults.clear();
    g_currentPickerFolderMode = folderMode;
    g_currentPickerResultsReady = false;
    g_currentPickerVisible = true;

    // Optional single thread mode for testing on systems
    // that do not interact well with the separate thread
    // being used for NFD.
#ifdef __APPLE__
    constexpr bool singleThreadMode = true;
#else
    constexpr bool singleThreadMode = false;
#endif

    if (singleThreadMode)
        PickerThreadProcess();
    else
        g_currentPickerThread = std::make_unique<HostThread>("Picker Thread", PickerThreadProcess);
}

static void ScanThread()
{
    std::vector<std::filesystem::path> mods{};

    const auto isGame = [](const std::filesystem::path& path) { return Installer::parseGame(path); };

    for (const auto& place : g_scanPlaces)
    {
        std::error_code ec;

        if (!std::filesystem::is_directory(place, ec))
        {
            if (isGame(place))
                g_scanGame = place;
            else if (const auto dlc = Installer::parseDLC(place); dlc != DLC::Unknown)
                g_scanDLC[DLCIndex(dlc)] = place;
            else
                mods.push_back(place);

            continue;
        }

        mods.push_back(place);

        if (isGame(place))
            g_scanGame = place;

        std::filesystem::recursive_directory_iterator it(place, std::filesystem::directory_options::skip_permission_denied, ec);

        for (; !ec && it != std::filesystem::recursive_directory_iterator(); it.increment(ec))
        {
            std::error_code fileError;
            const auto isFolder = it->is_directory(fileError);

            if (it.depth() >= 2)
                it.disable_recursion_pending();

            auto extension = it->path().extension().string();
            std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) { return char(tolower(c)); });

            if (g_scanGame.empty() && (isFolder ? std::filesystem::exists(it->path() / "default.xex", fileError) : extension == ".iso") && isGame(it->path()))
                g_scanGame = it->path();
        }

        for (const auto& [path, dlc] : Installer::findDLC(place))
            g_scanDLC[DLCIndex(dlc)] = path;
    }

    if (!mods.empty())
        GameBuilder::FindMods(mods, g_scanMods);

    g_isScanFinished = true;
}

static void ScanStart(std::list<std::filesystem::path>& places)
{
    if (g_scanThread || places.empty())
        return;

    g_scanPlaces.assign(places.begin(), places.end());
    g_scanGame.clear();
    g_scanDLC.fill({});
    g_scanMods.clear();
    g_isScanFinished = false;
    g_scanThread = std::make_unique<HostThread>("Scan Thread", ScanThread);
}

static void ScanCheckResults()
{
    if (!g_scanThread || !g_isScanFinished)
        return;

    g_scanThread->Join();
    g_scanThread.reset();

    auto isFound = false;

    if (!g_scanGame.empty())
    {
        g_gameSourcePath = g_scanGame;
        isFound = true;
    }

    for (size_t i = 0; i < g_scanDLC.size(); i++)
    {
        if (g_scanDLC[i].empty())
            continue;

        g_dlcSourcePaths[i] = g_scanDLC[i];
        isFound = true;
    }

    for (const auto& [name, path] : g_scanMods)
    {
        g_modSources[name] = path;
        g_isNewMod = true;
        isFound = true;
    }

    Game_PlaySound(isFound ? "main_deside" : "cannot_deside");

    if (!isFound)
    {
        g_banner = Localise("Installer_Message_NothingFound");
        g_bannerTime = ImGui::GetTime();
    }
}

static bool HasAllMods()
{
    return std::all_of(std::begin(GameBuilder::Mods), std::end(GameBuilder::Mods), [](const GameBuilder::Mod& mod) { return g_modSources.contains(mod.Key); });
}

static bool IsBuildNeeded()
{
    return g_isNewMod || !GameBuilder::IsGameReady(g_installPath);
}

static void InstallerThread()
{
    const auto isCopying = g_installerSources.game != nullptr || !g_installerSources.dlc.empty();
    const auto isBuilding = IsBuildNeeded();
    const auto copyShare = !isBuilding ? 1.0f : isCopying ? 0.15f : 0.0f;

    // If user is being asked for confirmation on cancelling the installation, halt the installer from progressing further.
    // If they have confirmed it, return false to indicate the installer should fail and stop.
    const auto onProgress = [](float ratio)
    {
        g_installerProgressRatioTarget = ratio;
        g_installerHalted.wait(true);
        return !g_installerCancelled.load();
    };

    auto result = true;

    if (isCopying)
    {
        result = Installer::install(g_installerSources, g_installPath, false, g_installerJournal, std::chrono::seconds(isBuilding ? 0 : 1),
            [&]() { return onProgress(copyShare * float(double(g_installerJournal.progressCounter) / double(std::max<uint64_t>(g_installerJournal.progressTotal, 1)))); });

        if (!result)
            g_installerErrorMessage = g_installerJournal.lastErrorMessage;
    }

    if (result && isBuilding)
    {
        g_installerErrorMessage.clear();
        result = GameBuilder::Build(g_installPath, g_modSources, [&](float ratio) { return onProgress(copyShare + (1.0f - copyShare) * ratio); }, g_installerErrorMessage);

        // What a stopped installation leaves behind. Its programs need a moment to close their files.
        for (int i = 0; !result && i < 20; i++)
        {
            std::error_code ec, partialError;
            std::filesystem::remove_all(g_installPath / "mod.partial", partialError);
            std::filesystem::remove_all(g_installPath / "build", ec);

            if (!ec && !partialError)
                break;

            std::this_thread::sleep_for(std::chrono::milliseconds(250));
        }
    }

    if (!result)
    {
        g_installerFailed = true;

        if (g_installerCancelled)
            g_installerErrorMessage = Localise("Installer_Message_Cancelled");

        // Delete all files that were copied, unless only the mods were the problem. Then they don't have to be copied again.
        if (g_installerCancelled || g_installerJournal.lastResult != Journal::Result::Success)
            Installer::rollback(g_installerJournal);
    }

    g_installerFinished = true;
    g_installerCancelled = false;
}

static void InstallerStart()
{
    SetCurrentPage(WizardPage::Installing);

    g_installerStartTime = ImGui::GetTime();
    g_installerEndTime = DBL_MAX;
    g_installerProgressRatioCurrent = 0.0f;
    g_installerProgressRatioTarget = 0.0f;
    g_installerFailed = false;
    g_installerFinished = false;
    g_installerThread = std::make_unique<HostThread>("Installer Thread", InstallerThread);

    g_commonMenu.SetTitle(Localise("Installer_Header_Installing"));
}

static bool InstallerParseSources(std::string &errorMessage)
{
    std::error_code spaceInfoErrorCode;
    auto spaceInfo = std::filesystem::space(g_installPath, spaceInfoErrorCode);

    if (!spaceInfoErrorCode)
        g_installerAvailableSize = spaceInfo.available;

    Installer::Input installerInput{};

    if (!g_isGameInstalled)
        installerInput.gameSource = g_gameSourcePath;

    for (size_t i = 0; i < g_dlcSourcePaths.size(); i++)
    {
        if (!g_dlcSourcePaths[i].empty() && !g_dlcInstalled[i])
            installerInput.dlcSources.push_back(g_dlcSourcePaths[i]);
    }

    g_installerJournal = {};
    g_installerSources = {};

    // Only the game code has to be made again.
    if (installerInput.gameSource.empty() && installerInput.dlcSources.empty())
        return true;

    auto sourcesParsed = Installer::parseSources(installerInput, g_installerJournal, g_installerSources);

    errorMessage = g_installerJournal.lastErrorMessage;

    return sourcesParsed;
}

static void CheckCancelAction()
{
    if (!g_currentCursorBack)
        return;
    
    g_currentCursorBack = false;

    if (g_currentPage == WizardPage::InstallSucceeded)
    {
        LeaveInstallerWizard();
        return;
    }

    if (g_currentPage == WizardPage::Installing && g_installerCancelled)
    {
        // Installer's already been cancelled,
        // no need for more confirmations.
        return;
    }

    Game_PlaySound("window_close");

    if (g_currentPage == g_firstPage || g_currentPage == WizardPage::InstallFailed)
    {
        // Ask for confirmation if user wants to quit the installer.
        g_currentMessagePrompt = Localise("Installer_Message_Quit");
        g_currentMessagePromptSource = MessagePromptSource::Back;
        g_currentMessagePromptConfirmation = true;
    }
    else if (g_currentPage == WizardPage::Installing)
    {
        // Ask for confirmation if the user wants to cancel the installation.
        g_currentMessagePrompt = Localise("Installer_Message_Cancel");
        g_currentMessagePromptSource = MessagePromptSource::Back;
        g_currentMessagePromptConfirmation = true;

        // Indicate to the installer that all progress should
        // stop until the user confirms if they wish to cancel.
        g_installerHalted = true;
    }
    else if (g_currentPage == WizardPage::CheckSpace)
    {
        SetCurrentPage(WizardPage::SelectGame);
    }
    else if (int(g_currentPage) > 0)
    {
        // Just go back to the previous page.
        SetCurrentPage(WizardPage(int(g_currentPage) - 1));
    }
}

static void DrawMessagePrompt()
{
    static auto s_messageWindowOpened = false;

    if (g_currentMessagePrompt.empty())
        return;

    auto messageWindowReturned = false;

    if (!s_messageWindowOpened)
    {
        // Update alpha time to fade out.
        g_alphaTime = ImGui::GetTime();
        s_messageWindowOpened = true;
    }

    if (g_currentMessagePromptConfirmation)
    {
        std::array<std::string, 2> buttons = { Localise("Common_Yes"), Localise("Common_No") };

        messageWindowReturned = MessageWindow::Open(g_currentMessagePrompt, &g_currentMessageResult, buttons, 1);
    }
    else
    {
        messageWindowReturned = MessageWindow::Open(g_currentMessagePrompt, &g_currentMessageResult);
    }

    if (messageWindowReturned)
    {
        if (g_currentMessagePromptConfirmation && !g_currentMessageResult)
        {
            if (g_currentMessagePromptSource == MessagePromptSource::Back)
            {
                if (g_currentPage == WizardPage::Installing)
                {
                    // If user confirms they wish to cancel the
                    // installation, notify the installer thread
                    // it must finish as soon as possible.
                    g_installerCancelled = true;
                }
                else
                {
                    // In all cases, proceed to just quit the application.
                    LeaveInstallerWizard(true);
                }
            }
        }

        if (g_currentMessagePromptSource == MessagePromptSource::Back)
        {
            // Regardless of the confirmation, the
            // installation thread must be resumed.
            g_installerHalted = false;
            g_installerHalted.notify_all();
        }

        g_currentMessagePrompt.clear();
        g_currentMessagePromptSource = MessagePromptSource::Unknown;
        g_currentMessageResult = -1;

        // Update alpha time to fade in.
        g_alphaTime = ImGui::GetTime();

        s_messageWindowOpened = false;
    }
}

static void PickerDrawForeground()
{
    if (!g_currentPickerVisible)
        return;

    auto drawList = ImGui::GetBackgroundDrawList();

    drawList->AddRectFilled({ 0.0f, 0.0f }, ImGui::GetIO().DisplaySize, IM_COL32(0, 0, 0, 190));
}

static void PickerCheckResults()
{
    if (!g_currentPickerResultsReady)
        return;

    if (!g_currentPickerErrorMessage.empty())
    {
        g_currentMessagePrompt = g_currentPickerErrorMessage;
        g_currentMessagePromptConfirmation = false;
        g_currentPickerErrorMessage.clear();
    }

    ScanStart(g_currentPickerResults);

    g_currentPickerResultsReady = false;
    g_currentPickerVisible = false;
}

static void DrawLeftImage()
{
    // Don't display character renders at the file
    // select pages, as we draw the sources on the left side.
    if (g_currentPage == WizardPage::SelectGame || g_currentPage == WizardPage::GetMods)
        return;

    constexpr float imageSize = 1000.0f;
    constexpr auto showTime = 7.0;
    constexpr auto changeTime = 0.6;

    auto drawList = ImGui::GetBackgroundDrawList();

    const auto draw = [&](size_t index, float offset, double alpha)
    {
        const auto& [texture, pos] = g_installPictures[index];
        const auto min = ImVec2(g_aspectRatioOffsetX + Scale(pos.x + offset, true), g_aspectRatioOffsetY + Scale(pos.y, true));
        const auto max = ImVec2(min.x + Scale(imageSize, true), min.y + Scale(imageSize, true));

        drawList->AddImage(g_installTextures[texture].get(), min, max, { 0, 0 }, { 1, 1 }, IM_COL32(255, 255, 255, std::lround(235.0 * g_alphaMotion * alpha)));
    };

    const auto count = g_installPictures.size();

    // The characters take turns, and the next one pushes the last one out.
    const auto time = std::max(ImGui::GetTime() - g_appearTime, 0.0);
    const auto turn = size_t(time / showTime);
    const auto motion = std::min((time - turn * showTime) / changeTime, 1.0);
    const auto smooth = motion * motion * (3.0 - 2.0 * motion);

    if (turn > 0 && motion < 1.0)
        draw((turn - 1) % count, float(-160.0 * smooth), 1.0 - smooth);

    draw(turn % count, turn > 0 ? float(160.0 * (1.0 - smooth)) : 0.0f, turn > 0 ? smooth : 1.0);
}

static std::string& GetWizardText(WizardPage page)
{
    switch (page)
    {
        case WizardPage::SelectLanguage:   return Localise("Installer_Page_SelectLanguage");
        case WizardPage::Introduction:     return Localise("Installer_Page_Introduction");
        case WizardPage::SelectGame:       return Localise(g_scanThread ? "Installer_Page_Scanning" : (g_isGameInstalled || !g_gameSourcePath.empty()) && HasAllMods() ? "Installer_Page_AllFound" : "Installer_Page_SelectGame");
        case WizardPage::GetMods:          return Localise("Installer_Page_GetMods");
        case WizardPage::CheckSpace:       return Localise("Installer_Page_CheckSpace");
        case WizardPage::Installing:       return Localise("Installer_Page_Installing");
        case WizardPage::InstallSucceeded: return Localise("Installer_Page_InstallSucceeded");
        case WizardPage::InstallFailed:    return Localise("Installer_Page_InstallFailed");
    }

    return g_localeMissing;
}

static constexpr float ROW_HEIGHT = 45.0f;

// The same box for the buttons and for everything that is needed, with the text in its middle.
static void DrawRow(ImVec2 min, ImVec2 max, const char* text, ImU32 colour, ImU32 textColour)
{
    auto drawList = ImGui::GetBackgroundDrawList();

    auto edgeUVs = PIXELS_TO_UV_COORDS(256, 256, 1, 0, 51, 45);
    auto stretchUVs = PIXELS_TO_UV_COORDS(256, 256, 51, 0, 51, 45);
    auto edgeWidth = Scale(50, true);

    drawList->AddImage(g_upTexMainMenu8.get(), min, { min.x + edgeWidth, max.y }, GET_UV_COORDS(edgeUVs), colour);
    drawList->AddImage(g_upTexMainMenu8.get(), { min.x + edgeWidth, min.y }, { max.x - edgeWidth, max.y }, GET_UV_COORDS(stretchUVs), colour);
    AddImageFlipped(g_upTexMainMenu8.get(), { max.x - edgeWidth, min.y }, max, GET_UV_COORDS(edgeUVs), colour, true);

    const auto textSize = g_pFntRodin->CalcTextSizeA(g_fntRodinSize, FLT_MAX, 0, text);

    drawList->AddText(g_pFntRodin, g_fntRodinSize, { std::round((min.x + max.x - textSize.x) / 2), std::round((min.y + max.y - textSize.y) / 2 - Scale(1, true)) }, textColour, text);
}

static bool DrawButton(ImVec2 min, const char* text, bool& isHovered, bool isEnabled, bool isDefault = false)
{
    const auto max = ImVec2(ImGui::GetIO().DisplaySize.x - g_horzCentre - g_aspectRatioNarrowMargin - Scale(38, true), min.y + Scale(ROW_HEIGHT, true));
    const auto isLit = isHovered && isEnabled;
    const auto colour = isLit ? IM_COL32(255, 255, 255, 245 * g_alphaMotion) : IM_COL32(0, 0, 0, 200 * g_alphaMotion);

    DrawRow(min, max, text, colour, isEnabled ? IM_COL32(255, 255, 255, 255 * g_alphaMotion) : IM_COL32(137, 137, 137, 255 * g_alphaMotion));

    if (isHovered && g_alphaMotion >= 1.0f)
        DrawArrowCursor({ min.x + Scale(14, true), min.y + Scale(9, true) }, g_cursorArrowsTime, false, true);

    auto isPressed = false;

    isHovered = PushCursorRect(min, max, isPressed, isDefault);

    if (isPressed)
        Game_PlaySound(isEnabled ? "main_deside" : "cannot_deside");

    return isEnabled && isPressed;
}

// A dim pill, which becomes solid and gets a check mark when its files are there.
static void DrawSource(ImVec2 min, const char* text, bool isFound, double& foundTime)
{
    auto drawList = ImGui::GetBackgroundDrawList();

    if (!isFound)
        foundTime = 0;
    else if (foundTime == 0)
        foundTime = ImGui::GetTime();

    const auto alpha = float(g_alphaMotion);
    const auto light = isFound ? float(std::clamp((ImGui::GetTime() - foundTime) / 0.35, 0.0, 1.0)) : 0.0f;
    const auto max = ImVec2(min.x + Scale(564, true), min.y + Scale(ROW_HEIGHT, true));
    const auto round = (max.y - min.y) / 2;
    const auto centreY = (min.y + max.y) / 2;

    drawList->AddRectFilled(min, max, IM_COL32(0, 14, 44, 150 * alpha), round);

    if (light > 0.0f)
    {
        SetHorizontalGradient(min, max, IM_COL32(0, 92, 255, 255 * alpha * light), IM_COL32(40, 190, 255, 255 * alpha * light));
        drawList->AddRectFilled(min, max, IM_COL32_WHITE, round);
        ResetGradient();
    }

    drawList->AddRect(min, max, IM_COL32(110, 200, 255, (70 + 185 * light) * alpha), round, 0, Scale(1.5f, true));

    // The place for the check mark.
    const auto centre = ImVec2(min.x + Scale(30, true), centreY);
    const auto radius = Scale(11, true);

    drawList->AddCircleFilled(centre, radius, IM_COL32(255, 255, 255, 255 * alpha * light), 32);
    drawList->AddCircle(centre, radius, IM_COL32(255, 255, 255, (90 + 165 * light) * alpha), 32, Scale(1.5f, true));

    if (light > 0.0f)
    {
        const std::array<ImVec2, 3> points = {{ { centre.x - radius * 0.5f, centre.y }, { centre.x - radius * 0.12f, centre.y + radius * 0.4f }, { centre.x + radius * 0.52f, centre.y - radius * 0.4f } }};

        drawList->AddPolyline(points.data(), int(points.size()), IM_COL32(0, 92, 255, 255 * alpha * light), 0, Scale(3, true));
    }

    const auto textSize = g_pFntRodin->CalcTextSizeA(g_fntRodinSize, FLT_MAX, 0, text);

    drawList->AddText(g_pFntRodin, g_fntRodinSize, { min.x + Scale(58, true), std::round(centreY - textSize.y / 2 - Scale(1, true)) }, IM_COL32(255, 255, 255, (120 + 135 * light) * alpha), text);
}

static ImVec2 GetNavButtonPosition(ImVec2 originMin, ImVec2 originMax, int index)
{
    return { originMin.x, originMax.y - Scale(NAV_BUTTON_OFFSET_Y + (NAV_BUTTON_MARGIN * index), true) };
}

static void DrawSelectLanguagePage(ImVec2 originMin, ImVec2 originMax)
{
    static std::array<bool, std::size(g_languageEnum)> s_isHovered{};

    for (size_t i = 0; i < std::size(g_languageEnum); i++)
    {
        const auto language = g_languageEnum[i];
        const auto pos = GetNavButtonPosition(originMin, originMax, int(std::size(g_languageEnum) - 1 - i));

        // Nothing changes until a language is chosen.
        if (DrawButton(pos, g_languageText[int(language) - 1], s_isHovered[i], true, Config::Language == language))
        {
            Config::Language = language;
            g_commonMenu.SetTitle(Localise("Installer_Header_Installer"), false);
            SetCurrentPage(WizardPage::Introduction);
        }
    }
}

// Everything that is needed, and what has been found already.
static void DrawSources(ImVec2 min)
{
    const auto hasGame = g_isGameInstalled || !g_gameSourcePath.empty();
    const auto step = Scale(NAV_BUTTON_MARGIN, true);

    // In the middle of the left half, next to the box on the right.
    min.x += Scale(38, true);
    min.y += Scale(135 + (405 - NAV_BUTTON_MARGIN * (std::size(GameBuilder::Mods) + 1) - ROW_HEIGHT) / 2, true);

    static std::array<double, std::size(GameBuilder::Mods) + 2> s_foundTimes{};
    size_t row{};

    DrawSource(min, Localise("Installer_Step_Game").c_str(), hasGame, s_foundTimes[row++]);

    for (const auto& mod : GameBuilder::Mods)
    {
        min.y += step;
        DrawSource(min, mod.Name, g_modSources.contains(mod.Key), s_foundTimes[row++]);
    }

    int episodeCount{};

    for (size_t i = 0; i < g_dlcSourcePaths.size(); i++)
        episodeCount += !g_dlcSourcePaths[i].empty() || g_dlcInstalled[i];

    min.y += step;
    DrawSource(min, fmt::format("DLC ({}/{}) - {}", episodeCount, g_dlcSourcePaths.size(), Localise("Installer_Optional")).c_str(), episodeCount > 0, s_foundTimes[row++]);
}

// Between the box and the buttons at the bottom, so that nothing is covered.
static void DrawBanner()
{
    if (g_banner.empty())
        return;

    auto drawList = ImGui::GetBackgroundDrawList();

    const auto motion = float(std::clamp((ImGui::GetTime() - g_bannerTime) / 0.2, 0.0, 1.0));
    const auto& button = Localise("Common_OK");
    const auto buttonSize = g_pFntRodin->CalcTextSizeA(g_fntRodinSize, FLT_MAX, 0, button.c_str());
    const auto textSize = g_pFntRodin->CalcTextSizeA(g_fntRodinSize, FLT_MAX, 0, g_banner.c_str());
    const auto height = Scale(46, true);
    const auto buttonWidth = buttonSize.x + Scale(56, true);
    const auto width = textSize.x + Scale(56, true) + buttonWidth;
    const auto min = ImVec2((ImGui::GetIO().DisplaySize.x - width) / 2, g_vertCentre + Scale(549 + 10 * (1.0f - motion), true));
    const auto max = ImVec2(min.x + width, min.y + height);
    const auto buttonMin = ImVec2(max.x - buttonWidth, min.y);
    const auto isHovered = ImGui::IsMouseHoveringRect(buttonMin, max, false);

    drawList->AddRectFilled(min, max, IM_COL32(0, 14, 44, 240 * motion), height / 2);
    drawList->AddRectFilled(buttonMin, max, isHovered ? IM_COL32(40, 190, 255, 255 * motion) : IM_COL32(0, 92, 255, 255 * motion), height / 2);
    drawList->AddRect(min, max, IM_COL32(110, 200, 255, 255 * motion), height / 2, 0, Scale(1.5f, true));
    drawList->AddText(g_pFntRodin, g_fntRodinSize, { min.x + Scale(28, true), std::round((min.y + max.y - textSize.y) / 2 - Scale(1, true)) }, IM_COL32(255, 255, 255, 255 * motion), g_banner.c_str());
    drawList->AddText(g_pFntRodin, g_fntRodinSize, { buttonMin.x + (buttonWidth - buttonSize.x) / 2, std::round((min.y + max.y - buttonSize.y) / 2 - Scale(1, true)) }, IM_COL32(255, 255, 255, 255 * motion), button.c_str());
}

static void DrawSourcePickerPage(ImVec2 min, ImVec2 originMin, ImVec2 originMax)
{
    DrawSources(min);

    static auto s_isAddFilesHovered = false;
    static auto s_isAddFolderHovered = false;
    static auto s_isGetModsHovered = false;

    const auto isReady = g_scanThread == nullptr;

    if (DrawButton(GetNavButtonPosition(originMin, originMax, 3), Localise("Installer_Button_AddFolder").c_str(), s_isAddFolderHovered, isReady, true))
        PickerStart(true);

    if (DrawButton(GetNavButtonPosition(originMin, originMax, 2), Localise("Installer_Button_AddFiles").c_str(), s_isAddFilesHovered, isReady))
        PickerStart(false);

    if (DrawButton(GetNavButtonPosition(originMin, originMax, 1), Localise("Installer_Button_GetMods").c_str(), s_isGetModsHovered, isReady))
        SetCurrentPage(WizardPage::GetMods);
}

static void DrawGetModsPage(ImVec2 min, ImVec2 originMin, ImVec2 originMax)
{
    DrawSources(min);

    static std::array<bool, std::size(GameBuilder::Mods)> s_isHovered{};
    auto index = 4;

    for (size_t i = 0; i < std::size(GameBuilder::Mods); i++)
    {
        // Two of them are on the same page.
        if (i > 0 && strcmp(GameBuilder::Mods[i].Link, GameBuilder::Mods[i - 1].Link) == 0)
            continue;

        const auto name = i == 0 ? std::string("Khronos + Khronos Resources") : std::string(GameBuilder::Mods[i].Name);

        if (DrawButton(GetNavButtonPosition(originMin, originMax, index--), name.c_str(), s_isHovered[i], true, i == 0))
            SDL_OpenURL(GameBuilder::Mods[i].Link);
    }
}

static void DrawMusicControl()
{
    if (!g_currentMessagePrompt.empty() || g_currentPickerVisible)
        return;

    auto drawList = ImGui::GetBackgroundDrawList();

    static auto s_isDragging = false;

    const auto isOn = EmbeddedPlayer::s_isMusicOn;
    const auto volume = EmbeddedPlayer::s_musicVolume;
    const auto fontSize = Scale(20, true);
    const auto boxMin = ImVec2(g_horzCentre + g_aspectRatioNarrowMargin + Scale(134, true), ImGui::GetIO().DisplaySize.y - g_vertCentre - Scale(104, true));
    const auto boxMax = ImVec2(boxMin.x + Scale(340, true), boxMin.y + Scale(44, true));
    const auto centreY = (boxMin.y + boxMax.y) / 2;
    const auto& label = Localise("Installer_Music");
    const auto labelSize = g_pFntRodin->CalcTextSizeA(fontSize, FLT_MAX, 0, label.c_str());
    const auto pos = ImVec2(boxMin.x + Scale(24, true), std::round(centreY - labelSize.y / 2 - Scale(1, true)));
    const auto labelMax = ImVec2(pos.x + labelSize.x, pos.y + labelSize.y);
    const auto barHeight = Scale(14, true);
    const auto barMin = ImVec2(labelMax.x + Scale(20, true), centreY - barHeight / 2);
    const auto barMax = ImVec2(boxMax.x - Scale(26, true), barMin.y + barHeight);
    const auto margin = Scale(12, true);

    const auto isLabelHovered = ImGui::IsMouseHoveringRect({ pos.x - margin, pos.y - margin * 0.5f }, labelMax, false);
    const auto isBarHovered = ImGui::IsMouseHoveringRect({ barMin.x - margin, barMin.y - margin }, { barMax.x + margin, barMax.y + margin }, false);

    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        if (isLabelHovered)
            ChangeMusic(0);

        s_isDragging = isBarHovered;
    }

    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
        s_isDragging = false;

    if (s_isDragging)
        SetMusic(true, std::round((ImGui::GetIO().MousePos.x - barMin.x - barHeight / 2) / (barMax.x - barMin.x - barHeight) * 20.0f) / 20.0f);

    const auto alpha = float(g_alphaMotion);
    const auto colour = isLabelHovered ? IM_COL32(110, 240, 255, 255 * alpha) : IM_COL32(255, 255, 255, (isOn ? 255 : 150) * alpha);
    const auto round = (boxMax.y - boxMin.y) / 2;

    drawList->AddRectFilled(boxMin, boxMax, IM_COL32(0, 14, 44, 225 * alpha), round);
    drawList->AddRect(boxMin, boxMax, IM_COL32(70, 150, 235, 200 * alpha), round, 0, Scale(1.5f, true));
    drawList->AddText(g_pFntRodin, fontSize, pos, colour, label.c_str());

    // A pill that fills up, with a knob at its end.
    const auto radius = barHeight / 2;
    const auto value = isOn ? volume : 0.0f;
    const auto knobX = std::lerp(barMin.x + radius, barMax.x - radius, value);

    drawList->AddRectFilled(barMin, barMax, IM_COL32(28, 62, 118, 255 * alpha), radius);

    if (value > 0.0f)
    {
        const auto fillMax = ImVec2(knobX + radius, barMax.y);

        SetHorizontalGradient(barMin, barMax, IM_COL32(0, 92, 255, 255 * alpha), IM_COL32(70, 235, 255, 255 * alpha));
        drawList->AddRectFilled(barMin, fillMax, IM_COL32_WHITE, radius);
        ResetGradient();
    }

    drawList->AddCircleFilled({ knobX, centreY }, radius + Scale(isBarHovered || s_isDragging ? 4 : 2.5f, true), IM_COL32(255, 255, 255, (isOn ? 255 : 150) * alpha), 32);
}

static void DrawInstallingPage(ImVec2 originMin, ImVec2 originMax)
{
    constexpr auto progressSpeed = 0.1f;
    auto ratioTarget = g_installerProgressRatioTarget.load();

    g_installerProgressRatioCurrent += std::min(ratioTarget - g_installerProgressRatioCurrent, progressSpeed * ImGui::GetIO().DeltaTime);

    DrawProgressBar(originMin, originMax, g_installerProgressRatioCurrent);

    if (g_installerFinished)
    {
        g_installerThread->Join();
        g_installerThread.reset();

        g_installerEndTime = ImGui::GetTime();

        SetCurrentPage(g_installerFailed ? WizardPage::InstallFailed : WizardPage::InstallSucceeded);

        g_commonMenu.SetTitle(Localise("Installer_Header_Installer"));
    }
}

static void DrawInstallSucceededPage(ImVec2 originMin, ImVec2 originMax, ImVec2 descriptionTextSize)
{
    auto drawList = ImGui::GetBackgroundDrawList();

    auto marqueeTextSize = g_pFntRodin->CalcTextSizeA(g_fntRodinSize, FLT_MAX, 0, g_creditsStr.c_str());
    auto marqueeTextMarginX = Scale(5, true);
    auto marqueeTextMarginY = Scale(65, true);
    auto marqueeTextPos = ImVec2(originMax.x, originMax.y - marqueeTextSize.y - marqueeTextMarginY);
    auto marqueeTextMin = ImVec2(originMin.x, marqueeTextPos.y);
    auto marqueeTextMax = ImVec2(originMax.x, originMax.y);

    const auto imageWidth = Scale(540, true);
    const auto imageHeight = imageWidth * 1800.0f / 20970.0f;
    const auto time = ImGui::GetTime() - g_installerEndTime;

    // It slides in, and a light runs over it every few seconds.
    const auto motion = float(std::clamp((time - 0.3) / 0.6, 0.0, 1.0));
    const auto smooth = motion * motion * (3.0f - 2.0f * motion);
    const auto regionTop = originMin.y + descriptionTextSize.y;
    const auto imageMin = ImVec2((originMin.x + originMax.x - imageWidth) / 2 + Scale(120, true) * (1.0f - smooth), (regionTop + marqueeTextMin.y - imageHeight) / 2);
    const auto light = float(fmod(std::max(time - 1.0, 0.0), 4.0) / 1.1) * 1.4f - 0.2f;

    constexpr int STRIPS = 96;

    for (int i = 0; i < STRIPS; i++)
    {
        const auto left = float(i) / STRIPS;
        const auto right = float(i + 1) / STRIPS;
        const auto distance = std::min(std::abs(left - light) / 0.12f, 1.0f);
        const auto shade = std::lerp(255.0f, 228.0f, distance * distance * (3.0f - 2.0f * distance));

        drawList->AddImage(g_upTexSonicNextDev.get(), { imageMin.x + imageWidth * left, imageMin.y }, { imageMin.x + imageWidth * right, imageMin.y + imageHeight }, { left, 0 }, { right, 1 }, IM_COL32(shade, shade, shade, 255 * smooth * g_alphaMotion));
    }

    SetHorizontalMarqueeFade(marqueeTextMin, marqueeTextMax, Scale(32, true));
    DrawTextWithMarquee(g_pFntRodin, g_fntRodinSize, marqueeTextPos, marqueeTextMin, marqueeTextMax, IM_COL32_WHITE, g_creditsStr.c_str(), g_installerEndTime, 0.8, Scale(250, true));
    ResetMarqueeFade();
}

static void DrawMusicCredits()
{
    auto drawList = ImGui::GetBackgroundDrawList();

    // The same size and height as the version on the other side. The spaces of this font are wide.
    const auto& text = Localise("Installer_MusicCredits");
    const auto fontSize = Scale(12, true);
    const auto space = Scale(3.5f, true);
    const auto colour = IM_COL32(0, 0, 0, 70 * g_alphaMotion);

    auto textX = Scale(8, true);
    auto textY = ImGui::GetIO().DisplaySize.y - g_pFntNewRodin->CalcTextSizeA(fontSize, FLT_MAX, 0, text.c_str()).y - Scale(5, true);

    if (g_aspectRatio < NARROW_ASPECT_RATIO)
        textY -= g_vertCentre;

    std::istringstream words(text);

    for (std::string word; words >> word;)
    {
        drawList->AddText(g_pFntNewRodin, fontSize, { textX, textY }, colour, word.c_str());
        textX += g_pFntNewRodin->CalcTextSizeA(fontSize, FLT_MAX, 0, word.c_str()).x + space;
    }
}

void InstallerWizard::Init()
{
    g_commonMenu = CommonMenu(Localise("Installer_Header_Installer"), "", true);

    g_installTextures[0] = LOAD_ZSTD_TEXTURE(g_install_001);
    g_installTextures[1] = LOAD_ZSTD_TEXTURE(g_install_002);
    g_installTextures[2] = LOAD_ZSTD_TEXTURE(g_install_003);
    g_installTextures[3] = LOAD_ZSTD_TEXTURE(g_install_004);
    g_installTextures[4] = LOAD_ZSTD_TEXTURE(g_install_005);
    g_installTextures[5] = LOAD_ZSTD_TEXTURE(g_install_006);
    g_installTextures[6] = LOAD_ZSTD_TEXTURE(g_install_007);
    g_installTextures[7] = LOAD_ZSTD_TEXTURE(g_install_008);
    g_installTextures[8] = LOAD_ZSTD_TEXTURE(g_install_009);
    g_upTexSonicNextDev  = LOAD_ZSTD_TEXTURE(g_sonicnextdev);

    // Add whitespace between credits for marquee.


    g_creditsStr.clear();

    for (const auto pName : g_credits)
    {
        g_creditsStr += pName;
        g_creditsStr += "   ";
    }

    g_creditsStr += "JotaroPowered   Lost Legacy Team   GordinRamsay   SlickTVO";
}

void InstallerWizard::Draw()
{
    if (!s_isVisible)
        return;

    g_alphaMotion = ComputeLinearMotion(g_alphaTime, g_isIntroAnim ? COMMON_MENU_INTRO_TIME : 0, COMMON_MENU_INTRO_TIME, !g_currentMessagePrompt.empty());

    // Only offset fade motion for common menu intro.
    if (g_alphaMotion >= 1.0)
        g_isIntroAnim = false;

    auto& res = ImGui::GetIO().DisplaySize;
    auto  drawList = ImGui::GetBackgroundDrawList();

    auto min = ImVec2(g_horzCentre + g_aspectRatioNarrowMargin, g_vertCentre);
    auto max = ImVec2(res.x - min.x, res.y - min.y);
    auto isMessageWindowOpen = !g_currentMessagePrompt.empty();

    const auto bgGradientTop = IM_COL32(0, 103, 255, 255);
    const auto bgGradientBottom = IM_COL32(0, 40, 100, 255);

    drawList->AddRectFilledMultiColor({ 0.0, 0.0 }, res, bgGradientTop, bgGradientTop, bgGradientBottom, bgGradientBottom);

    // Reset cursor rects.
    g_currentCursorDefault = 0;
    g_currentCursorRects.clear();

    DrawArrows({ 0, 0 }, res, g_chevronTime);
    DrawLeftImage();

    g_commonMenu.Draw();

    DrawMusicCredits();
    DrawMusicControl();

    auto containerWidth = Scale(640, true);
    auto containerHeight = Scale(405, true);
    auto containerOffsetY = Scale(135, true);
    auto containerMin = ImVec2(max.x - containerWidth, min.y + containerOffsetY);
    auto containerMax = ImVec2(res.x, containerMin.y + containerHeight);
    auto containerCentre = (containerMin.x + max.x) / 2;

    DrawContainerBox(containerMin, containerMax, g_alphaMotion);

    auto originMargin = Scale(38, true);
    auto originMin = ImVec2(containerMin.x + originMargin, containerMin.y + originMargin);
    auto originMax = ImVec2(max.x - originMargin, containerMax.y - originMargin);

    auto text = GetWizardText(g_currentPage);
    auto textMaxWidth = originMax.x - originMin.x;
    auto textMargin = 5.0f;
    auto textSize = MeasureCentredParagraph(g_pFntRodin, g_fntRodinSize, textMaxWidth, textMargin, text.c_str());

    if (g_currentPage == WizardPage::Installing)
    {
        DrawInstallingPage(originMin, originMax);
    }
    else
    {
        auto isNavButtonEnabled = true;
        std::function<void()> navButtonFunction = []() { SetCurrentPage(WizardPage(int(g_currentPage) + 1)); };

        switch (g_currentPage)
        {
            case WizardPage::SelectLanguage:
                DrawSelectLanguagePage(originMin, originMax);
                break;

            case WizardPage::SelectGame:
            {
                DrawSourcePickerPage(min, originMin, originMax);
                isNavButtonEnabled = !g_scanThread && (g_isGameInstalled || !g_gameSourcePath.empty()) && HasAllMods();

                navButtonFunction = []()
                {
                    std::string errorMessage{};

                    if (InstallerParseSources(errorMessage))
                    {
                        SetCurrentPage(WizardPage::CheckSpace);
                        return;
                    }

                    // Some of the files can't be used. Choose them again.
                    g_currentMessagePrompt = Localise("Installer_Message_InvalidFiles");
                    g_currentMessagePromptConfirmation = false;

                    if (!errorMessage.empty())
                        g_currentMessagePrompt += "\n\n" + errorMessage;
                };

                break;
            }

            case WizardPage::GetMods:
                DrawGetModsPage(min, originMin, originMax);
                navButtonFunction = []() { SetCurrentPage(WizardPage::SelectGame); };
                break;

            case WizardPage::CheckSpace:
            {
                const auto getSizeLocale = [](const uint64_t in_size)
                {
                    char result[64]{};

                    const char* localeKey{};
                    double readable{};

                    if (in_size >= 0x40000000)
                    {
                        localeKey = "Common_Gibibyte";
                        readable = in_size >> 20;
                    }
                    else if (in_size >= 0x100000)
                    {
                        localeKey = "Common_Mebibyte";
                        readable = in_size >> 10;
                    }
                    else if (in_size >= 0x400)
                    {
                        localeKey = "Common_Kibibyte";
                        readable = in_size;
                    }

                    readable /= 1024.0;

                    snprintf(result, sizeof(result), Localise(localeKey).c_str(), readable);

                    return std::string(result);
                };

                char descriptionText[512]{};
                char requiredSpaceText[128]{};
                char availableSpaceText[128]{};

                const auto required = getSizeLocale(g_installerSources.totalSize + (IsBuildNeeded() ? 8ull << 30 : 0));
                const auto available = getSizeLocale(g_installerAvailableSize);

                snprintf(requiredSpaceText, sizeof(requiredSpaceText), Localise("Installer_Step_RequiredSpace").c_str(), required.c_str());
                snprintf(availableSpaceText, sizeof(availableSpaceText), g_installerAvailableSize > 0 ? Localise("Installer_Step_AvailableSpace").c_str() : "", available.c_str());
                snprintf(descriptionText, sizeof(descriptionText), "%s%s\n%s", text.c_str(), requiredSpaceText, availableSpaceText);

                text = descriptionText;
                navButtonFunction = []() { InstallerStart(); };

                break;
            }

            case WizardPage::InstallSucceeded:
                DrawInstallSucceededPage(originMin, originMax, textSize);
                navButtonFunction = []() { LeaveInstallerWizard(); };
                break;

            case WizardPage::InstallFailed:
                text += g_installerErrorMessage.c_str();
                navButtonFunction = []() { SetCurrentPage(g_firstPage); };
                break;
        }

        if (g_currentPage != WizardPage::SelectLanguage)
        {
            std::string navButtonText{};

            if (g_currentPage == WizardPage::InstallSucceeded)
                navButtonText = Localise("Installer_Button_Close");
            else if (g_currentPage == WizardPage::GetMods)
                navButtonText = Localise("Installer_Button_Back");
            else
                navButtonText = Localise("Installer_Button_Next");

            static auto s_isNavButtonHovered = false;

            if (DrawButton({ originMin.x, originMax.y - Scale(NAV_BUTTON_OFFSET_Y, true) }, navButtonText.c_str(), s_isNavButtonHovered, isNavButtonEnabled, g_currentPage != WizardPage::SelectGame && g_currentPage != WizardPage::GetMods) && navButtonFunction)
                navButtonFunction();
        }
    }

    // The text is in the middle of the space above the buttons.
    textSize = MeasureCentredParagraph(g_pFntRodin, g_fntRodinSize, textMaxWidth, textMargin, text.c_str());

    auto textBottom = originMax.y - Scale(NAV_BUTTON_OFFSET_Y, true);

    for (const auto& rect : g_currentCursorRects)
        textBottom = std::min(textBottom, rect.first.y);

    auto textY = g_currentPage == WizardPage::InstallSucceeded
        ? originMin.y + textSize.y / 2
        : (containerMin.y + textBottom + Scale(textMargin)) / 2;

    DrawTextParagraph(g_pFntRodin, g_fntRodinSize, textMaxWidth, { containerCentre, textY }, textMargin, text.c_str(),
        [&](const char* str, ImVec2 pos) { DrawTextBasic(g_pFntRodin, g_fntRodinSize, pos, IM_COL32(255, 255, 255, 255 * g_alphaMotion), str); }, true);

    CheckCancelAction();
    DrawBanner();
    DrawMessagePrompt();
    PickerDrawForeground();
    PickerCheckResults();
    ScanCheckResults();
}

void InstallerWizard::Shutdown()
{
    // Wait for and reset the threads.
    if (g_installerThread != nullptr)
    {
        g_installerThread->Join();
        g_installerThread.reset();
    }

    if (g_currentPickerThread != nullptr)
    {
        g_currentPickerThread->Join();
        g_currentPickerThread.reset();
    }

    if (g_scanThread != nullptr)
    {
        g_scanThread->Join();
        g_scanThread.reset();
    }

    // Free the sources.
    g_installerSources.game.reset();
    g_installerSources.dlc.clear();
    
    // Make sure the GPU is not currently active before deleting textures.
    Video::WaitForGPU();

    // Free the textures.
    for (auto &texture : g_installTextures)
        texture.reset();

    g_upTexSonicNextDev.reset();
}

// Automated tests: SOLEANNA_TEST_KEYS="seconds key|seconds key" presses keys, and SOLEANNA_TEST_FOLDER takes the place of the window for choosing a folder.
static void UpdateTest()
{
    static const char* s_pKeys = std::getenv("SOLEANNA_TEST_KEYS");

    if (!s_pKeys || !*s_pKeys)
        return;

    static const auto s_start = std::chrono::steady_clock::now();
    const auto time = std::chrono::duration<double>(std::chrono::steady_clock::now() - s_start).count();

    double seconds{};
    char key[32]{};

    if (sscanf(s_pKeys, "%lf %31[^|]", &seconds, key) != 2 || time < seconds)
        return;

    // Shows the last page without an installation.
    if (strcmp(key, "Finish") == 0)
    {
        g_installerEndTime = ImGui::GetTime();
        SetCurrentPage(WizardPage::InstallSucceeded);
    }
    else
    {
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.scancode = SDL_GetScancodeFromName(key);
        SDL_PushEvent(&event);
    }

    s_pKeys = strchr(s_pKeys, '|');

    if (s_pKeys)
        s_pKeys++;
}

bool InstallerWizard::Run(std::filesystem::path installPath)
{
    g_installPath = installPath;

    EmbeddedPlayer::Init();
    NFD_Init();

    std::filesystem::path modulePath{};
    g_isGameInstalled = Installer::checkGameInstall(g_installPath, modulePath);

    for (int i = 0; i < int(DLC::Count); i++)
        g_dlcInstalled[i] = Installer::checkDLCInstall(g_installPath, DLC(i + 1));

    // The mods of an earlier installation are still there. Then nobody has to look for them again for an update.
    std::error_code ec;

    if (const auto mods = g_installPath / "data" / "mods"; std::filesystem::exists(mods, ec))
        GameBuilder::FindMods({ mods }, g_modSources);

    SetCurrentPage(g_firstPage);

    s_isVisible = true;

    while (s_isVisible)
    {
        Video::WaitOnSwapChain();
        EmbeddedPlayer::PlayMusic();

        // Guarantee that one controller is initialised.
        // We'll rely on SDL's event loop to get the controller events.
        XAMINPUT_STATE inputState{};
        HID::GetState(0, &inputState);

        SDL_PumpEvents();
        SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
        UpdateTest();
        GameWindow::Update();
        Video::Present();
    }

    Fader::FadeIn(0);
    ButtonWindow::Close();
    NFD_Quit();
    EmbeddedPlayer::Shutdown();
    InstallerWizard::Shutdown();

    return !g_isQuitting;
}
