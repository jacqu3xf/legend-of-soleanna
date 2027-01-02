#pragma once

struct MenuState
{
    // Whether the player is in a menu: before a stage, while the game is paused, or in one of our own.
    static bool IsOpen();
};
