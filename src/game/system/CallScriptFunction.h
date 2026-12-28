#ifndef GAME_CALLSCRIPTFUNCTION_H
#define GAME_CALLSCRIPTFUNCTION_H

#include "engine/objects/GameObject.h"
#include "engine/objects/parts/IPfx.h"
#include "gmCallScript.h"

// The file name is made up (the original's isn't known).
// Calling a function of an object's script. Each file using CallScriptFunction gets its own copy; the one
// linked is at the end of SBScriptLib.cpp. The names are made up.

static inline IScript* GetScriptOf(const GameObject* a_object) {
    return a_object->m_script;
}

// False if the object's script has no such function
static inline bool BeginScriptCall(const GameObject* a_object, const char* a_name) {
    IScript* script = GetScriptOf(a_object);
    if (script != 0 && gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject())) {
        gmCallScript::Thread()->m_user = (int)a_object;
        return true;
    }
    return false;
}

// 0x800DA790
inline void CallScriptFunction(GameObject* a_object, const char* a_name) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::End();
    }
}

#endif
