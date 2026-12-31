#pragma once
#include "hid.h"

namespace HID
{
    // Plays controller input from the script named in SOLEANNA_TEST_INPUT, for automated tests.
    // Each line is "<start seconds> <length seconds> <buttons joined by +, or -> [left stick x] [left stick y]".
    bool ApplyTestInput(XAMINPUT_STATE& state);
}
