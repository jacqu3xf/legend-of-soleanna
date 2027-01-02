#pragma once

#include <api/Marathon.h>
#include <hid/hid.h>

// A small menu at the side of the screen with cheats that work while the game goes on, opened with F5 or by pressing both sticks.
class DebugMenu
{
public:
    static inline bool s_isVisible{};

    static void Update();
    static void Draw();

    // The buttons that move through the menu are not for the game.
    static void FilterInput(XAMINPUT_GAMEPAD& pad);

    static void BeforePlayerUpdate(Sonicteam::Player::Object* pPlayer, const Sonicteam::SoX::Input::PadState& rPadState, double deltaTime);
    static void AfterPlayerUpdate(Sonicteam::Player::Object* pPlayer);

    static bool IsNoClip();

    // Cheats are only for now, so the settings file gets the values from before.
    static void SwapTemporarySettings();
};
