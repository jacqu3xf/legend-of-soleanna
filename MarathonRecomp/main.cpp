#include <kernel/io/file_system.h>
#include <stdafx.h>
#ifdef __x86_64__
#include <cpuid.h>
#endif
#include <cpu/guest_thread.h>
#include <gpu/imgui/imgui_snapshot.h>
#include <gpu/video.h>
#include <kernel/function.h>
#include <kernel/memory.h>
#include <kernel/xam.h>
#include <file.h>
#include <vector>
#include <image.h>
#include <apu/audio.h>
#include <hid/hid.h>
#include <user/config.h>
#ifdef SOLEANNA_CORE
#include "../SoleannaLib/core/crash_report.h"
#endif
#include <user/paths.h>
#include <kernel/xdbf.h>
#include <install/game_builder.h>
#include <install/installer.h>
#include <install/update_checker.h>
#include <os/logger.h>
#include <os/process.h>
#include <os/registry.h>
#include <ui/game_window.h>
#include <ui/installer_wizard.h>
#include <preload_executable.h>
#include <app.h>

#ifdef _WIN32
#include <timeapi.h>
#endif

#if defined(_WIN32) && defined(MARATHON_RECOMP_D3D12)
static std::array<std::string_view, 3> g_D3D12RequiredModules =
{
    "D3D12/D3D12Core.dll",
    "dxcompiler.dll",
    "dxil.dll"
};
#endif

const size_t XMAIOBegin = 0x7FEA0000;
const size_t XMAIOEnd = XMAIOBegin + 0x0000FFFF;

Memory g_memory;
XDBFWrapper g_xdbfWrapper;
std::unordered_map<uint16_t, GuestTexture*> g_xdbfTextureCache;

void HostStartup()
{
#ifdef _WIN32
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
#endif

    HID::GetManager()->Init();
}

// Name inspired from nt's entry point
// Everything that stages need in the middle of playing is in these files. On a hard drive the game would stop for
// a moment whenever it wants one of them for the first time, so Windows gets them into memory before that.
void ReadAhead()
{
#ifdef _WIN32
    std::thread([]()
    {
        static constexpr const char* FILES[] =
        {
            "xenon\\archives\\shader.arc", "win32\\archives\\sprite.arc", "win32\\archives\\particle_data.arc", "win32\\archives\\player_sonic.arc",
            "win32\\archives\\player_shadow.arc", "win32\\archives\\player_silver.arc", "win32\\archives\\player_tails.arc", "win32\\archives\\player_knuckles.arc",
            "win32\\archives\\player_amy.arc", "win32\\archives\\player_rouge.arc", "win32\\archives\\player_omega.arc", "win32\\archives\\player_blaze.arc",
            "xenon\\archives\\enemy.arc", "win32\\archives\\enemy_data.arc", "xenon\\archives\\object.arc", "xenon\\archives\\sound.arc", "xenon\\archives\\human.arc"
        };

        // Windows lets everything else go first.
        SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_BEGIN);

        std::vector<char> buffer(1024 * 1024);
        const auto start = std::chrono::steady_clock::now();
        uint64_t total{};

        for (const auto pFile : FILES)
        {
            MEMORYSTATUSEX memory{ .dwLength = sizeof(memory) };

            // Not when the memory is needed for something else.
            if (!GlobalMemoryStatusEx(&memory) || memory.ullAvailPhys < 3ull * 1024 * 1024 * 1024)
                break;

            std::ifstream file(FileSystem::ResolvePath(std::string("game:\\") + pFile, true), std::ios::binary);

            while (file.read(buffer.data(), buffer.size()) || file.gcount())
                total += file.gcount();
        }

        LOGFN("[Files] {} MB read ahead in {:.1f} s", total / 1000000, std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count());
    }).detach();
#endif
}

