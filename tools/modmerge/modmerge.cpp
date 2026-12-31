// Merges Sonic '06 Mod Manager mods into a folder laid out like the game's.
//
//   modmerge <game folder> <output folder> <mod folder>...
//
// Mods are applied in order. Archives are merged file by file unless mod.ini lists them
// under Read-only, in which case the mod's archive replaces everything before it.
// The game folder is only read.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using Bytes = std::vector<uint8_t>;

static std::string Lower(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return char(tolower(c)); });
    return text;
}

static Bytes ReadFile(const fs::path& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw std::runtime_error("cannot read " + path.string());
    return Bytes(std::istreambuf_iterator<char>(file), {});
}

static void WriteFile(const fs::path& path, const Bytes& data)
{
    fs::create_directories(path.parent_path());
    std::ofstream file(path, std::ios::binary);
    file.write((const char*)data.data(), data.size());
    if (!file.good())
        throw std::runtime_error("cannot write " + path.string());
}

static uint32_t Get32(const Bytes& data, size_t offset)
{
    if (offset + 4 > data.size())
        throw std::runtime_error("archive is cut off");
    return data[offset] << 24 | data[offset + 1] << 16 | data[offset + 2] << 8 | data[offset + 3];
}

static void Put32(Bytes& data, size_t offset, uint32_t value)
{
    for (int i = 0; i < 4; i++)
        data[offset + i] = uint8_t(value >> (24 - i * 8));
}

struct Node
{
    std::string name;
    bool isDirectory{};
    Bytes data;                  // as stored, usually compressed
    uint32_t uncompressedSize{}; // 0 if stored uncompressed
    std::vector<std::unique_ptr<Node>> children;

    Node* Find(const std::string& child, bool directory)
    {
        for (auto& node : children)
        {
            if (node->isDirectory == directory && Lower(node->name) == Lower(child))
                return node.get();
        }
        return nullptr;
    }
};

struct Archive
{
    Bytes unknown; // 16 header bytes the game ignores
    Node root;

    explicit Archive(const Bytes& file)
    {
        if (Get32(file, 0) != 0x55AA382D)
            throw std::runtime_error("not a Sonic '06 archive");

        const uint32_t table = Get32(file, 4);
        const uint32_t count = Get32(file, table + 8);
        const size_t names = table + size_t(count) * 16;

        if (names > file.size())
            throw std::runtime_error("archive is cut off");

        unknown.assign(file.begin() + 16, file.begin() + 32);
        root.isDirectory = true;

        uint32_t index = 1;
        Read(file, table, names, index, count, root);
    }

    static void Read(const Bytes& file, uint32_t table, size_t names, uint32_t& index, uint32_t end, Node& parent)
    {
        while (index < end)
        {
            const size_t entry = table + size_t(index) * 16;
            const uint32_t flags = Get32(file, entry), offset = Get32(file, entry + 4), length = Get32(file, entry + 8);
            auto node = std::make_unique<Node>();

            for (size_t i = names + (flags & 0xFFFFFF); i < file.size() && file[i]; i++)
                node->name += char(file[i]);

            index++;

            if (flags >> 24)
            {
                if (length < index || length > end)
                    throw std::runtime_error("archive has a broken folder: " + node->name);
                node->isDirectory = true;
                Read(file, table, names, index, length, *node);
            }
            else
            {
                if (size_t(offset) + length > file.size())
                    throw std::runtime_error("archive is cut off at " + node->name);
                node->data.assign(file.begin() + offset, file.begin() + offset + length);
                node->uncompressedSize = Get32(file, entry + 12);
            }

            parent.children.push_back(std::move(node));
        }
    }

