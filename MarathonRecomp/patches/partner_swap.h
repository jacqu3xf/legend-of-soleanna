#pragma once

#include <api/Marathon.h>

struct PartnerSwap
{
    // The pose in front of the camera is only for changes that belong to the stage.
    static bool IsRecent();

    // Whether the partners run after the player or wait where they are.
    // Partners from the debug menu come close to the player, which the game would take for a change of characters.
    static void KeepApart(Sonicteam::Player::Object* pPartner);
    static bool IsKeptApart(Sonicteam::Player::Object* pPartner);
    static void ForgetKeptApart();

    static void SetFollowing(bool isFollowing);

    static void Update(Sonicteam::Player::Object* pPlayer, const Sonicteam::SoX::Input::PadState& rPadState);
};
