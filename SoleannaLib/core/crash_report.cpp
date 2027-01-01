// Prints where a crash happened, using the names from the build's symbol file.
// Recompiled functions are named after their Xbox address, so this shows guest code too.
#include <stdafx.h>
#include "crash_report.h"

#ifdef _WIN32
#include <cpu/ppc_context.h>
#include <kernel/memory.h>
#include <dbghelp.h>
#include <io.h>
#include <os/process.h>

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

    SymSetOptions(SYMOPT_UNDNAME | SYMOPT_LOAD_LINES | SYMOPT_DEFERRED_LOADS);
    SymInitialize(process, nullptr, TRUE);

    CONTEXT context = *info->ContextRecord;
    STACKFRAME64 frame{};
    frame.AddrPC = { context.Rip, 0, AddrModeFlat };
    frame.AddrFrame = { context.Rbp, 0, AddrModeFlat };
    frame.AddrStack = { context.Rsp, 0, AddrModeFlat };

    for (int i = 0; i < 40; i++)
    {
        if (!StackWalk64(IMAGE_FILE_MACHINE_AMD64, process, GetCurrentThread(), &frame, &context, nullptr,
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
}
#else
void OpenLogFile() {}
void InstallCrashReport() {}
#endif
