// Decrypts an XEX and applies the executable patches from Sonic '06 Mod Manager
// scripts (.mlua), writing a plain XEX that XenonRecomp can translate.
//
// Patch semantics follow Mod Manager's UnifyPatcher: "Executable" offsets are
// offsets into the decrypted, decompressed file, "Virtual" ones are guest addresses. Commands
// that edit game archives are reported, not applied.

#include <file.h>
#include <xex.h>
#include <aes.hpp>
#include <fmt/core.h>
#include <algorithm>
#include <charconv>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

struct Mapping
{
    uint32_t address;
    uint32_t offset;
    uint32_t size;
};

static std::vector<uint8_t> g_file;
static std::vector<Mapping> g_mappings;
static std::map<uint32_t, std::pair<uint8_t, std::string>> g_written;
static size_t g_overlaps;

static uint32_t ParseNumber(std::string_view text, int base)
{
    if (base == 16 && (text.starts_with("0x") || text.starts_with("0X")))
        text.remove_prefix(2);

    uint32_t value{};
    const auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), value, base);
    if (text.empty() || ec != std::errc{} || end != text.data() + text.size())
        throw std::runtime_error(fmt::format("bad number '{}'", text));

    return value;
}

static std::vector<uint8_t> ParseBytes(std::string text)
{
    std::erase_if(text, [](unsigned char c) { return isspace(c); });
    if (text.starts_with("0x"))
        text.erase(0, 2);

    if (text.empty() || text.size() % 2 != 0)
        throw std::runtime_error(fmt::format("bad byte string '{}'", text));

    std::vector<uint8_t> bytes;
    for (size_t i = 0; i < text.size(); i += 2)
        bytes.push_back(uint8_t(ParseNumber(std::string_view(text).substr(i, 2), 16)));

    return bytes;
}

static uint32_t VirtualToOffset(uint32_t address)
{
    for (const auto& m : g_mappings)
    {
        if (address >= m.address && address - m.address < m.size)
            return m.offset + (address - m.address);
    }

    throw std::runtime_error(fmt::format("address 0x{:X} has no data in the file", address));
}

static uint32_t OffsetToVirtual(uint32_t offset)
{
    for (const auto& m : g_mappings)
    {
        if (offset >= m.offset && offset - m.offset < m.size)
            return m.address + (offset - m.offset);
    }

    throw std::runtime_error(fmt::format("offset 0x{:X} is outside the image", offset));
}

static void Write(uint32_t offset, const std::vector<uint8_t>& bytes, const std::string& source)
{
    const uint32_t address = OffsetToVirtual(offset);
    OffsetToVirtual(offset + uint32_t(bytes.size()) - 1);

    std::string before, after;
    for (size_t i = 0; i < std::min<size_t>(bytes.size(), 16); i++)
    {
        before += fmt::format("{:02X}", g_file[offset + i]);
        after += fmt::format("{:02X}", bytes[i]);
    }

    for (size_t i = 0; i < bytes.size(); i++)
    {
        const auto [it, inserted] = g_written.try_emplace(offset + uint32_t(i), bytes[i], source);
        if (!inserted && it->second.first != bytes[i])
        {
            fmt::println("  overlap at 0x{:X}: {} replaces {}", address + i, source, it->second.second);
            g_overlaps++;
        }

        it->second = { bytes[i], source };
        g_file[offset + i] = bytes[i];
    }

    fmt::println("  0x{:X} {} bytes ({}) {} -> {}", address, bytes.size(), source, before, after);
}

static std::vector<std::string> ParseParameters(const std::string& line, size_t open)
{
    const size_t close = line.rfind(')');
    if (close == std::string::npos || close < open)
        throw std::runtime_error("missing ')'");

    std::vector<std::string> result;
    std::stringstream stream(line.substr(open + 1, close - open - 1));
    std::string item;
    while (std::getline(stream, item, '|'))
    {
        const size_t first = item.find_first_not_of(" \t\"");
        const size_t last = item.find_last_not_of(" \t\"");
        result.push_back(first == std::string::npos ? "" : item.substr(first, last - first + 1));
    }

    return result;
}

