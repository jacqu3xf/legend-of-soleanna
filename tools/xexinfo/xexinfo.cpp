// Prints what XenonRecomp needs to know about an XEX: layout, imports and the
// addresses of the compiler's register save/restore helpers. Optionally writes
// the decrypted image so patches can be checked against it.

#include <file.h>
#include <image.h>
#include <byteswap.h>
#include <fmt/core.h>
#include <cstring>
#include <fstream>
#include <initializer_list>
#include <vector>

static void FindHelper(const Image& image, const char* name, std::initializer_list<uint32_t> pattern)
{
    for (const auto& section : image.sections)
    {
        if (!(section.flags & SectionFlags_Code))
            continue;

        for (size_t i = 0; i + pattern.size() * 4 <= section.size; i += 4)
        {
            size_t n = 0;
            for (uint32_t insn : pattern)
            {
                uint32_t value;
                memcpy(&value, section.data + i + n * 4, sizeof(value));
                if (ByteSwap(value) != insn)
                    break;
                n++;
            }

            if (n == pattern.size())
                fmt::println("{} = 0x{:X}", name, section.base + i);
        }
    }
}

int main(int argc, char* argv[])
{
    if (argc < 2 || argc > 3)
    {
        fmt::println(stderr, "Usage: {} <file.xex> [decrypted image output]", argv[0]);
        return 1;
    }

    const auto file = LoadFile(argv[1]);
    if (file.empty())
    {
        fmt::println(stderr, "Failed to load '{}'", argv[1]);
        return 1;
    }

    const auto image = Image::ParseImage(file.data(), file.size());
    if (!image.data)
    {
        fmt::println(stderr, "Failed to parse '{}'", argv[1]);
        return 1;
    }

    fmt::println("# base 0x{:X} size 0x{:X} entry 0x{:X}", image.base, image.size, image.entry_point);
    for (const auto& s : image.sections)
        fmt::println("# section {:<8} 0x{:X}-0x{:X}{}", s.name, s.base, s.base + s.size, (s.flags & SectionFlags_Code) ? " code" : "");

    FindHelper(image, "restgprlr_14_address", { 0xE9C1FF68, 0xE9E1FF70 });
    FindHelper(image, "savegprlr_14_address", { 0xF9C1FF68, 0xF9E1FF70 });
    FindHelper(image, "restfpr_14_address", { 0xC9CCFF70, 0xC9ECFF78 });
    FindHelper(image, "savefpr_14_address", { 0xD9CCFF70, 0xD9ECFF78 });
    FindHelper(image, "restvmx_14_address", { 0x3960FEE0, 0x7DCB60CE });
    FindHelper(image, "savevmx_14_address", { 0x3960FEE0, 0x7DCB61CE });
    FindHelper(image, "restvmx_64_address", { 0x3960FC00, 0x100B60CB });
    FindHelper(image, "savevmx_64_address", { 0x3960FC00, 0x100B61CB });

    for (const auto& symbol : image.symbols)
        fmt::println("# import 0x{:X} {}", symbol.address, symbol.name);

    if (argc == 3)
    {
        std::ofstream out(argv[2], std::ios::binary);
        out.write(reinterpret_cast<const char*>(image.data.get()), image.size);
        if (!out.good())
        {
            fmt::println(stderr, "Failed to write '{}'", argv[2]);
            return 1;
        }
    }

    return 0;
}
