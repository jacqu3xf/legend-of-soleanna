#pragma once

#include <api/Marathon.h>

// The game has HUD colours for Sonic, Shadow, Silver and the super forms. Everybody else gets their own here.
class HudColours
{
public:
    static void SetCharacter(const char* pName);
    static void BeginScene(uint32_t scene);
    static void EndScene();
    static void Apply(Chao::CSD::Vertex* pVertex);
};
