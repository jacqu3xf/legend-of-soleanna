#pragma once

#include <ui/common_menu.h>

// Chooses one of the saves on the title screen, for a new game or to go on with one.
class SaveMenu
{
public:
    enum class Result
    {
        Waiting,
        Chosen,
        Cancelled
    };

    static constexpr int SLOTS = 4;

    static inline CommonMenu s_commonMenu{};
    static inline bool s_isVisible{};

    static bool HasSaves();

    // Besides the chosen one.
    static bool HasOtherSaves();
    static void Open(bool isNewGame);

    // Call this every frame until there is a result. The chosen save is the one that the game uses then.
    static Result Update();
    static void Draw();
};
