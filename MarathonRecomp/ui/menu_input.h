#pragma once

#include <hid/hid.h>

// The buttons of our own menus, from any controller or the keyboard.
class MenuInput
{
public:
    enum Press : uint32_t
    {
        Up = 1,
        Down = 2,
        Left = 4,
        Right = 8,
        Go = 16,
        Back = 32,
        Sticks = 64
    };

    static uint32_t GetHeld(bool useStick, bool useKeyboard)
    {
        uint32_t held{};

        for (uint32_t i = 0; i < 4; i++)
        {
            XAMINPUT_STATE state{};

            if (!HID::GetState(i, &state))
                continue;

            const uint32_t buttons = state.Gamepad.wButtons;
            const int x = useStick ? int(state.Gamepad.sThumbLX) : 0;
            const int y = useStick ? int(state.Gamepad.sThumbLY) : 0;

            if ((buttons & XAMINPUT_GAMEPAD_DPAD_UP) || y > 16000) held |= Up;
            if ((buttons & XAMINPUT_GAMEPAD_DPAD_DOWN) || y < -16000) held |= Down;
            if ((buttons & XAMINPUT_GAMEPAD_DPAD_LEFT) || x < -16000) held |= Left;
            if ((buttons & XAMINPUT_GAMEPAD_DPAD_RIGHT) || x > 16000) held |= Right;
            if (buttons & XAMINPUT_GAMEPAD_A) held |= Go;
            if (buttons & XAMINPUT_GAMEPAD_B) held |= Back;
            if ((buttons & XAMINPUT_GAMEPAD_LEFT_THUMB) && (buttons & XAMINPUT_GAMEPAD_RIGHT_THUMB)) held |= Sticks;
        }

        // A key can also stand for a button. Then both count as one press.
        if (useKeyboard)
        {
            const auto pKeys = SDL_GetKeyboardState(nullptr);

            if (pKeys[SDL_SCANCODE_UP]) held |= Up;
            if (pKeys[SDL_SCANCODE_DOWN]) held |= Down;
            if (pKeys[SDL_SCANCODE_LEFT]) held |= Left;
            if (pKeys[SDL_SCANCODE_RIGHT]) held |= Right;
            if (pKeys[SDL_SCANCODE_RETURN]) held |= Go;
            if (pKeys[SDL_SCANCODE_ESCAPE] || pKeys[SDL_SCANCODE_BACKSPACE]) held |= Back;
        }

        return held;
    }

    // What was pressed just now. Holding a direction repeats it.
    uint32_t Update(uint32_t held, double time)
    {
        auto pressed = held & ~m_held;

        if (held != m_held)
        {
            m_since = time;
        }
        else if (time - m_since > 0.35 && time - m_last > 0.07)
        {
            pressed |= held & (Up | Down);
            m_last = time;
        }

        m_held = held;

        return pressed;
    }

private:
    uint32_t m_held{};
    double m_since{};
    double m_last{};
};