    Bytes Save() const
    {
        struct Row { const Node* node; uint32_t parent, name, end; };
        std::vector<Row> rows{ { &root, 0, 0, 0 } };
        std::string names(1, '\0');

        auto add = [&](auto& self, const Node& directory, uint32_t parent) -> void
        {
            for (auto& child : directory.children)
            {
                const uint32_t index = uint32_t(rows.size());
                rows.push_back({ child.get(), parent, uint32_t(names.size()), 0 });
                names += child->name + '\0';
                if (child->isDirectory)
                {
                    self(self, *child, index);
                    rows[index].end = uint32_t(rows.size());
                }
            }
        };
        add(add, root, 0);
        rows[0].end = uint32_t(rows.size());

        const uint32_t tableSize = uint32_t(rows.size() * 16 + names.size());
        const uint32_t dataOffset = (0x20 + tableSize + 31) & ~31;
        Bytes out(dataOffset);
        Put32(out, 0, 0x55AA382D);
        Put32(out, 4, 0x20);
        Put32(out, 8, tableSize);
        Put32(out, 12, dataOffset);
        std::copy(unknown.begin(), unknown.end(), out.begin() + 16);

        for (size_t i = 0; i < rows.size(); i++)
        {
            const auto& row = rows[i];
            const size_t entry = 0x20 + i * 16;
            Put32(out, entry, (row.node->isDirectory ? 0x01000000 : 0) | row.name);

            if (row.node->isDirectory)
            {
                Put32(out, entry + 4, row.parent);
                Put32(out, entry + 8, row.end);
                continue;
            }

            out.resize((out.size() + 31) & ~size_t(31));
            Put32(out, entry + 4, uint32_t(out.size()));
            Put32(out, entry + 8, uint32_t(row.node->data.size()));
            Put32(out, entry + 12, row.node->uncompressedSize);
            out.insert(out.end(), row.node->data.begin(), row.node->data.end());
        }

        std::copy(names.begin(), names.end(), out.begin() + 0x20 + rows.size() * 16);
        return out;
    }

    static void Merge(Node& target, Node& source, uint32_t& replaced, uint32_t& added)
    {
        for (auto& child : source.children)
        {
            auto existing = target.Find(child->name, child->isDirectory);

            if (child->isDirectory && existing)
            {
                Merge(*existing, *child, replaced, added);
            }
            else if (existing)
            {
                existing->data = std::move(child->data);
                existing->uncompressedSize = child->uncompressedSize;
                replaced++;
            }
            else
            {
                added += child->isDirectory ? CountFiles(*child) : 1;
                target.children.push_back(std::move(child));
            }
        }
    }

    static uint32_t CountFiles(const Node& node)
    {
        uint32_t count = 0;
        for (auto& child : node.children)
            count += child->isDirectory ? CountFiles(*child) : 1;
        return count;
    }
};

#include "archive_edits.h"

struct ModSettings
{
    bool merge{};
    std::set<std::string> readOnly, custom;

    explicit ModSettings(const fs::path& path)
    {
        std::ifstream file(path);
        if (!file)
            throw std::runtime_error("cannot read " + path.string());

        for (std::string line; std::getline(file, line);)
        {
            const auto equals = line.find('=');
            if (equals == std::string::npos)
                continue;

            const auto key = Lower(line.substr(0, equals));
            const auto first = line.find('"', equals), last = line.rfind('"');
            const auto value = first != std::string::npos && last > first ? Lower(line.substr(first + 1, last - first - 1)) : "";

            if (key == "merge")
                merge = value == "true";

            if (key == "read-only" || key == "custom")
            {
                auto& names = key == "custom" ? custom : readOnly;
                for (size_t start = 0; start < value.size();)
                {
                    const auto comma = std::min(value.find(',', start), value.size());
                    names.insert(value.substr(start, comma - start));
                    start = comma + 1;
                }
            }
        }
    }
};

// The game opens only the archives listed in archive.pkg, so the ones that mods add have to be listed too.
static void ListNewArchives(const fs::path& game, const fs::path& output, std::set<fs::path>& written, const std::set<fs::path>& archives)
{
    const fs::path relative = "xenon/archives/system.arc";
    Archive system(ReadFile(written.contains(output / relative) ? output / relative : game / relative));

    Node* node = FindPath(system.root, "xenon/archive.pkg");
    if (!node)
        throw std::runtime_error("system.arc has no archive.pkg");

    Package package(Unpack(*node));
    const Package original = package;
    for (const auto& archive : archives)
    {
        // Each platform folder has its own list: use the one that has the other archives of this folder.
        const Package::Type* list = nullptr;
        for (const auto& type : original.types)
        {
            const auto isHere = [&](const Package::File& file) { return fs::exists(game / *archive.begin() / file.path); };
            if (!type.files.empty() && std::all_of(type.files.begin(), type.files.end(), isHere) && (!list || type.files.size() > list->files.size()))
                list = &type;
        }

        if (!list)
            throw std::runtime_error("no list for " + archive.generic_string());

        package.Edit(list->name, archive.stem().string(), "archives/" + archive.filename().string());
        printf("  listed   %s (%s)\n", archive.generic_string().c_str(), list->name.c_str());
    }

    Pack(*node, package.Save());
    WriteFile(output / relative, system.Save());
    written.insert(output / relative);
}

