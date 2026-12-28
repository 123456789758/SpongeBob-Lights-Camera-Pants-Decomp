#ifndef GAME_BO_INMATESCRIPTCALLS_H
#define GAME_BO_INMATESCRIPTCALLS_H

#include "game/system/CallScriptFunction.h"

// Breakin' Out: script calls with one argument, as the inmates' think part uses them.
// The file name is made up (the original's isn't known). The names are made up.

// 0x8022F8E4
inline void BO_CallScriptWithFlag(const GameObject* a_object, const char* a_name, const bool& a_flag) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamInt(a_flag ? 1 : 0);
        gmCallScript::End();
    }
}

// 0x8022FB5C
// Passes a_other's script object
inline void BO_CallScriptWithObject(const GameObject* a_object, const char* a_name, GameObject* a_other) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamUser(a_other->m_script->GetUserObject());
        gmCallScript::End();
    }
}

#endif
