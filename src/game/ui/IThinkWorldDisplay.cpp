// The file name is made up (the original's isn't known).
// WorldDisplay's update part, which updates its display module every frame, and WorldDisplay's script
// functions: showing it, getting its display module and which menu buttons are pressed. Named after
// their script functions (real); the gmf prefix and the other names are made up.

#include "game/ui/IThinkWorldDisplay.h"
#include "game/ui/WorldDisplay.h"
#include "game/menus/SBLoadingModule.h"
#include "game/rendering/Viewport.h"
#include "game/system/SBGame.h"
#include "game/UnlockIds.h"
#include "engine/system/GameLoop.h"
#include "engine/memory/EngineHeap.h"
#include "engine/macros.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <new>

extern gmFunctionEntry s_worldDisplayLib[10];


// 0x801F7948
IThinkWorldDisplay* CreateIThinkWorldDisplay(WorldDisplay* a_owner, WorldDisplayData* a_data) {
    IThinkWorldDisplay* think = new (MemAlloc(sizeof(IThinkWorldDisplay), 0)) IThinkWorldDisplay;
    think->SetOwner(a_owner);
    BindWorldDisplayLib(g_scriptMachine);
    return think;
}

// 0x801F79D4
void IThinkWorldDisplay::Release() {
    this->~IThinkWorldDisplay();
    MemFree(this);
}

// 0x801F7A18
bool IThinkWorldDisplay::Activate() {
    return true;
}

// 0x801F7A20
void IThinkWorldDisplay::Deactivate() {
}

// 0x801F7A24
void IThinkWorldDisplay::Update(float a_dt) {
    if (IComponent::m_owner != 0) {
        static_cast<WorldDisplay*>(IComponent::m_owner)->UpdateDisplay(a_dt);
    }
}

// 0x801F7A50
// Script: DisplayEnable(enable)
int gmfDisplayEnable(gmThread* a_thread) {
    WorldDisplay* display = (WorldDisplay*)a_thread->ThisUser_NoChecks();
    if (display != 0) {
        GM_INT_PARAM(enable, 0, 1);
        display->m_isEnabled = enable != 0;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F7AC8
// Script: GetDisplayModule()
int gmfGetDisplayModule(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        WorldDisplay* display = static_cast<WorldDisplay*>(object);
        if (display != 0) {
            a_thread->PushUser(display->m_displayModule->GetScriptObject());
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// Whether a menu button was pressed for the thread's display object (false while the FSM display
// module is updating)
inline bool IsDisplayButtonPressed(gmThread* a_thread, int a_button) {
    Screen* game = GetScreen(g_activeScreen);
    if (game != 0) {
        Module* module = game->GetModule("FSMDisplayModule");
        if (module != 0 && module->m_updateEnabled) {
            return false;
        }
    }
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        WorldDisplay* display = static_cast<WorldDisplay*>(object);
        if (display != 0 && display->m_inputEnabled && (object != 0 ? object->m_think : 0) != 0) {
            return g_menuNav.IsPressedIgnoringLock(a_button);
        }
    }
    return false;
}

// 0x801F7B74
// Script: IsButtonPressed_UP()
int gmfIsButtonPressed_UP(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (IsDisplayButtonPressed(a_thread, MENU_UP)) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x801F7CEC
// Script: IsButtonPressed_DOWN()
int gmfIsButtonPressed_DOWN(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (IsDisplayButtonPressed(a_thread, MENU_DOWN)) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x801F7E64
// Script: IsButtonPressed_LEFT()
int gmfIsButtonPressed_LEFT(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (IsDisplayButtonPressed(a_thread, MENU_LEFT)) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x801F7FDC
// Script: IsButtonPressed_RIGHT()
int gmfIsButtonPressed_RIGHT(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (IsDisplayButtonPressed(a_thread, MENU_RIGHT)) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x801F8154
// Script: IsButtonPressed_SELECT()
int gmfIsButtonPressed_SELECT(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (IsDisplayButtonPressed(a_thread, MENU_SELECT)) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x801F82CC
// Script: IsButtonPressed_BACK()
int gmfIsButtonPressed_BACK(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (IsDisplayButtonPressed(a_thread, MENU_BACK)) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x801F8444
// Script: SetInputEnabled(enabled)
int gmfSetInputEnabled(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(enabled, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        WorldDisplay* display = static_cast<WorldDisplay*>(object);
        if (display != 0) {
            if (enabled == 1) {
                display->m_inputEnabled = true;
            } else {
                display->m_inputEnabled = false;
            }
        }
    }
    return GM_OK;
}

// 0x801F84C4
// Script: IsInputEnabled()
int gmfIsInputEnabled(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        WorldDisplay* display = static_cast<WorldDisplay*>(object);
        if (display != 0) {
            a_thread->PushInt(display->m_inputEnabled);
        }
    }
    return GM_OK;
}

// 0x801F8538
void BindWorldDisplayLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_worldDisplayLib, ARRAY_SIZE(s_worldDisplayLib));
}

gmFunctionEntry s_worldDisplayLib[] = {
    {"DisplayEnable", gmfDisplayEnable},
    {"GetDisplayModule", gmfGetDisplayModule},
    {"IsButtonPressed_UP", gmfIsButtonPressed_UP},
    {"IsButtonPressed_DOWN", gmfIsButtonPressed_DOWN},
    {"IsButtonPressed_LEFT", gmfIsButtonPressed_LEFT},
    {"IsButtonPressed_RIGHT", gmfIsButtonPressed_RIGHT},
    {"IsButtonPressed_SELECT", gmfIsButtonPressed_SELECT},
    {"IsButtonPressed_BACK", gmfIsButtonPressed_BACK},
    {"SetInputEnabled", gmfSetInputEnabled},
    {"IsInputEnabled", gmfIsInputEnabled},
};
