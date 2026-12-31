// Xbox 360 system functions used by Core.xex.
//
// Marathon replaces the game's file and string functions at a higher level, so it
// only has placeholders for many of the kernel functions below. Core.xex has its own
// copies of those libraries and calls the kernel directly. core_names.h points Core.xex
// at these versions; the game keeps using Marathon's.
#include <stdafx.h>
#include <kernel/function.h>
#include <kernel/memory.h>
#include <kernel/xam.h>
#include <kernel/xdm.h>
#include <kernel/io/file_system.h>
#include <os/logger.h>

struct Event;
uint32_t NtSetEvent(Event* handle, uint32_t* previousState);

namespace
{
    constexpr uint32_t NT_NO_MORE_FILES = 0x80000006;
    constexpr uint32_t NT_UNSUCCESSFUL = 0xC0000001;
    constexpr uint32_t NT_INVALID_HANDLE = 0xC0000008;
    constexpr uint32_t NT_END_OF_FILE = 0xC0000011;
    constexpr uint32_t NT_OBJECT_NAME_NOT_FOUND = 0xC0000034;
    constexpr uint32_t NT_ENTRYPOINT_NOT_FOUND = 0xC0000139;

    // Same value for every file: nothing depends on real timestamps.
    constexpr uint64_t FAKE_FILE_TIME = 0x01C6F5B0A0000000;

    struct CoreFile : KernelObject
    {
        std::mutex mutex;
        std::fstream stream;
        std::filesystem::path path;
        bool isDirectory{};
        uint64_t position{};
        std::vector<std::filesystem::directory_entry> entries;
        size_t nextEntry{};
    };

    CoreFile* GetFile(uint32_t handle)
    {
        if (handle == 0 || handle == 0xFFFFFFFF || !IsKernelObject(handle))
            return nullptr;

        return dynamic_cast<CoreFile*>(GetKernelObject(handle));
    }

    std::string ReadAnsiString(uint8_t* base, uint32_t address)
    {
        if (!address)
            return {};

        const uint32_t length = PPC_LOAD_U16(address);
        const uint32_t buffer = PPC_LOAD_U32(address + 4);
        return buffer ? std::string((const char*)base + buffer, length) : std::string();
    }

    std::filesystem::path ResolveObjectPath(uint8_t* base, uint32_t attributes)
    {
        auto name = ReadAnsiString(base, PPC_LOAD_U32(attributes + 4));

        if (name.starts_with("\\??\\"))
            name.erase(0, 4);

        // Opening a volume or folder may leave a trailing slash.
        auto path = FileSystem::ResolvePath(name, false);
        return path.has_filename() ? path : path.parent_path();
    }

    void SetIoStatus(uint8_t* base, uint32_t address, uint32_t status, uint32_t information)
    {
        if (!address)
            return;

        PPC_STORE_U32(address, status);
        PPC_STORE_U32(address + 4, information);
    }

    uint32_t OpenFile(uint8_t* base, uint32_t handleOut, uint32_t access, uint32_t attributes, uint32_t ioStatus, uint32_t disposition)
    {
        enum { SUPERSEDE, OPEN, CREATE, OPEN_IF, OVERWRITE, OVERWRITE_IF };

        const auto path = ResolveObjectPath(base, attributes);
        std::error_code ec;
        const bool exists = std::filesystem::exists(path, ec);
        const bool write = (access & 0x40000000) || (access & 0x10000000) || (access & 0x6);

        PPC_STORE_U32(handleOut, 0);

        if ((!exists && (disposition == OPEN || disposition == OVERWRITE)) || (exists && disposition == CREATE))
        {
            SetIoStatus(base, ioStatus, NT_OBJECT_NAME_NOT_FOUND, 0);
            return exists ? 0xC0000035 : NT_OBJECT_NAME_NOT_FOUND;
        }

        auto file = CreateKernelObject<CoreFile>();
        file->path = path;
        file->isDirectory = exists && std::filesystem::is_directory(path, ec);

        if (!file->isDirectory)
        {
            const bool truncate = !exists || disposition == SUPERSEDE || disposition == OVERWRITE || disposition == OVERWRITE_IF;
            auto mode = std::ios::in | std::ios::binary;

            if (write)
                mode |= std::ios::out;
            if (write && truncate)
                mode |= std::ios::trunc;

            file->stream.open(path, mode);

            if (!file->stream.is_open())
            {
                DestroyKernelObject(file);
                SetIoStatus(base, ioStatus, NT_UNSUCCESSFUL, 0);
                return NT_UNSUCCESSFUL;
            }
        }

        PPC_STORE_U32(handleOut, GetKernelHandle(file));
        SetIoStatus(base, ioStatus, STATUS_SUCCESS, exists ? 1 : 2);
        return STATUS_SUCCESS;
    }

