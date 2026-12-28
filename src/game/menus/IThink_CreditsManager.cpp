// The file name is made up (the original's isn't known).
// The credits screen's mode part: loads the credits' font and leaves on a button press or when the
// script asks. The script part of the gmf name is real; the other names are made up.

#include <math.h>
#include <new>

#include "game/menus/IThink_CreditsManager.h"
#include "engine/text/FontCache.h"
#include "engine/system/GameLoop.h"
#include "engine/memory/EngineHeap.h"
#include "gmMachine.h"
#include "engine/input/Gamepad.h"
#include "game/system/SBZone.h"
#include "game/system/GameMain.h"
#include "game/UnlockIds.h"
#include "game/system/GameObjectType.h"
#include "gmThread.h"
#include "engine/macros.h"

extern gmFunctionEntry s_creditsManagerLib[1];

// 0x802A6B50
IThink_CreditsManager::~IThink_CreditsManager() {
}

// The constructor loads the credits' font
inline IThink_CreditsManager::IThink_CreditsManager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    LoadFont("sbcredits.fon");
}

// 0x802A6BB8
IThink_CreditsManager* CreateIThink_CreditsManager(GameObject* a_object, ObjectData* a_data) {
    IThink_CreditsManager* part = (IThink_CreditsManager*)MemAlloc(sizeof(IThink_CreditsManager), 0);
    new (part) IThink_CreditsManager;
    part->SetOwner(a_object);
    BindCreditsManagerLib(g_scriptMachine);
    return part;
}

// 0x802A6C64
void IThink_CreditsManager::Release() {
    this->~IThink_CreditsManager();
    MemFree(this);
}

// 0x802A6CA8
bool IThink_CreditsManager::Activate() {
    return true;
}

// 0x802A6CB0
void IThink_CreditsManager::Update(float a_dt) {
    for (int i = 0; i < 4; i++) {
        Gamepad* pad = g_input->GetPad(i, INPUT_ALL);
        if (pad != 0) {
            bool pressed = pad->m_buttons != 0 && pad->m_buttons != pad->m_prevButtons;
            if (pressed) {
                SetNextLevel(0);
            }
        }
    }
}

// The credits' mode part of a script thread's object (NULL if it isn't one)
static inline IThink* GetThisCredits(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_CREDITS_MANAGER) {
        return 0;
    }
    return object->m_think;
}

// 0x802A6D38
// Script: leaves the credits
int gmfCreditsManager_ExitCredits(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink* part = GetThisCredits(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    SetNextLevel(0);
    return GM_OK;
}

gmFunctionEntry s_creditsManagerLib[1] = {
    {"CreditsManager_ExitCredits", gmfCreditsManager_ExitCredits},
};

// 0x802A6DE0
void BindCreditsManagerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_creditsManagerLib, ARRAY_SIZE(s_creditsManagerLib));
}
