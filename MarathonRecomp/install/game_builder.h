#pragma once

// Makes the finished game out of the game's files and the mods, with the tools in the "data" folder.
// The work itself is done by a program of its own (see the "installer" folder).
struct GameBuilder
{
    struct Mod { const char* Key; const char* Name; const char* Link; };

    static constexpr Mod Mods[] =
    {
        { "khronos", "Khronos", "https://gamebanana.com/mods/616041" },
        { "resources", "Khronos Resources", "https://gamebanana.com/mods/616041" },
        { "physics", "Physics Overhaul", "https://gamebanana.com/mods/616044" },
        { "companion", "Physics Companion", "https://gamebanana.com/mods/616042" },
        { "solaris", "Legacy of Solaris", "https://github.com/lost-legacy-team/LoS-Mod_Files_X" }
    };

    using Sources = std::map<std::string, std::filesystem::path>;

    // Whether this program has the game code it needs.
    static bool IsGameReady(const std::filesystem::path& home);
    static void FindMods(const std::vector<std::filesystem::path>& places, Sources& found);

    // The callback gets the progress from 0 to 1 and stops everything by returning false.
    static bool Build(const std::filesystem::path& home, const Sources& sources, const std::function<bool(float)>& progress, std::string& error);
};