static void ApplyScript(const std::string& path)
{
    std::ifstream stream(path);
    if (!stream)
        throw std::runtime_error(fmt::format("cannot open '{}'", path));

    fmt::println("{}", path);

    size_t applied = 0, skipped = 0, lineNumber = 0;
    std::string line;
    while (std::getline(stream, line))
    {
        lineNumber++;

        // Mod Manager only recognises commands at the start of a line.
        const size_t open = line.find('(');
        if (line.starts_with("--") || open == std::string::npos)
            continue;

        const std::string command = line.substr(0, open);
        const std::string source = fmt::format("line {}", lineNumber);

        try
        {
            if (command == "Title" || command == "Author" || command == "Platform" || command == "Blurb" ||
                command == "Description" || command == "DecryptExecutable")
                continue;

            const auto params = ParseParameters(line, open);
            const std::vector<uint8_t> nop{ 0x60, 0x00, 0x00, 0x00 };

            if (command == "WriteVirtualBytes" && params.size() == 2)
            {
                Write(VirtualToOffset(ParseNumber(params[0], 16)), ParseBytes(params[1]), source);
            }
            else if (command == "WriteVirtualNop" && (params.size() == 1 || params.size() == 2))
            {
                const uint32_t offset = VirtualToOffset(ParseNumber(params[0], 16));
                const uint32_t count = params.size() == 2 ? ParseNumber(params[1], 10) : 1;
                for (uint32_t i = 0; i < count; i++)
                    Write(offset + i * 4, nop, source);
            }
            else if (!params.empty() && params[0] == "Executable" &&
                (command == "WriteBytes" || command == "WriteByte") && params.size() == 3)
            {
                Write(ParseNumber(params[1], 16), ParseBytes(params[2]), source);
            }
            else if (!params.empty() && params[0] == "Executable" && command == "WriteNopPPC" &&
                (params.size() == 2 || params.size() == 3))
            {
                const uint32_t offset = ParseNumber(params[1], 16);
                const uint32_t count = params.size() == 3 ? ParseNumber(params[2], 10) : 1;
                for (uint32_t i = 0; i < count; i++)
                    Write(offset + i * 4, nop, source);
            }
            else if (line.find("Executable") != std::string::npos || command.starts_with("WriteVirtual"))
            {
                throw std::runtime_error("unsupported executable patch");
            }
            else
            {
                fmt::println("  not applied (archive edit), {}: {}", source, line.substr(0, 110));
                skipped++;
                continue;
            }

            applied++;
        }
        catch (const std::exception& e)
        {
            throw std::runtime_error(fmt::format("{}:{}: {}: {}", path, lineNumber, e.what(), line.substr(0, 110)));
        }
    }

    fmt::println("  {} executable patches applied, {} archive edits left for the asset step", applied, skipped);
}

