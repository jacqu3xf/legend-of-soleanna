#pragma once

#include <api/Marathon.h>

// Sorts the episodes of the single player menu into the main story, the side story and extras.
class EpisodeGroups
{
public:
    enum Group
    {
        Group_None = -1,
        Group_Main,
        Group_Side,
        Group_Extras,
        Group_Count,
        Group_ActTrial,
        Group_TownTrial
    };

    // The page with the three groups takes the place of the trial select.
    static inline bool s_isPage{};
    static inline int s_group{ Group_None };
    static inline int s_index{};

    // The place of the face in the sheet with the life icons, for episodes where the game has none.
    static inline int s_face{ -1 };

    static const char* GetName(int group);
    static int GetFace(int episode);
    static const char* GetDescription(int group);

    // What's under an episode, and whether it can be started.
    static std::string GetEpisodeDescription(int episode);
    static bool IsUnlocked(int episode);
    static std::string GetLockedText(int episode);
    static bool IsMainStory(int episode);

    // Tells once what a finished story has opened. Empty if there is nothing new.
    static std::string TakeNews();

    // Gives the episodes that share a file of texts their own names.
    static void NameEpisodes();

    static void Filter(std::vector<uint32_t>& episodes, size_t capacity);
};
