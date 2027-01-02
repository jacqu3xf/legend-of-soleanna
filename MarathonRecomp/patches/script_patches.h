#pragma once

#include <string>

// Lets the program give the game scripts of its own, and run commands in the scripts of the current stage.
struct ScriptPatches
{
    // An unused mission that comes with Khronos. Levels from the debug menu start through it.
    static constexpr const char* MISSION = "scripts/mission/2000/xmission_2021.lua";

    static void SetMission(std::string text);

    // The character for the stages from the level select, such as "tails", or nothing to leave it to the stage.
    static void SetCharacter(std::string name);

    // The mission whose script was read last, such as "0001".
    static inline std::string s_lastMission{};

    // Runs a command in the scripts of the stage. False if there is no stage or the command failed.
    static bool Run(const std::string& command);

    // Tells the stage about the options that its scripts need.
    static void Update();
};
