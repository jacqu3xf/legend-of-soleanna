#pragma once
// Applies the archive edits in a mod's .mlua patch script, following the rules of
// Sonic '06 Mod Manager. Executable patches are handled by xexpatch instead.
#include <functional>
#include <zlib.h>

inline Bytes Unpack(const Node& node)
{
    if (!node.uncompressedSize)
        return node.data;

    Bytes out(node.uncompressedSize);
    uLongf size = node.uncompressedSize;
    if (uncompress(out.data(), &size, node.data.data(), uLong(node.data.size())) != Z_OK || size != node.uncompressedSize)
        throw std::runtime_error("cannot decompress " + node.name);
    return out;
}

inline void Pack(Node& node, const Bytes& data)
{
    uLongf size = compressBound(uLong(data.size()));
    Bytes out(size);
    if (compress2(out.data(), &size, data.data(), uLong(data.size()), Z_BEST_COMPRESSION) != Z_OK)
        throw std::runtime_error("cannot compress " + node.name);
    out.resize(size);
    node.data = std::move(out);
    node.uncompressedSize = uint32_t(data.size());
}

// A .pkg file lists the models, motions, sounds and so on that belong to a character.
struct Package
{
    struct File { std::string name, path; };
    struct Type { std::string name; std::vector<File> files; };
    std::vector<Type> types;

    static constexpr uint32_t BASE = 0x20; // offsets are relative to the end of the header

    explicit Package(const Bytes& data)
    {
        auto text = [&](uint32_t offset)
        {
            std::string result;
            for (size_t i = size_t(BASE) + offset; i < data.size() && data[i]; i++)
                result += char(data[i]);
            return result;
        };

        const uint32_t count = Get32(data, BASE + 8), table = BASE + Get32(data, BASE + 12);
        for (uint32_t i = 0; i < count; i++)
        {
            Type type{ text(Get32(data, table + i * 12)) };
            const uint32_t files = BASE + Get32(data, table + i * 12 + 8);
            for (uint32_t j = 0; j < Get32(data, table + i * 12 + 4); j++)
                type.files.push_back({ text(Get32(data, files + j * 8)), text(Get32(data, files + j * 8 + 4)) });
            types.push_back(std::move(type));
        }
    }

    Bytes Save() const
    {
        uint32_t fileCount = 0;
        for (auto& type : types)
            fileCount += uint32_t(type.files.size());

        const uint32_t filesOffset = 16 + uint32_t(types.size()) * 12;
        Bytes body(filesOffset + fileCount * 8), names;
        std::vector<uint32_t> pointers;

        auto pointer = [&](uint32_t at, uint32_t value) { Put32(body, at, value); pointers.push_back(at); };
        auto text = [&](const std::string& value)
        {
            const uint32_t offset = uint32_t(body.size() + names.size());
            names.insert(names.end(), value.begin(), value.end());
            names.push_back(0);
            return offset;
        };

        Put32(body, 0, fileCount);
        pointer(4, filesOffset);
        Put32(body, 8, uint32_t(types.size()));
        pointer(12, 16);

        uint32_t files = filesOffset;
        for (uint32_t i = 0; i < types.size(); i++)
        {
            pointer(16 + i * 12, text(types[i].name));
            Put32(body, 16 + i * 12 + 4, uint32_t(types[i].files.size()));
            pointer(16 + i * 12 + 8, files);
            files += uint32_t(types[i].files.size()) * 8;
        }

        files = filesOffset;
        for (auto& type : types)
        {
            for (auto& file : type.files)
            {
                pointer(files, text(file.name));
                pointer(files + 4, text(file.path));
                files += 8;
            }
        }

        body.insert(body.end(), names.begin(), names.end());
        body.resize((body.size() + 3) & ~size_t(3));

        // The footer lists where the pointers are, as distances in words.
        Bytes footer;
        uint32_t last = 0;
        for (const uint32_t at : pointers)
        {
            const uint32_t distance = (at - last) / 4;
            if (distance >= 0x40)
                throw std::runtime_error("package pointers are too far apart");
            footer.push_back(uint8_t(0x40 | distance));
            last = at;
        }
        footer.push_back(0);
        footer.resize((footer.size() + 3) & ~size_t(3));

        Bytes out(BASE);
        Put32(out, 0, uint32_t(BASE + body.size() + footer.size()));
        Put32(out, 4, uint32_t(body.size()));
        Put32(out, 8, uint32_t(footer.size()));
        memcpy(out.data() + 0x16, "1BBINA", 6);
        out.insert(out.end(), body.begin(), body.end());
        out.insert(out.end(), footer.begin(), footer.end());
        return out;
    }