    void WriteNetworkInfo(uint8_t* base, uint32_t address, const std::filesystem::path& path, bool isDirectory)
    {
        std::error_code ec;
        const uint64_t size = isDirectory ? 0 : std::filesystem::file_size(path, ec);

        for (uint32_t i = 0; i < 4; i++)
            PPC_STORE_U64(address + i * 8, FAKE_FILE_TIME);

        PPC_STORE_U64(address + 0x20, size);
        PPC_STORE_U64(address + 0x28, size);
        PPC_STORE_U32(address + 0x30, isDirectory ? 0x10 : 0x80);
        PPC_STORE_U32(address + 0x34, 0);
    }

    bool MatchPattern(std::string_view pattern, std::string_view name)
    {
        if (pattern.empty() || pattern == "*.*")
            return true;

        if (pattern[0] == '*')
        {
            for (size_t i = 0; i <= name.size(); i++)
            {
                if (pattern.size() == 1 || MatchPattern(pattern.substr(1), name.substr(i)))
                    return true;
            }
            return false;
        }

        if (name.empty() || (pattern[0] != '?' && tolower((uint8_t)pattern[0]) != tolower((uint8_t)name[0])))
            return false;

        return pattern.size() == 1 ? name.size() == 1 : MatchPattern(pattern.substr(1), name.substr(1));
    }

    // Reads variadic arguments, which the Xbox 360 stores as 8-byte slots.
    struct GuestArgs
    {
        PPCContext* ctx{};
        uint8_t* base{};
        uint32_t list{};  // va_list, or 0 to read registers
        uint32_t index{}; // next argument, counted from r3

        uint64_t Next()
        {
            if (list)
            {
                const uint64_t value = PPC_LOAD_U64(list);
                list += 8;
                return value;
            }

            const uint32_t i = index++;
            const PPCRegister* registers[] = { &ctx->r3, &ctx->r4, &ctx->r5, &ctx->r6, &ctx->r7, &ctx->r8, &ctx->r9, &ctx->r10 };
            return i < 8 ? registers[i]->u64 : PPC_LOAD_U64(ctx->r1.u32 + 0x10 + i * 8);
        }
    };

    std::string ReadString(uint8_t* base, uint32_t address, bool wide, int precision)
    {
        if (!address)
            return "(null)";

        std::string result;
        for (uint32_t i = 0; precision < 0 || i < uint32_t(precision); i++)
        {
            const uint32_t c = wide ? PPC_LOAD_U16(address + i * 2) : PPC_LOAD_U8(address + i);
            if (!c)
                break;
            result += wide && c > 0xFF ? '?' : char(c);
        }
        return result;
    }

