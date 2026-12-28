// The file name is made up (the original's isn't known).
// The front end's screen: makes the HUD, level and character selects, title and trailers, shows the
// ones each state needs and plays the title music. The names are made up, and unknown things keep
// their address names.

#include "game/menus/FrontEndScreen.h"
#include "game/ui/SBScreenFxModule.h"
#include "game/system/SBScriptLib.h"
#include "game/ui/SBHUDisplayModule.h"
#include "game/menus/SBLoadingModule.h"
#include "game/menus/SBLevelSelectModule.h"
#include "game/menus/SBCharSelectModule.h"
#include "game/menus/SBTitleModule.h"
#include "game/menus/SBFSMDisplayModule.h"
#include "game/movies/SBTrailerModule.h"
#include "game/UnlockIds.h"
#include "engine/input/Gamepad.h"
#include "engine/sound/SoundManager.h"
#include "engine/world/World.h"
#include "engine/text/StringTable.h"
#include "engine/input/Input.h"
#include "engine/system/GameLoop.h"

// GameLoop.cpp
extern bool g_scriptsPaused;

const char* g_frontEndStringFile = "mg_1000.str";

// 0x80179FA4
FrontEndScreen::FrontEndScreen(SBHUDisplayModule* a_hud) {
    m_screenFx = 0;
    m_hud = a_hud;
    m_levelSelect = 0;
    m_charSelect = 0;
    m_title = 0;
    m_trailers = 0;
    m_music = 0;
    m_musicRestartTimer = -1.0f;
}

// 0x8017A014
FrontEndScreen::~FrontEndScreen() {
}

// 0x8017A074
// Also makes a HUD if none was given
void FrontEndScreen::CreateModules() {
    LevelScreenBase::CreateModules();
    m_screenFx = new SBScreenFxModule;
    AddModule(m_screenFx, String("ScreenFx"));
    if (m_hud == 0) {
        m_hud = new SBHUDisplayModule;
        AddModule(m_hud, String("HUD"));
    }
    m_levelSelect = new SBLevelSelectModule;
    m_levelSelect->ShowLevelSelectModule(m_hud);
    AddModule(m_levelSelect, String("LevelSelectModule"));
    m_charSelect = new SBCharSelectModule;
    ShowCharSelectModule(m_charSelect, m_hud);
    AddModule(m_charSelect, String("CharSelectModule"));
    m_title = new SBTitleModule;
    AddModule(m_title, String("TitleModule"));
    m_trailers = new SBTrailerModule;
    AddModule(m_trailers, String("TrailerModule"));
}

// 0x8017A28C
bool FrontEndScreen::Start() {
    LoadStringTable(g_frontEndStringFile);
    bool hadHud = m_hud->m_isStarted;
    bool ok = LevelScreenBase::Start();
    if (hadHud) {
        AddModule(m_hud, String("HUD"));
    }
    return ok;
}

// 0x8017A314
bool FrontEndScreen::Stop() {
    UnloadStringTable(g_frontEndStringFile);
    if (m_music != 0) {
        StopMusic(0.0f);
    }
    LevelScreenBase::Stop();
    if (m_charSelect != 0) {
        delete m_charSelect;
        m_charSelect = 0;
    }
    if (m_levelSelect != 0) {
        delete m_levelSelect;
        m_levelSelect = 0;
    }
    if (m_hud != 0) {
        delete m_hud;
        m_hud = 0;
    }
    if (m_title != 0) {
        delete m_title;
        m_title = 0;
    }
    if (m_trailers != 0) {
        delete m_trailers;
        m_trailers = 0;
    }
    if (m_screenFx != 0) {
        delete m_screenFx;
        m_screenFx = 0;
    }
    return true;
}