    // Changes an entry, or adds it if the package doesn't have it yet.
    bool Edit(const std::string& typeName, const std::string& name, const std::string& path)
    {
        bool changed = false;
        for (auto& type : types)
        {
            if (type.name != typeName)
                continue;

            bool found = false;
            for (auto& file : type.files)
            {
                if (file.name == name)
                {
                    changed |= file.path != path;
                    file.path = path;
                    found = true;
                }
            }

            if (!found)
            {
                type.files.push_back({ name, path });
                changed = true;
            }
        }
        return changed;
    }
};

struct ScriptLine
{
    std::string command;
    std::vector<std::string> arguments;
};

// Command("a"|0x10|"b"): arguments are separated by | and may contain quotes themselves.
inline ScriptLine ParseLine(std::string line)
{
    ScriptLine result;
    const auto open = line.find('('), close = line.rfind(')');
    if (line.starts_with("--") || open == std::string::npos || close == std::string::npos || close < open)
        return result;

    result.command = line.substr(0, open);
    line = line.substr(open + 1, close - open - 1);

    for (size_t start = 0; start <= line.size();)
    {
        const auto end = std::min(line.find('|', start), line.size());
        auto argument = line.substr(start, end - start);
        if (argument.size() >= 2 && argument.front() == '"' && argument.back() == '"')
            argument = argument.substr(1, argument.size() - 2);
        result.arguments.push_back(argument);
        start = end + 1;
    }
    return result;
}

// "core" is the console's own folder, which is "xenon" on the Xbox 360.
inline fs::path GamePath(std::string path)
{
    std::replace(path.begin(), path.end(), '\\', '/');
    if (path.starts_with("core/"))
        path = "xenon/" + path.substr(5);
    return path;
}

inline Node* FindPath(Node& root, const fs::path& path)
{
    Node* node = &root;
    for (auto part = path.begin(); part != path.end(); ++part)
    {
        const auto name = part->string();
        Node* next = std::next(part) == path.end() ? node->Find(name, false) : nullptr;
        if (!next)
            next = node->Find(name, true);
        if (!next)
            return nullptr;
        node = next;
    }
    return node;
}