    std::string Format(uint8_t* base, const std::string& format, GuestArgs& args, bool wideFormat)
    {
        std::string result;

        for (size_t i = 0; i < format.size();)
        {
            if (format[i] != '%')
            {
                result += format[i++];
                continue;
            }

            if (++i < format.size() && format[i] == '%')
            {
                result += '%';
                i++;
                continue;
            }

            std::string flags;
            int width = -1, precision = -1;

            while (i < format.size() && strchr("-+ #0", format[i]))
                flags += format[i++];

            auto number = [&]
            {
                if (i < format.size() && format[i] == '*')
                {
                    i++;
                    return int(args.Next());
                }
                int value = 0;
                while (i < format.size() && isdigit((uint8_t)format[i]))
                    value = value * 10 + (format[i++] - '0');
                return value;
            };

            if (i < format.size() && (format[i] == '*' || isdigit((uint8_t)format[i])))
                width = number();

            if (width < -1)
            {
                flags += '-';
                width = -width;
            }

            if (i < format.size() && format[i] == '.')
            {
                i++;
                precision = number();
            }

            bool is64 = false, wide = wideFormat, narrow = false;
            while (i < format.size())
            {
                if (format.compare(i, 3, "I64") == 0) { is64 = true; i += 3; }
                else if (format.compare(i, 2, "ll") == 0) { is64 = true; i += 2; }
                else if (format[i] == 'l' || format[i] == 'w') { wide = true; i++; }
                else if (format[i] == 'h') { narrow = true; i++; }
                else break;
            }

            if (i >= format.size())
                break;

            const char type = format[i++];
            std::string spec = "%" + flags;
            if (width >= 0)
                spec += std::to_string(width);
            if (precision >= 0)
                spec += "." + std::to_string(precision);

            char buffer[1024];
            buffer[0] = 0;

            switch (type)
            {
                case 'd': case 'i':
                {
                    const uint64_t value = args.Next();
                    snprintf(buffer, sizeof(buffer), (spec + "lld").c_str(), (long long)(is64 ? int64_t(value) : int32_t(value)));
                    break;
                }
                case 'u': case 'x': case 'X': case 'o':
                {
                    const uint64_t value = args.Next();
                    snprintf(buffer, sizeof(buffer), (spec + "ll" + type).c_str(), (unsigned long long)(is64 ? value : uint32_t(value)));
                    break;
                }
                case 'p':
                    snprintf(buffer, sizeof(buffer), "%08X", uint32_t(args.Next()));
                    break;
                case 'c': case 'C':
                    snprintf(buffer, sizeof(buffer), (spec + "c").c_str(), char(args.Next()));
                    break;
                case 'e': case 'E': case 'f': case 'g': case 'G': case 'a': case 'A':
                    snprintf(buffer, sizeof(buffer), (spec + type).c_str(), std::bit_cast<double>(args.Next()));
                    break;
                case 's': case 'S':
                {
                    // %S means the opposite width to the format string.
                    if (type == 'S')
                        wide = !wideFormat;
                    auto text = ReadString(base, uint32_t(args.Next()), wide && !narrow, precision);
                    if (width > int(text.size()))
                        text.insert(flags.find('-') != std::string::npos ? text.size() : 0, width - text.size(), ' ');
                    result += text;
                    break;
                }
                default:
                    LOGF_WARNING("Unknown format type '{}' in \"{}\"", type, format);
                    break;
            }

            result += buffer;
        }

        return result;
    }

    uint32_t WriteText(uint8_t* base, uint32_t buffer, uint32_t count, const std::string& text, bool wide)
    {
        const uint32_t length = uint32_t(text.size());
        const uint32_t copied = std::min(length, count);

        for (uint32_t i = 0; i < copied; i++)
        {
            if (wide)
                PPC_STORE_U16(buffer + i * 2, uint8_t(text[i]));
            else
                PPC_STORE_U8(buffer + i, uint8_t(text[i]));
        }

        if (length < count)
        {
            if (wide)
                PPC_STORE_U16(buffer + length * 2, 0);
            else
                PPC_STORE_U8(buffer + length, 0);
        }

        return length > count ? uint32_t(-1) : length;
    }
}

PPC_FUNC(core__imp__NtCreateFile)
{
    ctx.r3.u64 = OpenFile(base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32, ctx.r10.u32);
}

PPC_FUNC(core__imp__NtOpenFile)
{
    ctx.r3.u64 = OpenFile(base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32, 1);
}