int main(int argc, char* argv[])
{
    if (argc == 3 && std::string(argv[1]) == "--test-packages")
    {
        int same = 0, equal = 0, wrong = 0;
        TestPackages(Archive(ReadFile(argv[2])).root, same, equal, wrong);
        printf("packages: %d identical, %d same content, %d wrong\n", same, equal, wrong);
        return wrong != 0;
    }

    if (argc == 5 && std::string(argv[1]) == "--add-file")
    {
        // modmerge --add-file <archive> <path in archive> <file>: adds or replaces one file.
        try
        {
            Archive archive(ReadFile(argv[2]));
            Node* node = &archive.root;
            const fs::path path(argv[3]);

            for (const auto& part : path)
            {
                const bool isDirectory = part != path.filename();
                Node* next = node->Find(part.string(), isDirectory);
                if (!next)
                {
                    node->children.push_back(std::make_unique<Node>());
                    next = node->children.back().get();
                    next->name = part.string();
                    next->isDirectory = isDirectory;
                }
                node = next;
            }

            Pack(*node, ReadFile(argv[4]));
            WriteFile(argv[2], archive.Save());
            return 0;
        }
        catch (const std::exception& error)
        {
            fprintf(stderr, "modmerge: %s\n", error.what());
            return 1;
        }
    }

    if (argc < 4)
    {
        fprintf(stderr, "Usage: modmerge <game folder> <output folder> <mod folder>...\n");
        return 2;
    }

    try
    {
        const fs::path game = argv[1], output = argv[2];
        std::set<fs::path> written, newArchives;

        for (int i = 3; i < argc; i++)
        {
            const fs::path mod = argv[i];
            const ModSettings settings(mod / "mod.ini");
            uint32_t copied = 0;
            printf("%s\n", mod.filename().string().c_str());

            for (const char* platform : { "xenon", "win32" })
            {
                if (!fs::is_directory(mod / platform))
                    continue;

                for (const auto& entry : fs::recursive_directory_iterator(mod / platform))
                {
                    if (!entry.is_regular_file())
                        continue;

                    const auto relative = fs::relative(entry.path(), mod);
                    const auto target = output / relative;
                    const auto name = Lower(entry.path().filename().string());
                    // Files from an earlier run don't count: always start from the game's version.
                    const auto base = written.contains(target) ? target : game / relative;

                    if (settings.merge && name.ends_with(".arc") && !settings.readOnly.contains(name) && fs::exists(base))
                    {
                        Archive merged(ReadFile(base)), source(ReadFile(entry.path()));
                        uint32_t replaced = 0, added = 0;
                        Archive::Merge(merged.root, source.root, replaced, added);
                        WriteFile(target, merged.Save());
                        printf("  merged   %-45s %5u replaced %5u added\n", relative.generic_string().c_str(), replaced, added);
                    }
                    else
                    {
                        WriteFile(target, ReadFile(entry.path()));
                        if (name.ends_with(".arc"))
                            printf("  %s %s\n", fs::exists(base) ? "replaced" : "new     ", relative.generic_string().c_str());
                        else
                            copied++;
                    }

                    written.insert(target);
                    if (name.ends_with(".arc") && settings.custom.contains(name) && !fs::exists(game / relative))
                        newArchives.insert(relative);
                }
            }

            if (copied)
                printf("  copied   %u other files\n", copied);
        }

        if (!newArchives.empty())
            ListNewArchives(game, output, written, newArchives);

        // Edits come last, so they see the result of every mod.
        for (int i = 3; i < argc; i++)
        {
            for (const auto& entry : fs::directory_iterator(argv[i]))
            {
                if (Lower(entry.path().extension().string()) != ".mlua")
                    continue;

                printf("%s edits\n", fs::path(argv[i]).filename().string().c_str());
                ApplyArchiveEdits(entry.path(), [&](const fs::path& path) { return written.contains((output / path).make_preferred()) || written.contains(output / path) ? output / path : game / path; }, output);
            }
        }
    }
    catch (const std::exception& error)
    {
        fprintf(stderr, "modmerge: %s\n", error.what());
        return 1;
    }

    return 0;
}
