#include "menu_state.h"
#include <api/Marathon.h>
#include <ui/achievement_menu.h>
#include <ui/debug_menu.h>
#include <ui/message_window.h>
#include <ui/options_menu.h>
#include <ui/save_menu.h>
#include <app.h>

bool MenuState::IsOpen()
{
    if (OptionsMenu::s_isVisible || SaveMenu::s_isVisible || MessageWindow::s_isVisible || AchievementMenu::s_isVisible || DebugMenu::s_isVisible)
        return true;

    const auto pApp = AppMarathonRecomp::GetInstance();

    if (!pApp || !pApp->m_pDoc || !pApp->GetGame())
        return true;

    return (pApp->m_pDoc->m_UpdateFlags.get() & Sonicteam::DocMarathonImp::UpdateFlags_Pause) != 0;
}