static void TransferFile(PPCContext& ctx, uint8_t* base, bool write)
{
    auto file = GetFile(ctx.r3.u32);
    const uint32_t event = ctx.r4.u32;
    const uint32_t ioStatus = ctx.r7.u32;
    const uint32_t length = ctx.r9.u32;
    const uint32_t offset = ctx.r10.u32;

    if (!file || file->isDirectory)
    {
        ctx.r3.u64 = NT_INVALID_HANDLE;
        return;
    }

    uint32_t status = STATUS_SUCCESS;
    uint32_t transferred = 0;
    {
        std::lock_guard lock(file->mutex);

        if (offset)
        {
            // -2 means "use the current position".
            const uint64_t value = PPC_LOAD_U64(offset);
            if (int64_t(value) >= 0)
                file->position = value;
        }

        auto data = (char*)base + ctx.r8.u32;
        file->stream.clear();

        if (write)
        {
            file->stream.seekp(file->position);
            file->stream.write(data, length);
            transferred = file->stream.good() ? length : 0;
            status = file->stream.good() ? STATUS_SUCCESS : NT_UNSUCCESSFUL;
        }
        else
        {
            file->stream.seekg(file->position);
            file->stream.read(data, length);
            transferred = uint32_t(file->stream.gcount());
            status = !transferred && length ? NT_END_OF_FILE : STATUS_SUCCESS;
        }

        file->position += transferred;
    }

    SetIoStatus(base, ioStatus, status, transferred);

    // Transfers finish immediately, so signal whoever would wait for them.
    if (event && IsKernelObject(event))
        NtSetEvent(GetKernelObject<Event>(event), nullptr);

    ctx.r3.u64 = status;
}

PPC_FUNC(core__imp__NtReadFile) { TransferFile(ctx, base, false); }
PPC_FUNC(core__imp__NtWriteFile) { TransferFile(ctx, base, true); }

PPC_FUNC(core__imp__NtFlushBuffersFile)
{
    if (auto file = GetFile(ctx.r3.u32))
        file->stream.flush();

    SetIoStatus(base, ctx.r4.u32, STATUS_SUCCESS, 0);
    ctx.r3.u64 = STATUS_SUCCESS;
}

PPC_FUNC(core__imp__NtQueryInformationFile)
{
    auto file = GetFile(ctx.r3.u32);
    const uint32_t info = ctx.r5.u32, length = ctx.r6.u32, type = ctx.r7.u32;

    if (!file)
    {
        ctx.r3.u64 = NT_INVALID_HANDLE;
        return;
    }

    std::error_code ec;
    file->stream.flush();
    const uint64_t size = file->isDirectory ? 0 : std::filesystem::file_size(file->path, ec);
    memset(base + info, 0, length);

    switch (type)
    {
        case 5: // FileStandardInformation
            PPC_STORE_U64(info, size);
            PPC_STORE_U64(info + 8, size);
            PPC_STORE_U32(info + 16, 1);
            PPC_STORE_U8(info + 21, file->isDirectory);
            break;
        case 14: // FilePositionInformation
            PPC_STORE_U64(info, file->position);
            break;
        case 34: // FileNetworkOpenInformation
            WriteNetworkInfo(base, info, file->path, file->isDirectory);
            break;
        default:
            LOGF_WARNING("Unhandled file information class {}", type);
            break;
    }

    SetIoStatus(base, ctx.r4.u32, STATUS_SUCCESS, length);
    ctx.r3.u64 = STATUS_SUCCESS;
}

PPC_FUNC(core__imp__NtSetInformationFile)
{
    auto file = GetFile(ctx.r3.u32);
    const uint32_t info = ctx.r5.u32, type = ctx.r7.u32;

    if (!file)
    {
        ctx.r3.u64 = NT_INVALID_HANDLE;
        return;
    }

    if (type == 14) // FilePositionInformation
        file->position = PPC_LOAD_U64(info);
    else if (type != 20 && type != 19) // End of file and allocation size don't matter here
        LOGF_WARNING("Unhandled file information class {}", type);

    SetIoStatus(base, ctx.r4.u32, STATUS_SUCCESS, 0);
    ctx.r3.u64 = STATUS_SUCCESS;
}

PPC_FUNC(core__imp__NtQueryFullAttributesFile)
{
    const auto path = ResolveObjectPath(base, ctx.r3.u32);
    std::error_code ec;

    if (!std::filesystem::exists(path, ec))
    {
        ctx.r3.u64 = NT_OBJECT_NAME_NOT_FOUND;
        return;
    }

    WriteNetworkInfo(base, ctx.r4.u32, path, std::filesystem::is_directory(path, ec));
    ctx.r3.u64 = STATUS_SUCCESS;
}

