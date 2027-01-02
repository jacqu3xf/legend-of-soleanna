#include "hud_colours.h"
#include <patches/csd_modifier_manager.h>
#include <os/logger.h>
#include <xxHashMap.h>

struct HudColour
{
    std::string_view Name;
    uint8_t R, G, B;
};

static constexpr HudColour COLOURS[] =
{
    { "tails", 255, 190, 50 },
    { "knuckles", 255, 74, 48 },
    { "amy", 255, 150, 196 },
    { "rouge", 224, 64, 160 },
    { "omega", 255, 122, 30 },
    { "blaze", 168, 118, 255 }
};

static const HudColour* g_pColour{};
static std::string g_name{};
static bool g_isActive{};

void HudColours::SetCharacter(const char* pName)
{
    // A rival counts as a player without a name.
    if (!*pName || g_name == pName)
        return;

    g_name = pName;
    g_pColour = nullptr;

    for (const auto& colour : COLOURS)
    {
        if (g_name.starts_with(colour.Name))
            g_pColour = &colour;
    }

    LOGFN("[HUD] Colours of {}", g_name);
}

void HudColours::BeginScene(uint32_t scene)
{
    static const std::array<uint64_t, 11> s_scenes =
    {
        HashStr("sprite/maindisplay/score"),
        HashStr("sprite/maindisplay/time"),
        HashStr("sprite/maindisplay/ring"),
        HashStr("sprite/maindisplay/life"),
        HashStr("sprite/maindisplay/life_ber_anime"),
        HashStr("sprite/maindisplay/item"),
        HashStr("sprite/maindisplay/item_ber_anime"),
        HashStr("sprite/maindisplay/power"),
        HashStr("sprite/maindisplay/power_a"),
        HashStr("sprite/maindisplay/combo_bar"),
        HashStr("sprite/towndisplay/ring")
    };

    g_isActive = g_pColour && std::find(s_scenes.begin(), s_scenes.end(), CsdModifierManager::FindNodeHash(scene)) != s_scenes.end();
}

void HudColours::EndScene()
{
    g_isActive = false;
}

void HudColours::Apply(Chao::CSD::Vertex* pVertex)
{
    if (!g_isActive)
        return;

    const auto r = pVertex->Color.R();
    const auto g = pVertex->Color.G();
    const auto b = pVertex->Color.B();

    // Numbers and icons are white. Only the bars have a colour.
    if (r == 255 && g == 255 && b == 255)
        return;

    const auto brightness = std::max({ r, g, b });

    pVertex->Color.R(uint8_t(g_pColour->R * brightness / 255));
    pVertex->Color.G(uint8_t(g_pColour->G * brightness / 255));
    pVertex->Color.B(uint8_t(g_pColour->B * brightness / 255));
}
