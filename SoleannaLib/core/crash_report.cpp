// Prints where a crash happened, using the names from the build's symbol file.
// Recompiled functions are named after their Xbox address, so this shows guest code too.
#include <stdafx.h>
#include "crash_report.h"

#ifdef _WIN32
#include <cpu/ppc_context.h>
#include <kernel/memory.h>
#include <dbghelp.h>
#include <tlhelp32.h>
#include <io.h>
#include <os/process.h>

static void PrepareNames()
{
    SymSetOptions(SYMOPT_UNDNAME | SYMOPT_LOAD_LINES | SYMOPT_DEFERRED_LOADS);
    SymInitialize(GetCurrentProcess(), nullptr, TRUE);
}

static void PrintStack(HANDLE thread, CONTEXT context, int count)
{
    const auto process = GetCurrentProcess();

    STACKFRAME64 frame{};
    frame.AddrPC = { context.Rip, 0, AddrModeFlat };
    frame.AddrFrame = { context.Rbp, 0, AddrModeFlat };
    frame.AddrStack = { context.Rsp, 0, AddrModeFlat };

    for (int i = 0; i < count; i++)
    {
        if (!StackWalk64(IMAGE_FILE_MACHINE_AMD64, process, thread, &frame, &context, nullptr,
            SymFunctionTableAccess64, SymGetModuleBase64, nullptr) || !frame.AddrPC.Offset)
        {
            break;
        }

        alignas(SYMBOL_INFO) char buffer[sizeof(SYMBOL_INFO) + 256]{};
        auto symbol = (SYMBOL_INFO*)buffer;
        symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
        symbol->MaxNameLen = 255;
        DWORD64 offset = 0;
        const bool found = SymFromAddr(process, frame.AddrPC.Offset, &offset, symbol);
        fprintf(stderr, "  %s+0x%llX\n", found ? symbol->Name : "?", found ? offset : frame.AddrPC.Offset);
    }
}

// The time of the last sign of life while the game loads something, or 0 while it doesn't.
static std::atomic<uint64_t> g_loadingTime{};

void WatchLoading(bool isLoading)
{
    g_loadingTime = isLoading ? GetTickCount64() : 0;
}

void WatchLoadingProgress()
{
    if (g_loadingTime)
        g_loadingTime = GetTickCount64();
}

// Loading that never ends looks like a crash to the player, but leaves nothing behind. Write down what everything is waiting for.
static void ReportStuckLoading()
{
    fprintf(stderr, "Crash: loading is stuck. What every thread is doing:\n");
    PrepareNames();

    const auto snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    THREADENTRY32 entry{ sizeof(entry) };

    for (auto isFound = Thread32First(snapshot, &entry); isFound; isFound = Thread32Next(snapshot, &entry))
    {
        if (entry.th32OwnerProcessID != GetCurrentProcessId() || entry.th32ThreadID == GetCurrentThreadId())
            continue;

        const auto thread = OpenThread(THREAD_ALL_ACCESS, FALSE, entry.th32ThreadID);

        if (!thread)
            continue;

        CONTEXT context{};
        context.ContextFlags = CONTEXT_FULL;

        // Only as long as it takes to read the registers: a stopped thread may hold a lock that printing needs.
        SuspendThread(thread);
        const auto isRead = GetThreadContext(thread, &context);
        ResumeThread(thread);

        fprintf(stderr, "thread %lu\n", entry.th32ThreadID);

        if (isRead)
            PrintStack(thread, context, 24);

        CloseHandle(thread);
    }

    CloseHandle(snapshot);
    fflush(stderr);
}

static DWORD WINAPI WatchThread(void*)
{
    while (true)
    {
        Sleep(1000);

        if (const uint64_t time = g_loadingTime; time && GetTickCount64() > time + 20000)
        {
            ReportStuckLoading();
            return 0;
        }
    }
}

