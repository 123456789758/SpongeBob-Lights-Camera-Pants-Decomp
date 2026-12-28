// The file name is made up (the original's isn't known).
// The level screen: the level with the HUD, effects, pause menu and tally over it, and which of
// them run and draw in each state. The names are made up.
#include "game/system/SBGameScreen.h"
#include "game/ui/SBScreenFxModule.h"
#include "game/ui/SBHUDisplayModule.h"
#include "game/menus/SBLoadingModule.h"
#include "game/menus/SBInGamePauseModule.h"
#include "game/menus/SBTallyModule.h"
#include "game/menus/SBFSMDisplayModule.h"
#include "game/system/SBLevel.h"
#include "game/system/SBGame.h"
#include "game/system/GameMain.h"
#include "game/system/SBGameGroup.h"
#include "game/UnlockIds.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Input.h"
#include "engine/sound/SoundManager.h"
#include "engine/world/World.h"
#include "engine/input/Gamepad.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The mini-game picked, and whether scripts are paused
extern int g_loadingScreenId;
extern bool g_scriptsPaused;

// 0x800D3630
SBGameScreen::SBGameScreen(SBHUDisplayModule* a_hud) {
    m_hud = a_hud;
    m_pauseMenu = 0;
    m_tally = 0;
    m_isLevelHidden = false;
    m_wasGivenHud = a_hud != 0;
}

// 0x800D369C
SBGameScreen::~SBGameScreen() {
}

// 0x800D36FC
void SBGameScreen::CreateModules() {
    LevelScreenBase::CreateModules();
    if (m_hud == 0) {
        m_hud = new SBHUDisplayModule;
        AddModule(m_hud, String("HUD"));
    }
    m_screenFx = new SBScreenFxModule;
    AddModule(m_screenFx, String("ScreenFx"));
    if (m_hud != 0) {
        if (g_loadingScreenId >= 0) {
            if (GetMiniGame(g_loadingScreenId)->m_hasTally != 0) {
                m_tally = new SBTallyModule;
                m_tally->m_hud = m_hud;
                AddModule(m_tally, String("Tally"));
            }
        }
        m_pauseMenu = new SBInGamePauseModule;
        m_pauseMenu->m_hud = m_hud;
        AddModule(m_pauseMenu, String("InGamePause"));
    }
}

// 0x800D38A4
// Moves a HUD it was given, then the effects, to the end of the module list
bool SBGameScreen::Start() {
    bool isStarted = LevelScreenBase::Start();
    if (m_wasGivenHud) {
        AddModule(m_hud, String("HUD"));
        RemoveModule(m_screenFx);
        AddModule(m_screenFx, String("ScreenFx"));
    }
    return isStarted;
}

// 0x800D3958
bool SBGameScreen::Stop() {
    LevelScreenBase::Stop();
    if (m_tally != 0) {
        delete m_tally;
        m_tally = 0;
    }
    if (m_hud != 0) {
        delete m_hud;
        m_hud = 0;
    }
    if (m_screenFx != 0) {
        delete m_screenFx;
        m_screenFx = 0;
    }
    if (m_pauseMenu != 0) {
        delete m_pauseMenu;
        m_pauseMenu = 0;
    }
    return true;
}

// 0x800D3A38
// Replaces the HUD, remaking the tally and pause menu
void SBGameScreen::SetHUD(Module* a_hud) {
    if (m_hud != 0) {
        delete m_hud;
        m_hud = 0;
    }
    if (a_hud != 0) {
        m_hud = static_cast<SBHUDisplayModule*>(a_hud);
        AddModule(m_hud, String("HUD"));
        if (m_tally != 0) {
            delete m_tally;
            m_tally = 0;
        }
        m_tally = new SBTallyModule;
        m_tally->m_hud = m_hud;
        AddModule(m_tally, String("Tally"));
        m_tally->Start();
        RemoveModule(m_screenFx);
        AddModule(m_screenFx, String("ScreenFx"));
        if (m_pauseMenu != 0) {
            delete m_pauseMenu;
            m_pauseMenu = 0;
        }
        m_pauseMenu = new SBInGamePauseModule;
        m_pauseMenu->m_hud = m_hud;
        AddModule(m_pauseMenu, String("InGamePause"));
        m_pauseMenu->Start();
    }
}

