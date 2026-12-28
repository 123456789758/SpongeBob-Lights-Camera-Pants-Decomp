#ifndef GAME_LSMANAGERSCRIPTCALLS_H
#define GAME_LSMANAGERSCRIPTCALLS_H

// Loot Scootin': Calling an object's script function with another object, and a flag. The file name
// is made up (the original's isn't known). The names are made up.

#include "game/system/CallScriptFunction.h"
#include "gmCallScript.h"

// 0x802933A8
inline void LS_CallScriptWithObject(const GameObject* a_object, const char* a_name, GameObject* a_other) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamUser(a_other->m_script->GetUserObject());
        gmCallScript::End();
    }
}

// 0x80293628
inline void LS_CallScriptWithFlagPointer(const GameObject* a_object, const char* a_name, bool* a_flag,
                                         const GameObject* a_other) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamInt(*a_flag ? 1 : 0);
        gmCallScript::AddParamUser(a_other->m_script->GetUserObject());
        gmCallScript::End();
    }
}

#endif
