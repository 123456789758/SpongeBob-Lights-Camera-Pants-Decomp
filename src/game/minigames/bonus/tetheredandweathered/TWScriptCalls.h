#ifndef GAME_TWSCRIPTCALLS_H
#define GAME_TWSCRIPTCALLS_H

#include "game/system/CallScriptFunction.h"
#include "gmVector3Lib.h"

// Tethered & Weathered: Calls of an object's script functions with arguments, for the manager.
// The file name is made up (the original's isn't known). The names are made up.

// 0x801172A8
inline void TW_CallScriptWithObject(const GameObject* a_object, const char* a_name, GameObject* a_other) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamUser(a_other->m_script->GetUserObject());
        gmCallScript::End();
    }
}

// 0x80117528
inline void TW_CallScriptWithObjectAndVector(const GameObject* a_object, const char* a_name,
                                             GameObject* a_other, const float* a_vector) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamUser(a_other->m_script->GetUserObject());
        gmCallScript::AddParamUser(gmVector3_Create(gmCallScript::Thread()->GetMachine(), a_vector));
        gmCallScript::End();
    }
}

#endif