// The pad of the picked profile's player
static inline int GetPlayerPad(int a_index) {
    return g_gameData->GetProfile()->GetPlayer(a_index)->m_padIndex;
}

// 0x800D3C40
// Loading (2) goes on to playing (3) once loaded; playing pauses (6) on start; the tally (7) shows
// and hides the display module
bool SBGameScreen::Update(float a_dt) {
    if (m_state == 2) {
        if (!m_levelModule->m_noStartZone && m_levelModule->m_world != 0 &&
            m_levelModule->m_world->m_waitingZones.m_size == 0) {
            SBLoadingModule* loading = static_cast<SBLoadingModule*>(GetModule("SBLoadingModule"));
            if (loading != 0) {
                if (loading->MayFinish()) {
                    loading->FinishLoading(true);
                    SetState(3);
                }
            } else {
                SetState(3);
            }
        }
        if (IsLoadingScreenUp() && !m_pauseMenu->m_updateEnabled) {
            m_pauseMenu->fn_801FEC14();
        }
    } else if (m_state == 3) {
        SBLevel* level = static_cast<SBLevel*>(g_world);
        if (m_isLevelHidden && level->m_canZonesStart) {
            SetModuleDrawEnabled(m_levelModule, true);
            m_isLevelHidden = false;
        }
        if (!IsLoadingScreenUp()) {
            const char* levelName = level->m_data->m_levelName;
            bool anyPad = false;
            if (IsTieBreaker(levelName) && !g_gameData->IsTieBreakerPlayedAsAudition(levelName)) {
                for (int i = 0; i < 4; i++) {
                    int pad = GetPlayerPad(i);
                    if (pad >= 0) {
                        anyPad = true;
                        Gamepad* gamepad = g_input->GetPad(pad, INPUT_ALL);
                        if (gamepad != 0 && IsNewlyPressed(gamepad, 1 << GAMEPAD_START)) {
                            SetState(6);
                            m_pauseMenu->m_port = pad;
                            break;
                        }
                    }
                }
            } else {
                for (int i = 0; i < 4; i++) {
                    if (i < (int)level->m_playerObjects.m_size && level->GetPlayerPadIndex(i) >= 0) {
                        anyPad = true;
                        int pad = level->GetPlayerPadIndex(i);
                        Gamepad* gamepad = g_input->GetPad(pad, INPUT_ALL);
                        if (gamepad != 0 && IsNewlyPressed(gamepad, 1 << GAMEPAD_START)) {
                            SetState(6);
                            m_pauseMenu->m_port = pad;
                            break;
                        }
                    }
                }
            }
            if (!anyPad) {
                Gamepad* gamepad = g_input->GetPad(0, INPUT_ALL);
                if (gamepad != 0 && IsNewlyPressed(gamepad, 1 << GAMEPAD_START)) {
                    SetState(6);
                    m_pauseMenu->m_port = 0;
                }
            }
        }
    } else if (m_state == 7) {
        if (m_tally->m_saveState == 1 && !m_displayModule->m_drawEnabled) {
            SetModuleDrawEnabled(m_displayModule, true);
            SetModuleUpdateEnabled(m_displayModule, true);
        }
        if (m_tally->m_saveState == 2 && m_displayModule->m_drawEnabled) {
            SetModuleDrawEnabled(m_displayModule, false);
            SetModuleUpdateEnabled(m_displayModule, false);
        }
    }
    return LevelScreenBase::Update(a_dt);
}