// 0x8017A470
// Leaves loading when the level's ready (to the title for front end entry point 0), and restarts the
// music when due
bool FrontEndScreen::Update(float a_dt) {
    if (m_state == 2 && !m_levelModule->m_noStartZone && m_levelModule->m_world != 0 &&
        m_levelModule->m_world->m_waitingZones.m_size == 0) {
        bool ready = true;
        SBLoadingModule* loading =
            reinterpret_cast<SBLoadingModule*>(GetModule("SBLoadingModule"));
        if (loading != 0) {
            if (loading->MayFinish()) {
                loading->FinishLoading(true);
            } else {
                ready = false;
            }
        }
        if (ready) {
            if (g_frontEndEntryPoint != 0) {
                StartMusic(0.0f);
                SetState(3);
            } else {
                SetState(8);
            }
        }
    }
    if (m_state == 5 && m_displayModule != 0 && m_displayModule->GetState() == 4) {
        SetState(3);
    }
    if (m_musicRestartTimer > 0.0f) {
        m_musicRestartTimer -= a_dt;
        if (m_musicRestartTimer <= 0.0f) {
            StartMusic(0.0f);
        }
    }
    return LevelScreenBase::Update(a_dt);
}

// 0x8017A5F8
// States: 0 nothing, 1 and 2 loading, 3 playing, 5 to 7 menus over a level, 8 title, 9 level,
// 10 trailers
bool FrontEndScreen::SetState(int a_state) {
    if (a_state == m_state) {
        return true;
    }
    if (!CanSetState(a_state)) {
        switch (a_state) {
        case 9:
            if (m_state != 3) {
                return false;
            }
            break;
        case 5:
            if (m_state != 3) {
                return false;
            }
            break;
        case 7:
            if (m_state != 3 && m_state != 6) {
                return false;
            }
            break;
        case 6:
            if (m_state != 3 && m_state != 7) {
                return false;
            }
            break;
        case 8:
        case 10:
            break;
        default:
            return false;
        }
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
        break;
    case 3:
        if (m_state == 2) {
            g_input->PopMask(INPUT_LOADING);
        }
        g_scriptsPaused = 0;
        SetModuleUpdateEnabled(m_levelModule, true);
        SetModuleDrawEnabled(m_levelModule, true);
        SetModuleUpdateEnabled(m_screenFx, true);
        SetModuleDrawEnabled(m_screenFx, true);
        SetModuleUpdateEnabled(m_hud, true);
        SetModuleDrawEnabled(m_hud, true);
        SetModuleUpdateEnabled(m_displayModule, false);
        SetModuleDrawEnabled(m_displayModule, false);
        SetModuleUpdateEnabled(m_charSelect, false);
        SetModuleDrawEnabled(m_charSelect, false);
        SetModuleUpdateEnabled(m_levelSelect, false);
        SetModuleDrawEnabled(m_levelSelect, false);
        SetModuleUpdateEnabled(m_title, false);
        SetModuleDrawEnabled(m_title, false);
        SetModuleUpdateEnabled(m_trailers, false);
        SetModuleDrawEnabled(m_trailers, false);
        break;
    case 5:
        SetModuleUpdateEnabled(m_levelModule, true);
        SetModuleDrawEnabled(m_levelModule, true);
        SetModuleUpdateEnabled(m_hud, true);
        SetModuleDrawEnabled(m_hud, true);
        SetModuleUpdateEnabled(m_displayModule, true);
        SetModuleDrawEnabled(m_displayModule, true);
        SetModuleUpdateEnabled(m_charSelect, false);
        SetModuleDrawEnabled(m_charSelect, false);
        SetModuleUpdateEnabled(m_levelSelect, false);
        SetModuleDrawEnabled(m_levelSelect, false);
        SetModuleUpdateEnabled(m_title, false);
        SetModuleDrawEnabled(m_title, false);
        SetModuleUpdateEnabled(m_trailers, false);
        SetModuleDrawEnabled(m_trailers, false);
        break;
    case 7:
        SetModuleUpdateEnabled(m_levelModule, true);
        SetModuleDrawEnabled(m_levelModule, true);
        SetModuleUpdateEnabled(m_hud, true);
        SetModuleDrawEnabled(m_hud, true);
        SetModuleUpdateEnabled(m_displayModule, false);
        SetModuleDrawEnabled(m_displayModule, false);
        SetModuleUpdateEnabled(m_charSelect, true);
        SetModuleDrawEnabled(m_charSelect, false);
        SetModuleUpdateEnabled(m_levelSelect, true);
        SetModuleDrawEnabled(m_levelSelect, true);
        SetModuleUpdateEnabled(m_title, false);
        SetModuleDrawEnabled(m_title, false);
        SetModuleUpdateEnabled(m_trailers, false);
        SetModuleDrawEnabled(m_trailers, false);
        break;
    case 6:
        SetModuleUpdateEnabled(m_levelModule, true);
        SetModuleDrawEnabled(m_levelModule, true);
        SetModuleUpdateEnabled(m_hud, true);
        SetModuleDrawEnabled(m_hud, true);
        SetModuleUpdateEnabled(m_displayModule, false);
        SetModuleDrawEnabled(m_displayModule, false);
        SetModuleUpdateEnabled(m_charSelect, true);
        SetModuleDrawEnabled(m_charSelect, true);
        SetModuleUpdateEnabled(m_levelSelect, true);
        SetModuleDrawEnabled(m_levelSelect, false);
        SetModuleUpdateEnabled(m_title, false);
        SetModuleDrawEnabled(m_title, false);
        SetModuleUpdateEnabled(m_trailers, false);
        SetModuleDrawEnabled(m_trailers, false);
        break;
    case 8:
        if (m_state == 2) {
            g_input->PopMask(INPUT_LOADING);
        }
        SetModuleUpdateEnabled(m_levelModule, false);
        SetModuleDrawEnabled(m_levelModule, false);
        SetModuleUpdateEnabled(m_hud, true);
        SetModuleDrawEnabled(m_hud, true);
        SetModuleUpdateEnabled(m_displayModule, false);
        SetModuleDrawEnabled(m_displayModule, false);
        SetModuleUpdateEnabled(m_charSelect, false);
        SetModuleDrawEnabled(m_charSelect, false);
        SetModuleUpdateEnabled(m_levelSelect, false);
        SetModuleDrawEnabled(m_levelSelect, false);
        SetModuleUpdateEnabled(m_trailers, false);
        SetModuleDrawEnabled(m_trailers, false);
        SetModuleUpdateEnabled(m_title, true);
        SetModuleDrawEnabled(m_title, true);
        break;
    case 9:
        if (m_music != 0) {
            StopMusic(0.0f);
        }
        SetModuleUpdateEnabled(m_levelModule, true);
        SetModuleDrawEnabled(m_levelModule, true);
        break;
    case 10:
        if (m_state == 2) {
            g_input->PopMask(INPUT_LOADING);
        }
        SetModuleUpdateEnabled(m_levelModule, false);
        SetModuleDrawEnabled(m_levelModule, false);
        SetModuleUpdateEnabled(m_hud, false);
        SetModuleDrawEnabled(m_hud, false);
        SetModuleUpdateEnabled(m_displayModule, false);
        SetModuleDrawEnabled(m_displayModule, false);
        SetModuleUpdateEnabled(m_charSelect, false);
        SetModuleDrawEnabled(m_charSelect, false);
        SetModuleUpdateEnabled(m_levelSelect, false);
        SetModuleDrawEnabled(m_levelSelect, false);
        SetModuleUpdateEnabled(m_title, false);
        SetModuleDrawEnabled(m_title, false);
        SetModuleUpdateEnabled(m_trailers, true);
        SetModuleDrawEnabled(m_trailers, true);
        break;
    default:
        return false;
    }
    m_state = a_state;
    return true;
}

// 0x8017B3AC
void FrontEndScreen::StartMusic(float a_fade) {
    m_musicRestartTimer = -1.0f;
    if (m_music != 0) {
        return;
    }
    World* world = g_world;
    if (world != 0) {
        m_music = world->m_sounds->PlaySound(String("mus_title.wav"), false, a_fade);
        if (m_music != 0) {
            m_music->SetCallback(ClearSoundCallback, &m_music);
        }
    }
}

// 0x8017B468
void FrontEndScreen::StopMusic(float a_fade) {
    m_musicRestartTimer = -1.0f;
    if (m_music != 0) {
        m_music->SetCallback(0, 0);
        m_music->Stop(a_fade, false);
        m_music = 0;
    }
}

// 0x8017B4C4
int FrontEndScreen::GetOwnSlot() {
    return 2;
}
