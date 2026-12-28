#ifndef GAME_LSPLAYERSCRIPTCALLS_H
#define GAME_LSPLAYERSCRIPTCALLS_H

// Loot Scootin': Calling an object's script function with a number, or with a flag and another
// object. The file name is made up (the original's isn't known). The names are made up.

#include "game/system/CallScriptFunction.h"

// 0x80269060
inline void LS_CallScriptWithFloat(const GameObject* a_object, const char* a_name, const float& a_value) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamFloat(a_value);
        gmCallScript::End();
    }
}

// 0x802692CC
inline void LS_CallScriptWithFlag(const GameObject* a_object, const char* a_name, const bool& a_flag,
                                  const GameObject* a_other) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamInt(a_flag ? 1 : 0);
        gmCallScript::AddParamUser(a_other->m_script->GetUserObject());
        gmCallScript::End();
    }
}

#endif
