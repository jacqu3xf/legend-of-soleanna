#pragma once

#include <api/Marathon.h>

class GameRoomPatches
{
public:
    static void OnCameraLoaded(Sonicteam::Camera::SonicCamera* pCamera);
    static void Update();
    static void Draw();

    // Takes over a text from the talk window. False if only the game can draw it.
    static bool SetSubtitle(Sonicteam::TextEntity* pText);
    static void AfterPlayerUpdate(Sonicteam::Player::Object* pPlayer);
};