static LONG WINAPI ReportCrash(EXCEPTION_POINTERS* info)
{
    static std::atomic_flag s_reported;
    if (s_reported.test_and_set())
        Sleep(INFINITE);

    const auto process = GetCurrentProcess();
    const auto record = info->ExceptionRecord;
    fprintf(stderr, "Crash 0x%08lX at %p", record->ExceptionCode, record->ExceptionAddress);

    if (record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && record->NumberParameters >= 2)
    {
        const auto address = record->ExceptionInformation[1];
        fprintf(stderr, " accessing %p", (void*)address);

        if (address - uintptr_t(g_memory.base) < PPC_MEMORY_SIZE)
            fprintf(stderr, " (game address %08X)", uint32_t(address - uintptr_t(g_memory.base)));
    }

    if (auto ctx = GetPPCContext())
    {
        fprintf(stderr, "\nlr %08X ctr %08X r1 %08X r3 %08X r4 %08X r5 %08X r11 %08X",
            uint32_t(ctx->lr), ctx->ctr.u32, ctx->r1.u32, ctx->r3.u32, ctx->r4.u32, ctx->r5.u32, ctx->r11.u32);

        // The memory r4 points to. For crashes in the heap functions this is the block and its header.
        const uint32_t begin = (ctx->r4.u32 & ~15u) - 0x40;
        if (begin >= PPC_VIRTUAL_MEMORY_BEGIN && begin < PPC_VIRTUAL_MEMORY_END - 0x100)
        {
            for (uint32_t i = 0; i < 0x100; i += 4)
            {
                if (i % 16 == 0)
                    fprintf(stderr, "\n  %08X:", begin + i);
                fprintf(stderr, " %08X", __builtin_bswap32(*(uint32_t*)(g_memory.base + begin + i)));
            }
        }
    }

    fprintf(stderr, "\n");

    // The functions of the game that led here. Every stack frame starts with the address of the one before it,
    // and the return address is saved below that.
    if (auto ctx = GetPPCContext())
    {
        fprintf(stderr, "game calls:");

        const auto isStack = [](uint32_t address) { return address >= PPC_VIRTUAL_MEMORY_BEGIN && address < PPC_MEMORY_SIZE - 16 && address % 4 == 0; };

        for (uint32_t i = 0, frame = ctx->r1.u32; i < 24 && isStack(frame); i++)
        {
            const auto previous = __builtin_bswap32(*(uint32_t*)(g_memory.base + frame));

            if (previous <= frame || !isStack(previous))
                break;

            fprintf(stderr, " %08X", __builtin_bswap32(*(uint32_t*)(g_memory.base + previous - 8)));
            frame = previous;
        }

        fprintf(stderr, "\n");
    }

    PrepareNames();
    PrintStack(GetCurrentThread(), *info->ContextRecord, 40);

    fflush(stderr);
    fflush(stdout);
    TerminateProcess(process, record->ExceptionCode);
    return EXCEPTION_EXECUTE_HANDLER;
}

void OpenLogFile()
{
    // Tests redirect the output to a file themselves. Otherwise keep a log for each session in the
    // "logs" folder next to the game, also if a launcher passed on a pipe or NUL as the output.
    const auto output = GetStdHandle(STD_OUTPUT_HANDLE);
    if (output && output != INVALID_HANDLE_VALUE && GetFileType(output) == FILE_TYPE_DISK)
        return;

    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    const auto folder = std::filesystem::path(path).parent_path() / "logs";

    std::error_code ec;
    std::filesystem::create_directories(folder, ec);

    // The newest ten are enough.
    std::vector<std::filesystem::path> files{};

    for (const auto& entry : std::filesystem::directory_iterator(folder, ec))
    {
        if (entry.path().extension() == ".log")
            files.push_back(entry.path());
    }

    std::sort(files.begin(), files.end());

    for (size_t i = 0; i + 10 <= files.size(); i++)
        std::filesystem::remove(files[i], ec);

    SYSTEMTIME time;
    GetLocalTime(&time);
    const auto file = folder / fmt::format("{:04}-{:02}-{:02} {:02}-{:02}-{:02}.log",
        time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute, time.wSecond);

    if (_wfreopen(file.c_str(), L"w", stdout))
    {
        os::process::g_consoleVisible = true; // the logger prints only if this is set
        setvbuf(stdout, nullptr, _IONBF, 0);
        // One file handle for both, so that their lines stay in order.
        _wfreopen(L"NUL", L"w", stderr);
        _dup2(_fileno(stdout), _fileno(stderr));
        setvbuf(stderr, nullptr, _IONBF, 0);
    }
}

void InstallCrashReport()
{
    fflush(stdout);
    setvbuf(stdout, nullptr, _IONBF, 0);
    SetUnhandledExceptionFilter(ReportCrash);
    CloseHandle(CreateThread(nullptr, 0, WatchThread, nullptr, 0, nullptr));
}
#else
void OpenLogFile() {}
void InstallCrashReport() {}
void WatchLoading(bool) {}
void WatchLoadingProgress() {}
#endif