inline void ApplyArchiveEdits(const fs::path& script, const std::function<fs::path(const fs::path&)>& currentFile, const fs::path& output)
{
    std::ifstream file(script);
    std::unique_ptr<Archive> archive;
    fs::path archivePath;
    std::vector<std::string> ignored;
    int number = 0;

    for (std::string text; std::getline(file, text);)
    {
        number++;
        while (!text.empty() && isspace((unsigned char)text.back()))
            text.pop_back();

        const auto line = ParseLine(text);
        const auto& args = line.arguments;
        auto fail = [&](const std::string& reason) { throw std::runtime_error(script.string() + " line " + std::to_string(number) + ": " + reason); };
        auto report = [&](const std::string& result) { printf("  edit     %s: %s\n", args[0].c_str(), result.c_str()); };

        if (line.command == "BeginBlock")
        {
            archivePath = GamePath(args[0]);
            archive = std::make_unique<Archive>(ReadFile(currentFile(archivePath)));
            continue;
        }
        if (line.command == "EndBlock")
        {
            if (archive)
                WriteFile(output / archivePath, archive->Save());
            archive.reset();
            continue;
        }
        if (line.command == "Ignore")
        {
            ignored = args;
            continue;
        }
        if (!archive || line.command.empty())
            continue;

        Node* node = FindPath(archive->root, GamePath(args[0]));
        if (!node)
        {
            report("not in the archive, skipped");
            continue;
        }

        if (line.command == "WriteByte" || line.command == "WriteBytes")
        {
            auto data = Unpack(*node);
            const size_t offset = std::stoul(args[1], nullptr, 16);
            std::string hex = args[2].starts_with("0x") ? args[2].substr(2) : args[2];
            hex.erase(std::remove(hex.begin(), hex.end(), ' '), hex.end());

            if (hex.size() % 2 || offset + hex.size() / 2 > data.size())
                fail("write is outside the file");
            for (size_t i = 0; i < hex.size() / 2; i++)
                data[offset + i] = uint8_t(std::stoul(hex.substr(i * 2, 2), nullptr, 16));

            Pack(*node, data);
            report(std::to_string(hex.size() / 2) + " bytes at " + args[1]);
        }
        else if (line.command == "StringReplace")
        {
            const auto data = Unpack(*node);
            std::string content(data.begin(), data.end());
            if (content.starts_with("\x1BLua"))
                fail("editing compiled scripts isn't supported");

            int count = 0;
            for (size_t at = 0; (at = content.find(args[1], at)) != std::string::npos; at += args[2].size(), count++)
                content.replace(at, args[1].size(), args[2]);

            Pack(*node, Bytes(content.begin(), content.end()));
            report(std::to_string(count) + " replacements");
        }
        else if (line.command == "PackageEdit")
        {
            int changed = 0, seen = 0;
            auto edit = [&](Node& target)
            {
                Package package(Unpack(target));
                seen++;
                if (package.Edit(args[1], args[2], args[3]))
                {
                    Pack(target, package.Save());
                    changed++;
                }
            };

            if (!node->isDirectory)
            {
                edit(*node);
            }
            else
            {
                for (auto& child : node->children)
                {
                    const bool skip = std::any_of(ignored.begin(), ignored.end(), [&](auto& word) { return child->name.find(word) != std::string::npos; });
                    if (!child->isDirectory && child->name.ends_with(".pkg") && !skip)
                        edit(*child);
                }
            }
            report(args[1] + "/" + args[2] + " in " + std::to_string(changed) + " of " + std::to_string(seen) + " packages");
        }
        else
        {
            fail("unsupported archive edit " + line.command);
        }
    }
}

// Rebuilds every package in an archive and checks that nothing is lost.
inline void TestPackages(const Node& node, int& same, int& equal, int& wrong)
{
    for (auto& child : node.children)
    {
        if (child->isDirectory)
        {
            TestPackages(*child, same, equal, wrong);
            continue;
        }
        if (!child->name.ends_with(".pkg"))
            continue;

        const auto original = Unpack(*child);
        const Package before(original);
        const auto rebuilt = before.Save();
        const Package after(rebuilt);
        bool matches = before.types.size() == after.types.size();

        for (size_t i = 0; matches && i < before.types.size(); i++)
        {
            matches = before.types[i].name == after.types[i].name && before.types[i].files.size() == after.types[i].files.size();
            for (size_t j = 0; matches && j < before.types[i].files.size(); j++)
                matches = before.types[i].files[j].name == after.types[i].files[j].name && before.types[i].files[j].path == after.types[i].files[j].path;
        }

        if (!matches) { wrong++; printf("  WRONG %s\n", child->name.c_str()); }
        else if (rebuilt == original) same++;
        else { equal++; printf("  same content, different bytes: %s (%zu -> %zu)\n", child->name.c_str(), original.size(), rebuilt.size()); }
    }
}