// 0x800D4094
// Goes to a state, if it can from the current one, and sets which modules run and draw
bool SBGameScreen::SetState(int a_state) {
    if (a_state == m_state) {
        return true;
    }
    if (!CanSetState(a_state)) {
        switch (a_state) {
        case 5:
            if (m_state != 3) {
                return false;
            }
            break;
        case 6: {
            bool isSpecialLevel = false;
            if (GetCurrentLevel() == GetMiniGameIndex("mg_1006") || GetCurrentLevel() == GetMiniGameIndex("mg_1004") ||
                GetCurrentLevel() == GetMiniGameIndex("mg_1005") || GetCurrentLevel() == GetMiniGameIndex("mg_1007") ||
                GetCurrentLevel() == GetMiniGameIndex("mg_1008")) {
                isSpecialLevel = true;
            }
            if (m_state != 3 || IsDemoRunning(false) || isSpecialLevel) {
                return false;
            }
            break;
        }
        case 7:
            if (m_state != 3 && m_state != 6) {
                return false;
            }
            break;
        default:
            return false;
        }
    }
    switch (m_state) {
    case 3:
        break;
    case 6:
        if (g_world != 0) {
            g_world->m_sounds->PopPauseAllSounds();
        }
        m_pauseMenu->Close();
        break;
    case 7:
        m_tally->Hide();
        break;
    }
    DisableModules();
    Module* loading = GetModule("SBLoadingModule");
    if (loading != 0) {
        SetModuleUpdateEnabled(loading, true);
        SetModuleDrawEnabled(loading, true);
    }
    Module* hud = GetModule("HUD");
    if (hud != 0) {
        SetModuleUpdateEnabled(hud, true);
        SetModuleDrawEnabled(hud, true);
    }
    StopRumble();
    switch (a_state) {
    case 0:
        break;
    case 1:
        g_input->PushMask(INPUT_LOADING);
        break;
    case 2:
        if (m_state == 0) {
            g_input->PushMask(INPUT_LOADING);
        }
        SetModuleUpdateEnabled(m_levelModule, true);
        if (m_hud != 0) {
            SetModuleUpdateEnabled(m_hud, true);
            SetModuleDrawEnabled(m_hud, true);
        }
        break;
    case 3:
        if (m_state == 2) {
            g_input->PopMask(INPUT_LOADING);
        }
        g_scriptsPaused = false;
        GetModule("SBLoadingModule");
        SetModuleUpdateEnabled(m_levelModule, true);
        m_isLevelHidden = true;
        SetModuleUpdateEnabled(m_screenFx, true);
        SetModuleDrawEnabled(m_screenFx, true);
        if (m_hud != 0) {
            SetModuleUpdateEnabled(m_hud, true);
            SetModuleDrawEnabled(m_hud, true);
        }
        break;
    case 5:
        SetModuleUpdateEnabled(m_levelModule, true);
        SetModuleDrawEnabled(m_levelModule, true);
        break;
    case 6:
        g_scriptsPaused = true;
        if (g_world != 0) {
            g_world->m_sounds->PushPauseAllSounds(true);
        }
        SetModuleDrawEnabled(m_levelModule, true);
        SetModuleDrawEnabled(m_pauseMenu, true);
        SetModuleUpdateEnabled(m_pauseMenu, true);
        SetModuleUpdateEnabled(m_hud, true);
        SetModuleDrawEnabled(m_hud, true);
        m_pauseMenu->Open();
        break;
    case 7:
        g_scriptsPaused = true;
        SetModuleDrawEnabled(m_levelModule, true);
        SetModuleDrawEnabled(m_tally, true);
        SetModuleUpdateEnabled(m_tally, true);
        SetModuleUpdateEnabled(m_hud, true);
        SetModuleDrawEnabled(m_hud, true);
        SetModuleUpdateEnabled(m_screenFx, true);
        SetModuleDrawEnabled(m_screenFx, true);
        m_tally->Show();
        break;
    default:
        return false;
    }
    m_state = a_state;
    return true;
}

// 0x800D46E0
void SBGameScreen::ResetPauseMenuPadMask() {
    if (m_pauseMenu != 0) {
        m_pauseMenu->ResetPadMask();
    }
}

// 0x800D470C
int SBGameScreen::GetOwnSlot() {
    return 1;
}