PPC_FUNC(core__imp__NtQueryDirectoryFile)
{
    auto file = GetFile(ctx.r3.u32);
    const uint32_t ioStatus = ctx.r7.u32, buffer = ctx.r8.u32, length = ctx.r9.u32;
    const auto pattern = ReadAnsiString(base, ctx.r10.u32);
    const bool restart = PPC_LOAD_U32(ctx.r1.u32 + 0x54) != 0;

    if (!file || !file->isDirectory)
    {
        ctx.r3.u64 = NT_INVALID_HANDLE;
        return;
    }

    if (restart || !pattern.empty())
    {
        std::error_code ec;
        file->entries.clear();
        file->nextEntry = 0;

        for (const auto& entry : std::filesystem::directory_iterator(file->path, ec))
        {
            if (MatchPattern(pattern, entry.path().filename().string()))
                file->entries.push_back(entry);
        }
    }

    if (file->nextEntry >= file->entries.size())
    {
        SetIoStatus(base, ioStatus, NT_NO_MORE_FILES, 0);
        ctx.r3.u64 = NT_NO_MORE_FILES;
        return;
    }

    const auto& entry = file->entries[file->nextEntry++];
    const auto name = entry.path().filename().string();
    std::error_code ec;
    const bool isDirectory = entry.is_directory(ec);
    const uint64_t size = isDirectory ? 0 : entry.file_size(ec);
    const uint32_t nameLength = std::min<uint32_t>(uint32_t(name.size()), length > 0x40 ? length - 0x40 : 0);

    memset(base + buffer, 0, std::min(length, 0x40u));
    for (uint32_t i = 0; i < 4; i++)
        PPC_STORE_U64(buffer + 8 + i * 8, FAKE_FILE_TIME);
    PPC_STORE_U64(buffer + 0x28, size);
    PPC_STORE_U64(buffer + 0x30, size);
    PPC_STORE_U32(buffer + 0x38, isDirectory ? 0x10 : 0x80);
    PPC_STORE_U32(buffer + 0x3C, nameLength);
    memcpy(base + buffer + 0x40, name.data(), nameLength);

    SetIoStatus(base, ioStatus, STATUS_SUCCESS, 0x40 + nameLength);
    ctx.r3.u64 = STATUS_SUCCESS;
}

PPC_FUNC(core__imp__NtQueryVolumeInformationFile)
{
    const uint32_t info = ctx.r5.u32, length = ctx.r6.u32, type = ctx.r7.u32;
    memset(base + info, 0, length);

    if (type == 3) // FileFsSizeInformation
    {
        PPC_STORE_U64(info, 0x100000);
        PPC_STORE_U64(info + 8, 0x80000);
        PPC_STORE_U32(info + 16, 8);
        PPC_STORE_U32(info + 20, 0x200);
    }
    else
    {
        LOGF_WARNING("Unhandled volume information class {}", type);
    }

    SetIoStatus(base, ctx.r4.u32, STATUS_SUCCESS, length);
    ctx.r3.u64 = STATUS_SUCCESS;
}

PPC_FUNC(core__imp__NtProtectVirtualMemory)
{
    // Guest memory is always writable.
    if (ctx.r6.u32)
        PPC_STORE_U32(ctx.r6.u32, PAGE_READWRITE);

    ctx.r3.u64 = STATUS_SUCCESS;
}

PPC_FUNC(core__imp__NtQueryVirtualMemory)
{
    const uint32_t address = ctx.r3.u32, info = ctx.r4.u32;

    // Core.xex checks this area to find out whether it runs in Xenia, where game code
    // has to be written through a second mapping. Failing means "real console".
    if (address >= 0x90000000 && address < 0xA0000000)
    {
        ctx.r3.u64 = STATUS_INVALID_PARAMETER;
        return;
    }

    PPC_STORE_U32(info, address & ~0xFFFF);
    PPC_STORE_U32(info + 4, address & ~0xFFFF);
    PPC_STORE_U32(info + 8, PAGE_READWRITE);
    PPC_STORE_U32(info + 12, 0x10000);
    PPC_STORE_U32(info + 16, 0x1000); // MEM_COMMIT
    PPC_STORE_U32(info + 20, PAGE_READWRITE);
    PPC_STORE_U32(info + 24, 0x20000); // MEM_PRIVATE
    ctx.r3.u64 = STATUS_SUCCESS;
}