void KiSystemStartup()
{
    if (g_memory.base == nullptr)
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, GameWindow::GetTitle(), Localise("System_MemoryAllocationFailed").c_str(), GameWindow::s_pWindow);
        std::_Exit(1);
    }

    const auto gameContent = XamMakeContent(XCONTENTTYPE_RESERVED, "Game");
    const std::string gamePath = (const char*)(GetGamePath() / "game").u8string().c_str();

    BuildPathCache(gamePath);

    XamRegisterContent(gameContent, gamePath);

    const auto saveFilePath = GetSaveFilePath(true);
    bool saveFileExists = std::filesystem::exists(saveFilePath);

    if (!saveFileExists)
    {
        // Copy base save data to modded save as fallback.
        std::error_code ec;
        std::filesystem::create_directories(saveFilePath.parent_path(), ec);

        if (!ec)
        {
            std::filesystem::copy_file(GetSaveFilePath(false), saveFilePath, ec);
            saveFileExists = !ec;
        }
    }

    if (saveFileExists)
    {
        std::u8string savePathU8 = saveFilePath.parent_path().u8string();
        XamRegisterContent(XamMakeContent(XCONTENTTYPE_SAVEDATA, "SonicNextSaveData.bin"), (const char*)(savePathU8.c_str()));
    }

    // Mount game
    XamContentCreateEx(0, "game", &gameContent, OPEN_EXISTING, nullptr, nullptr, 0, 0, nullptr);

    // OS mounts game data to D:
    XamContentCreateEx(0, "D", &gameContent, OPEN_EXISTING, nullptr, nullptr, 0, 0, nullptr);

    std::error_code ec;
    for (auto& file : std::filesystem::directory_iterator(GetGamePath() / "dlc", ec))
    {
        if (file.is_directory())
        {
            // Only include directories with valid DLC content, otherwise the game will try to load it and error.
            const auto arcFile = file.path() / "download.arc";
            if (std::filesystem::exists(arcFile))
            {
                std::u8string fileNameU8 = file.path().filename().u8string();
                std::u8string filePathU8 = file.path().u8string();
                XamRegisterContent(XamMakeContent(XCONTENTTYPE_DLC, (const char*)(fileNameU8.c_str())), (const char*)(filePathU8.c_str()));
            }
        }
    }

    XAudioInitializeSystem();
}

uint32_t LdrLoadModule(const std::filesystem::path &path)
{
    const auto loadResult = LoadFile(path);
    if (loadResult.empty())
    {
        assert("Failed to load module" && false);
        return 0;
    }

    DecryptedExecutableHeader header{};
    memcpy(&header, loadResult.data(), std::min(sizeof(header), loadResult.size()));
    if (header.magic == DECRYPTED_EXECUTABLE_MAGIC) {
        LOG_UTILITY("Loading pre-decrypted executable");
        memcpy(g_memory.Translate(header.base), loadResult.data() + sizeof(DecryptedExecutableHeader),
               loadResult.size() - sizeof(DecryptedExecutableHeader));
        g_xdbfWrapper = XDBFWrapper(static_cast<uint8_t*>(g_memory.Translate(header.resource_offset)), header.resource_size);

        return header.entry_point;
    } else {
        LOG_UTILITY("Loading XEX executable");
        const auto image = Image::ParseImage(loadResult.data(), loadResult.size());

        memcpy(g_memory.Translate(image.base), image.data.get(), image.size);
        g_xdbfWrapper = XDBFWrapper(static_cast<uint8_t*>(g_memory.Translate(image.resource_offset)), image.resource_size);

        return image.entry_point;
    }
}

#ifdef __x86_64__
__attribute__((constructor(101), target("no-avx,no-avx2"), noinline))
void init()
{
    uint32_t eax, ebx, ecx, edx;

    // Execute CPUID for processor info and feature bits.
    __get_cpuid(1, &eax, &ebx, &ecx, &edx);

    // Check for AVX support.
    if ((ecx & (1 << 28)) == 0)
    {
        printf("[*] CPU does not support the AVX instruction set.\n");

#ifdef _WIN32
        MessageBoxA(nullptr, "Your CPU does not meet the minimum system requirements.", "Legend of Soleanna Recompiled", MB_ICONERROR);
#endif

        std::_Exit(1);
    }
}
#endif

