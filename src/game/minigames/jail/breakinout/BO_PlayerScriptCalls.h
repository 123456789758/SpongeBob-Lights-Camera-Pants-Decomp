#ifndef GAME_BO_PLAYERSCRIPTCALLS_H
#define GAME_BO_PLAYERSCRIPTCALLS_H

#include "game/system/CallScriptFunction.h"
#include "engine/math/MatrixUtil.h"
#include "gmCallScript.h"
#include "gmVector3Lib.h"
#include "game/system/ScriptParams.h"

// Breakin' Out: script calls with arguments, as the players' think part uses them.
// The file name is made up (the original's isn't known). The names are made up.

static inline void AddScriptParam(const GameObject& a_value) {
    gmCallScript::AddParamUser(a_value.m_script->GetUserObject());
}

// 0x80241484, 0x802416FC, 0x80241C54, 0x80242188
template <class A>
inline void BO_CallScript(const GameObject* a_object, const char* a_name, const A& a_first) {
    if (BeginScriptCall(a_object, a_name)) {
        AddScriptParam(a_first);
        gmCallScript::End();
    }
}

// 0x80241984, 0x80241EC0
template <class A, class B>
inline void BO_CallScript(const GameObject* a_object, const char* a_name, const A& a_first, const B& a_second) {
    if (BeginScriptCall(a_object, a_name)) {
        AddScriptParam(a_first);
        AddScriptParam(a_second);
        gmCallScript::End();
    }
}

#endif