static void DecryptAndMap()
{
    if (g_file.size() < sizeof(Xex2Header) || memcmp(g_file.data(), "XEX2", 4) != 0)
        throw std::runtime_error("not an XEX2 file");

    auto* header = reinterpret_cast<Xex2Header*>(g_file.data());
    auto* security = reinterpret_cast<Xex2SecurityInfo*>(g_file.data() + header->securityOffset.get());
    auto* format = const_cast<Xex2OptFileFormatInfo*>(reinterpret_cast<const Xex2OptFileFormatInfo*>(
        getOptHeaderPtr(g_file.data(), XEX_HEADER_FILE_FORMAT_INFO)));

    if (format == nullptr)
        throw std::runtime_error("missing file format info");

    const uint32_t headerSize = header->headerSize;
    const size_t bodySize = g_file.size() - headerSize;

    if (format->encryptionType == XEX_ENCRYPTION_NORMAL)
    {
        // Retail games use the retail key; modules built with the SDK use an all-zero key.
        constexpr uint8_t devkitKey[16]{};
        bool found = false;

        for (const uint8_t* key : { Xex2RetailKey, devkitKey })
        {
            AES_ctx aes;
            uint8_t sessionKey[16];
            memcpy(sessionKey, security->aesKey, sizeof(sessionKey));
            AES_init_ctx_iv(&aes, key, AESBlankIV);
            AES_CBC_decrypt_buffer(&aes, sessionKey, sizeof(sessionKey));

            std::vector<uint8_t> body(g_file.begin() + headerSize, g_file.end());
            AES_init_ctx_iv(&aes, sessionKey, AESBlankIV);
            AES_CBC_decrypt_buffer(&aes, body.data(), bodySize & ~size_t(15));

            if (body[0] == 'M' && body[1] == 'Z')
            {
                memcpy(g_file.data() + headerSize, body.data(), bodySize);
                format->encryptionType = XEX_ENCRYPTION_NONE;
                fmt::println("decrypted with the {} key", key == devkitKey ? "devkit" : "retail");
                found = true;
                break;
            }
        }

        if (!found)
            throw std::runtime_error("neither the retail nor the devkit key decrypts this file");
    }

    uint32_t address = security->loadAddress;
    if (auto* base = reinterpret_cast<const be<uint32_t>*>(getOptHeaderPtr(g_file.data(), XEX_HEADER_IMAGE_BASE_ADDRESS)))
        address = *base;

    // Mod Manager patches a fully decompressed file, so every offset is simply
    // header size + (address - base). Expand the zero-filled gaps to match.
    if (format->compressionType == XEX_COMPRESSION_BASIC)
    {
        const auto* blocks = reinterpret_cast<const Xex2FileBasicCompressionBlock*>(format + 1);
        const size_t count = format->infoSize / sizeof(Xex2FileBasicCompressionInfo) - 1;

        std::vector<uint8_t> image;
        size_t offset = headerSize;
        for (size_t i = 0; i < count; i++)
        {
            const uint32_t dataSize = blocks[i].dataSize;
            if (offset + dataSize > g_file.size())
                throw std::runtime_error("file is truncated");

            image.insert(image.end(), g_file.begin() + offset, g_file.begin() + offset + dataSize);
            image.resize(image.size() + blocks[i].zeroSize);
            offset += dataSize;
        }

        // Loaders copy the full image size from uncompressed files.
        image.resize(std::max<size_t>(image.size(), security->imageSize));
        format->compressionType = XEX_COMPRESSION_NONE;

        g_file.resize(headerSize);
        g_file.insert(g_file.end(), image.begin(), image.end());
    }
    else if (format->compressionType != XEX_COMPRESSION_NONE)
    {
        throw std::runtime_error("LZX-compressed files aren't supported");
    }

    g_mappings.push_back({ address, headerSize, uint32_t(g_file.size() - headerSize) });
}

int main(int argc, char* argv[])
{
    if (argc < 3)
    {
        fmt::println(stderr, "Usage: {} <input.xex> <output.xex> [patch.mlua...]", argv[0]);
        return 1;
    }

    try
    {
        g_file = LoadFile(argv[1]);
        if (g_file.empty())
            throw std::runtime_error(fmt::format("cannot read '{}'", argv[1]));

        DecryptAndMap();
        for (int i = 3; i < argc; i++)
            ApplyScript(argv[i]);

        std::ofstream out(argv[2], std::ios::binary);
        out.write(reinterpret_cast<const char*>(g_file.data()), g_file.size());
        out.close();
        if (!out)
            throw std::runtime_error(fmt::format("cannot write '{}'", argv[2]));

        fmt::println("{} patched bytes, {} overlapping bytes", g_written.size(), g_overlaps);
    }
    catch (const std::exception& e)
    {
        fmt::println(stderr, "ERROR: {}", e.what());
        return 1;
    }

    return 0;
}
