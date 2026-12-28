// The file name is made up (the original's isn't known).
// The level screen's base class: the display and level modules. The names are made up.
#include "game/rendering/PrimitivePasses.h"
#include "game/system/SBScriptLib.h"
#include "game/rendering/WorldRenderer.h"
#include "game/system/CookieJar.h"
#include "game/system/SBLevelModule.h"
#include "game/menus/SBFSMDisplayModule.h"
#include "game/UnlockIds.h"
#include "engine/input/Gamepad.h"
#include "engine/system/GameLoop.h"

// The name the screen's flash display module goes by
const char* g_displayModuleName = "FSMDisplayModule";

// 0x8017990C
LevelScreenBase::LevelScreenBase() {
    m_levelModule = 0;
    m_displayModule = 0;
    m_state = 0;
    m_sceneIndex = -1;
}

// 0x80179974
LevelScreenBase::~LevelScreenBase() {
}

// 0x801799E4
void LevelScreenBase::CreateModules() {
    m_displayModule = new SBFSMDisplayModule;
    AddModule(m_displayModule, String(g_displayModuleName));
    m_levelModule = new SBLevelModule;
    AddModule(m_levelModule, String("Level"));
}

// 0x80179A9C
bool LevelScreenBase::Start() {
    if (!ModuleList::Start()) {
        return false;
    }
    DisableModules();
    m_state = 0;
    return true;
}

// 0x80179AEC
// Stops the HUD last, and deletes the display, level and loading modules
bool LevelScreenBase::Stop() {
    Module* hud = GetModule("HUD");
    if (hud != 0) {
        RemoveModule(hud);
    }
    ModuleList::Stop();
    if (hud != 0) {
        hud->Stop();
    }
    if (m_displayModule != 0) {
        delete m_displayModule;
        m_displayModule = 0;
    }
    if (m_levelModule != 0) {
        delete m_levelModule;
        m_levelModule = 0;
    }
    Module* loading = GetModule("SBLoadingModule");
    if (loading != 0) {
        RemoveModule(loading);
        delete loading;
    }
    return true;
}

// 0x80179C08
bool LevelScreenBase::Update(float a_dt) {
    return ModuleList::Update(a_dt);
}

// 0x80179C28
// Loads a level, only from state 0 or 1
bool LevelScreenBase::LoadLevel(const char* a_name, int a_index) {
    m_sceneIndex = -1;
    GetCookieJar().SetCookie("sceneIndex", a_index);
    bool isLoaded = false;
    if (m_state == 0 || m_state == 1) {
        if (m_state == 0) {
            if (SetState(2)) {
                isLoaded = m_levelModule->LoadLevel(a_name);
            }
        } else if (m_state == 1) {
            isLoaded = m_levelModule->LoadLevel(a_name);
        }
    }
    if (isLoaded) {
        m_sceneIndex = a_index;
    }
    return isLoaded;
}

// 0x80179D24
void LevelScreenBase::UnloadLevel() {
    m_levelModule->UnloadLevel();
    SetState(0);
    SetRenderState(1, 0);
}

// 0x80179D90
void LevelScreenBase::StopLevelModule() {
    SetModuleUpdateEnabled(m_levelModule, false);
}

// 0x80179DCC
bool LevelScreenBase::CanSetState(int a_state) {
    switch (a_state) {
    case 0:
        break;
    case 1:
        if (m_state != 0 || GetModule("SBLoadingModule") == 0) {
            return false;
        }
        break;
    case 2:
        if (m_state != 0 && m_state != 1) {
            return false;
        }
        break;
    case 3:
        if (m_state == 1 || m_state == 0) {
            return false;
        }
        break;
    default:
        return false;
    }
    return true;
}

// 0x80179E80
// Stops every module updating and drawing
void LevelScreenBase::DisableModules() {
    ListIterator<Module> it;
    ListLink* list = &m_modules;
    for (it.Begin(list); it.IsValid(); ++it) {
        SetModuleUpdateEnabled(*it, false);
        SetModuleDrawEnabled(*it, false);
    }
}

// 0x80179F2C
// Stops the first pad's rumble. Defined last so calls to it aren't inlined (it's probably from
// another file)
void LevelScreenBase::StopRumble() {
    Gamepad* pad = g_input->GetPad(0, INPUT_ALL);
    if (pad != 0) {
        pad->PlayRumble(0, 0);
        pad->PlayRumble(0, 1);
        pad->SetRumble(0, 0.0f);
        pad->SetRumble(1, 0.0f);
    }
}