int main(int argc, char *argv[])
{
#ifdef _WIN32
    timeBeginPeriod(1);
#endif

    os::process::CheckConsole();

#ifdef SOLEANNA_CORE
    OpenLogFile();
    InstallCrashReport();
#endif

    if (!os::registry::Init())
        LOGN_WARNING("OS does not support registry.");

    os::logger::Init();

    PreloadContext preloadContext;
    preloadContext.PreloadExecutable();

    bool forceInstaller = false;
    bool forceDLCInstaller = false;
    bool useDefaultWorkingDirectory = false;
    bool forceInstallationCheck = false;
    bool graphicsApiRetry = false;
    const char *sdlVideoDriver = nullptr;

    for (uint32_t i = 1; i < argc; i++)
    {
        forceInstaller = forceInstaller || (strcmp(argv[i], "--install") == 0);
        forceDLCInstaller = forceDLCInstaller || (strcmp(argv[i], "--install-dlc") == 0);
        useDefaultWorkingDirectory = useDefaultWorkingDirectory || (strcmp(argv[i], "--use-cwd") == 0);
        forceInstallationCheck = forceInstallationCheck || (strcmp(argv[i], "--install-check") == 0);
        graphicsApiRetry = graphicsApiRetry || (strcmp(argv[i], "--graphics-api-retry") == 0);
        AppMarathonRecomp::ms_BootDirectlyToTitle = AppMarathonRecomp::ms_BootDirectlyToTitle || (strcmp(argv[i], "--skip-logos") == 0);

        if (strcmp(argv[i], "--sdl-video-driver") == 0)
        {
            if ((i + 1) < argc)
                sdlVideoDriver = argv[++i];
            else
                LOGN_WARNING("No argument was specified for --sdl-video-driver. Option will be ignored.");
        }
    }

    if (!useDefaultWorkingDirectory)
    {
        // Set the current working directory to the executable's path.
        std::error_code ec;
        std::filesystem::current_path(os::process::GetExecutablePath().parent_path(), ec);
    }

    Config::Load();

    // TODO: Remove this when FPS change is supported.
    Config::FPS = 60;

    if (forceInstallationCheck)
    {
        // Create the console to show progress to the user, otherwise it will seem as if the game didn't boot at all.
        os::process::ShowConsole();
        AppMarathonRecomp::CheckIntegrity(IntegrityCheckType::UserRequest);
    }

#if defined(_WIN32) && defined(MARATHON_RECOMP_D3D12)
    for (auto& dll : g_D3D12RequiredModules)
    {
        if (!std::filesystem::exists(g_executableRoot / dll))
        {
            char text[512];
            snprintf(text, sizeof(text), Localise("System_Win32_MissingDLLs").c_str(), dll.data());
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, GameWindow::GetTitle(), text, GameWindow::s_pWindow);
            std::_Exit(1);
        }
    }
#endif

    // Check the time since the last time an update was checked. Store the new time if the difference is more than six hours.
    constexpr double TimeBetweenUpdateChecksInSeconds = 6 * 60 * 60;
    time_t timeNow = std::time(nullptr);
    double timeDifferenceSeconds = difftime(timeNow, Config::LastChecked);
    if (timeDifferenceSeconds > TimeBetweenUpdateChecksInSeconds)
    {
        UpdateChecker::initialize();
        UpdateChecker::start();
        Config::LastChecked = timeNow;
        Config::Save();
    }

    if (Config::ShowConsole)
        os::process::ShowConsole();
    LOGN_WARNING("Host Startup");
    HostStartup();

    std::filesystem::path modulePath;
    bool isGameInstalled = Installer::checkGameInstall(GetGamePath(), modulePath);

    // Builds with mod patches must load the matching patched executable, because
    // the patches also change data that isn't part of the recompiled code.
    const auto patchedModulePath = GetGamePath() / "patched" / "default.xex";
    const bool usePatchedModule = std::filesystem::exists(patchedModulePath);
    bool runInstallerWizard = forceInstaller || forceDLCInstaller || !isGameInstalled || !GameBuilder::IsGameReady(GetGamePath());
    if (runInstallerWizard)
    {
        // The installer is always a window. The setting for the game stays as it is.
        const auto isFullscreen = Config::Fullscreen.Value;
        Config::Fullscreen = false;

        if (!Video::CreateHostDevice(sdlVideoDriver, graphicsApiRetry))
        {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, GameWindow::GetTitle(), Localise("Video_BackendError").c_str(), GameWindow::s_pWindow);
            std::_Exit(1);
        }

        ImFontAtlasSnapshot::Init(true);

        InstallerWizard::Run(GetGamePath());

        Config::Fullscreen = isFullscreen;
        Config::Save();

        // The game starts the next time, with its own code loaded.
        std::_Exit(0);
    }

    // ModLoader::Init();

    KiSystemStartup();

    if (usePatchedModule)
        modulePath = patchedModulePath;

    uint32_t entry = LdrLoadModule(modulePath);

    if (!Video::CreateHostDevice(sdlVideoDriver, graphicsApiRetry))
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, GameWindow::GetTitle(), Localise("Video_BackendError").c_str(), GameWindow::s_pWindow);
        std::_Exit(1);
    }

    LOGN_WARNING("Start Guest Thread");
    LOGN_WARNING(modulePath.string());

    GuestThread::Start({ entry, 0, 0 });

    return 0;
}