PPC_FUNC(core__imp__MmQueryStatistics)
{
    const uint32_t info = ctx.r3.u32;
    memset(base + info + 4, 0, 100);
    PPC_STORE_U32(info + 4, 0x20000);
    PPC_STORE_U32(info + 12, 0x10000);
    ctx.r3.u64 = STATUS_SUCCESS;
}

PPC_FUNC(core__imp__RtlFillMemoryUlong)
{
    for (uint32_t i = 0; i + 4 <= ctx.r4.u32; i += 4)
        PPC_STORE_U32(ctx.r3.u32 + i, ctx.r5.u32);
}

PPC_FUNC(core__imp__RtlImageXexHeaderField)
{
    // "Not present": Core.xex then uses its defaults.
    ctx.r3.u64 = 0;
}

PPC_FUNC(core__imp__RtlRaiseException)
{
    const uint32_t code = PPC_LOAD_U32(ctx.r3.u32);

    // Sets a thread's name for the debugger.
    if (code == 0x406D1388)
        return;

    LOGF_ERROR("Core.xex raised exception 0x{:08X} from 0x{:08X}", code, uint32_t(ctx.lr));
    fflush(stdout);
    std::_Exit(3);
}

PPC_FUNC(core__imp__XexGetModuleHandle)
{
    LOGF_WARNING("XexGetModuleHandle(\"{}\")", ctx.r3.u32 ? (const char*)base + ctx.r3.u32 : "");
    PPC_STORE_U32(ctx.r4.u32, ctx.r3.u32 ? 0 : 0x82000000);
    ctx.r3.u64 = ctx.r3.u32 ? NT_OBJECT_NAME_NOT_FOUND : STATUS_SUCCESS;
}

PPC_FUNC(core__imp__XexGetProcedureAddress)
{
    LOGF_WARNING("XexGetProcedureAddress(0x{:08X}, {})", ctx.r3.u32, ctx.r4.u32);
    PPC_STORE_U32(ctx.r5.u32, 0);
    ctx.r3.u64 = NT_ENTRYPOINT_NOT_FOUND;
}

PPC_FUNC(core__imp__XexLoadImage) { ctx.r3.u64 = NT_OBJECT_NAME_NOT_FOUND; }
PPC_FUNC(core__imp__XexUnloadImage) { ctx.r3.u64 = STATUS_SUCCESS; }

// Networking (a debug server and online tag battle) is switched off.
PPC_FUNC(core__imp__NetDll_WSAStartup) { ctx.r3.u64 = 10091; }
PPC_FUNC(core__imp__NetDll_WSACleanup) { ctx.r3.u64 = 0; }
PPC_FUNC(core__imp__NetDll_WSAGetLastError) { ctx.r3.u64 = 10050; }
PPC_FUNC(core__imp__NetDll_socket) { ctx.r3.u64 = uint32_t(-1); }
PPC_FUNC(core__imp__NetDll_closesocket) { ctx.r3.u64 = 0; }

PPC_FUNC(core__imp___vsnprintf)
{
    GuestArgs args{ &ctx, base, ctx.r6.u32 };
    const auto text = Format(base, (const char*)base + ctx.r5.u32, args, false);
    ctx.r3.u64 = WriteText(base, ctx.r3.u32, ctx.r4.u32, text, false);
}

PPC_FUNC(core__imp__sprintf)
{
    GuestArgs args{ &ctx, base, 0, 2 };
    const auto text = Format(base, (const char*)base + ctx.r4.u32, args, false);
    ctx.r3.u64 = WriteText(base, ctx.r3.u32, 0x7FFFFFFF, text, false);
}

PPC_FUNC(core__imp__vswprintf)
{
    GuestArgs args{ &ctx, base, ctx.r5.u32 };
    const auto text = Format(base, ReadString(base, ctx.r4.u32, true, -1), args, true);
    ctx.r3.u64 = WriteText(base, ctx.r3.u32, 0x7FFFFFFF, text, true);
}

PPC_FUNC(core__imp__DbgPrint)
{
    GuestArgs args{ &ctx, base, 0, 1 };
    LOGF_UTILITY("{}", Format(base, (const char*)base + ctx.r3.u32, args, false));
    ctx.r3.u64 = STATUS_SUCCESS;
}
