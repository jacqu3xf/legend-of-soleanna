#pragma once

#include <api/Marathon.h>

struct PartnerSwap
{
    // The pose in front of the camera is only for changes that belong to the stage.
    static bool IsRecent();

    static void Update(Sonicteam::Player::Object* pPlayer, const Sonicteam::SoX::Input::PadState& rPadState);
};
