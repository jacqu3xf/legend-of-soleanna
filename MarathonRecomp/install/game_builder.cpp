#include "game_builder.h"
#include <game_library.h>
#include <os/process.h>

bool GameBuilder::IsGameReady(const std::filesystem::path& home)
{
    std::error_code ec;
    return IsGameLibraryReady() && std::filesystem::exists(home / "patched" / "default.xex", ec);
}

#ifdef _WIN32

// Runs the background program without a window. It and everything it started end when this returns.
static bool RunEngine(const std::vector<std::wstring>& arguments, const std::function<bool(const std::string&, const std::string&)>& callback, std::string& error)
{
    const auto path = os::process::GetExecutableRoot() / "data" / "tools" / "Setup.exe";
    std::wstring command = L"\"" + path.wstring() + L"\"";

    for (auto argument : arguments)
    {
        // A backslash in front of the closing quote would belong to the quote.
        while (argument.ends_with(L'\\'))
            argument.pop_back();

        command += L" \"" + argument + L"\"";
    }

    SECURITY_ATTRIBUTES security{ sizeof(security), nullptr, TRUE };
    HANDLE read{}, write{};

    if (!CreatePipe(&read, &write, &security, 0))
        return false;

    SetHandleInformation(read, HANDLE_FLAG_INHERIT, 0);

    const auto job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits));

    STARTUPINFOW startup{ sizeof(startup) };
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdOutput = write;

    PROCESS_INFORMATION process{};
    const auto isStarted = CreateProcessW(path.c_str(), command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED, nullptr, nullptr, &startup, &process);

    CloseHandle(write);

    if (!isStarted)
    {
        error = "Files of the installer are missing. Extract the whole zip again, with the data folder.";
        CloseHandle(read);
        CloseHandle(job);
        return false;
    }

    AssignProcessToJobObject(job, process.hProcess);
    ResumeThread(process.hThread);

    std::string text;
    auto isGoingOn = true;

    while (isGoingOn)
    {
        DWORD available{};

        if (!PeekNamedPipe(read, nullptr, 0, nullptr, &available, nullptr))
            break;

        if (available == 0)
        {
            // Nothing new, but the user may want to stop.
            isGoingOn = callback({}, {});
            Sleep(50);
            continue;
        }

        char buffer[4096];
        DWORD size{};

        if (!ReadFile(read, buffer, sizeof(buffer), &size, nullptr))
            break;

        text.append(buffer, size);

        for (size_t end; isGoingOn && (end = text.find('\n')) != std::string::npos; text.erase(0, end + 1))
        {
            const auto line = text.substr(0, end);
            const auto tab = line.find('\t');

            if (tab == std::string::npos)
                continue;

            if (line.starts_with("error\t"))
                error = line.substr(tab + 1);
            else
                isGoingOn = callback(line.substr(0, tab), line.substr(tab + 1));
        }
    }

    DWORD code = 1;

    if (isGoingOn)
    {
        WaitForSingleObject(process.hProcess, INFINITE);
        GetExitCodeProcess(process.hProcess, &code);
    }

    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    CloseHandle(read);
    CloseHandle(job);

    return isGoingOn && code == 0;
}

static std::filesystem::path ToPath(const std::string& text)
{
    return std::u8string(text.begin(), text.end());
}

void GameBuilder::FindMods(const std::vector<std::filesystem::path>& places, Sources& found)
{
    std::vector<std::wstring> arguments{ L"find" };
    std::string error;

    for (const auto& place : places)
        arguments.push_back(std::filesystem::absolute(place).wstring());

    RunEngine(arguments, [&](const std::string& kind, const std::string& text)
    {
        if (const auto tab = text.find('\t'); kind == "mod" && tab != std::string::npos)
            found[text.substr(0, tab)] = ToPath(text.substr(tab + 1));

        return true;
    }, error);
}

bool GameBuilder::Build(const std::filesystem::path& home, const Sources& sources, const std::function<bool(float)>& progress, std::string& error)
{
    // In a portable installation, the path of the program's own folder is empty.
    std::vector<std::wstring> arguments{ L"build", std::filesystem::absolute(home.empty() ? "." : home).lexically_normal().wstring() };
    auto ratio = 0.0f;

    for (const auto& [name, path] : sources)
        arguments.push_back(std::wstring(name.begin(), name.end()) + L"=" + path.wstring());

    return RunEngine(arguments, [&](const std::string& kind, const std::string& text)
    {
        if (kind == "progress")
            ratio = std::strtof(text.c_str(), nullptr);

        return progress(ratio);
    }, error);
}

#else

void GameBuilder::FindMods(const std::vector<std::filesystem::path>&, Sources&) {}

bool GameBuilder::Build(const std::filesystem::path&, const Sources&, const std::function<bool(float)>&, std::string& error)
{
    error = "The installer only works on Windows for now.";
    return false;
}

#endif
