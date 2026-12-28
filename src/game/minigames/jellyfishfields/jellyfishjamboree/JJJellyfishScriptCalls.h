#ifndef GAME_JJJELLYFISHSCRIPTCALLS_H
#define GAME_JJJELLYFISHSCRIPTCALLS_H

#include "engine/objects/GameObject.h"
#include "engine/math/Vector3Normalize.h"
#include "game/system/CallScriptFunction.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include "game/system/ScriptParams.h"

// Jellyfish Jamboree: Calls of an object's script functions with parameters, for the jellyfish's
// think part (IThink_JJ_Jellyfish.cpp).
// The file name is made up (the original's isn't known). The names are made up.

// These call the object's script function of that name, if it has one, with the given parameters

// 0x80183E2C
inline void JJ_CallScriptWithState(const GameObject* a_object, const char* a_name, const int& a_state) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamInt(a_state);
        gmCallScript::End();
    }
}

// 0x80184098
inline void JJ_CallScriptWithFlag(const GameObject* a_object, const char* a_name, const bool& a_flag) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamInt(a_flag ? 1 : 0);
        gmCallScript::End();
    }
}

// 0x80184310
inline void JJ_CallScriptWithObject(const GameObject* a_object, const char* a_name, const GameObject* a_other) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamUser(a_other->m_script->GetUserObject());
        gmCallScript::End();
    }
}

// 0x80184590
inline void JJ_CallScriptWithFloatAndVector(const GameObject* a_object, const char* a_name, const float& a_value,
                                            const Vector3& a_vector) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamFloat(a_value);
        AddScriptParam(a_vector);
        gmCallScript::End();
    }
}

// 0x80184860
inline void JJ_CallScriptWithIntAndObject(const GameObject* a_object, const char* a_name, const int& a_value,
                                          const GameObject* a_other) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamInt(a_value);
        gmCallScript::AddParamUser(a_other->m_script->GetUserObject());
        gmCallScript::End();
    }
}

// 0x80184B28
inline void JJ_CallScriptWithObjectAndVector(const GameObject* a_object, const char* a_name, const GameObject* a_other,
                                             const Vector3& a_vector) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamUser(a_other->m_script->GetUserObject());
        AddScriptParam(a_vector);
        gmCallScript::End();
    }
}

#endif
