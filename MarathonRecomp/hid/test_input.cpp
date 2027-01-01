#include "test_input.h"
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <vector>

namespace
{
    struct Step
    {
        double start{}, length{};
        uint16_t buttons{};
        bool leftTrigger{}, rightTrigger{};
        float x{}, y{};
    };

    std::vector<Step> LoadSteps()
    {
        static const std::unordered_map<std::string, uint16_t> s_buttons =
        {
            { "A", XAMINPUT_GAMEPAD_A }, { "B", XAMINPUT_GAMEPAD_B }, { "X", XAMINPUT_GAMEPAD_X }, { "Y", XAMINPUT_GAMEPAD_Y },
            { "START", XAMINPUT_GAMEPAD_START }, { "BACK", XAMINPUT_GAMEPAD_BACK },
            { "UP", XAMINPUT_GAMEPAD_DPAD_UP }, { "DOWN", XAMINPUT_GAMEPAD_DPAD_DOWN },
            { "LEFT", XAMINPUT_GAMEPAD_DPAD_LEFT }, { "RIGHT", XAMINPUT_GAMEPAD_DPAD_RIGHT },
            { "LS", XAMINPUT_GAMEPAD_LEFT_THUMB }, { "RS", XAMINPUT_GAMEPAD_RIGHT_THUMB }, { "LB", XAMINPUT_GAMEPAD_LEFT_SHOULDER }, { "RB", XAMINPUT_GAMEPAD_RIGHT_SHOULDER }
        };

        std::vector<Step> steps;
        const char* path = std::getenv("SOLEANNA_TEST_INPUT");
        std::ifstream file(path ? path : "");

        for (std::string line; std::getline(file, line);)
        {
            std::istringstream words(line);
            std::string buttons;
            Step step;

            if (!(words >> step.start >> step.length >> buttons))
                continue;

            words >> step.x >> step.y;

            std::istringstream names(buttons);
            for (std::string name; std::getline(names, name, '+');)
            {
                step.leftTrigger |= name == "LT";
                step.rightTrigger |= name == "RT";
                if (const auto button = s_buttons.find(name); button != s_buttons.end())
                    step.buttons |= button->second;
            }

            steps.push_back(step);
        }

        return steps;
    }
}

bool HID::ApplyTestInput(XAMINPUT_STATE& state)
{
    static const auto s_steps = LoadSteps();
    static const auto s_begin = std::chrono::steady_clock::now();

    if (s_steps.empty())
        return false;

    const double time = std::chrono::duration<double>(std::chrono::steady_clock::now() - s_begin).count();
    state.Gamepad = {};

    for (const auto& step : s_steps)
    {
        if (time < step.start || time >= step.start + step.length)
            continue;

        state.Gamepad.wButtons |= step.buttons;
        if (step.leftTrigger)
            state.Gamepad.bLeftTrigger = 255;
        if (step.rightTrigger)
            state.Gamepad.bRightTrigger = 255;
        if (step.x || step.y)
        {
            state.Gamepad.sThumbLX = int16_t(step.x * 32767);
            state.Gamepad.sThumbLY = int16_t(step.y * 32767);
        }
    }

    return true;
}
