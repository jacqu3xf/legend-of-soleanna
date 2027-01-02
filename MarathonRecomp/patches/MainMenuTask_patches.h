#pragma once

#include <api/Marathon.h>
#include <patches/hook_event.h>

class MainMenuTaskPatches
{
public:
    static inline bool s_hideButtonWindow{};
    // The pages between the groups and their episodes move faster, like those of the trials.
    static inline bool s_isHurrying{};
    static inline float s_cursorOffsetY{};
    static inline Sonicteam::MainMenuTask::MainMenuState s_state{};
    static void ReturnFromGameRoom(Sonicteam::MainMenuTask* pMainMenuTask);

    static inline std::vector<IContextHookEvent<Sonicteam::MainMenuTask>*> s_events{};
};
