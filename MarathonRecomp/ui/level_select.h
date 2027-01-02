#pragma once

#include <string>
#include <vector>

// Starts any place of the game without the story. The menu for it is part of the debug menu.
class LevelSelect
{
public:
    struct Section { char Letter; const char* pName; };
    struct Stage { const char* pKey; const char* pName; std::vector<Section> Sections; };
    struct Boss { const char* pOwner; const char* pName; const char* pArea; const char* pMission; };
    struct Mission { const char* pFolder; const char* pArea; const char* pTitle; };

    static constexpr const char* CHARACTERS[] = { "Sonic", "Shadow", "Silver", "Tails", "Knuckles", "Amy", "Rouge", "Omega", "Blaze" };
    static constexpr const char* MODES[] = { "Main Story", "Hard Mode", "Super Hard Mode" };

    // A stage was started from here. Until a save is loaded again, nothing gets saved.
    static inline bool s_isSession{};

    static const std::vector<Stage>& GetStages();
    static const std::vector<Boss>& GetBosses();
    static std::vector<Mission> GetMissions(const char* pCharacter);

    static void StartSection(const std::string& stage, char letter, const std::string& character, int mode);
    static void StartTown(char letter, const std::string& character);
    static void StartBoss(const Boss& rBoss);
    static void StartMission(const Mission& rMission);

    static void Update();
    static bool GetStart(float& x, float& y, float& z);

    static bool IsSceneRunning();
    static bool CanRestart();
    static void Restart();
    static void GoToTitle();
};
