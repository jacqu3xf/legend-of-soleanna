#pragma once

#include <api/Marathon.h>
#include <hid/hid.h>
#include <string>

// What the debug menu does to a stage: other cameras, more enemies and partners, other models and animations.
struct Playground
{
    enum View
    {
        View_Normal,
        View_Free,
        View_FirstPerson,
        View_TopDown,
        View_Side,
        View_FixedSpot,
        View_Count
    };

    static constexpr const char* VIEWS[] = { "Normal", "Free", "First Person", "Top Down", "Side", "Fixed Spot" };

    static inline int s_view{};
    static inline int s_fov{ 100 };
    static inline int s_distance{ 100 };
    static inline bool s_areEnemiesFrozen{};
    static inline bool s_isNoClip{};

    static constexpr int MAX_PARTNERS = 2;

    // Everything here returns an empty text if it worked, or what to tell the player.
    static std::string SpawnEnemy(const char* pType, int number, const char* pScript, int count);
    static std::string SpawnObject(const char* pType, const char* pValues);
    static std::string SpawnPartner(const std::string& character);
    static std::string RemovePartners();
    static std::string ClearSpawned();

    // The character that the player chose stays for the rest of the stage.
    static std::string SwapModel(const std::string& model, bool isSuper);
    static const std::string& GetModel();
    static std::string GetScript();

    // The character whose files this model borrows, or nothing.
    static std::string GetLender();
    static bool RedirectFile(std::string& name, std::string& file);
    static void ForgetModel();

    static std::string PlayAnimation(const std::string& name);
    static void StopAnimation();
    static std::string ResetAnimation();

    static void FilterInput(XAMINPUT_GAMEPAD& pad);
    static void Update(Sonicteam::Player::Object* pPlayer, double deltaTime);
    static void AfterPlayerUpdate(Sonicteam::Player::Object* pPlayer);
    static void AfterPartnerUpdate(Sonicteam::Player::Object* pPartner, double deltaTime);

    // One of the people of the town, or Elise. They have no colours and no picture of their own.
    static bool IsGuest(Sonicteam::Player::Object* pPlayer);
    static void Reset();
};
