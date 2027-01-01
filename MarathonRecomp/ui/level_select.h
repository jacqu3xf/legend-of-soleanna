#pragma once

// A menu with every place where the game can start, opened with F6 or from the debug menu.
class LevelSelect
{
public:
    static inline bool s_isVisible{};

    // A stage was started from here. Until a save is loaded again, nothing gets saved.
    static inline bool s_isSession{};

    static void Update(uint32_t held);
    static void Draw();
    static void Open();
    static void Close();

    static bool IsSceneRunning();
    static bool CanRestart();
    static void Restart();
    static void GoToTitle();

    // The game must not react to the buttons that are used here.
    static bool IsBlockingInput();
};
