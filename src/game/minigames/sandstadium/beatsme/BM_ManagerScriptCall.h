#ifndef GAME_BM_MANAGERSCRIPTCALL_H
#define GAME_BM_MANAGERSCRIPTCALL_H

#include "game/system/CallScriptFunction.h"
#include "gmCallScript.h"
#include "game/system/ScriptParams.h"

// Beats Me: Calling a function of the manager's script with parameters.
// The file name is made up (the original's isn't known), and so are the names.

// 0x8020CEEC, 0x8020D158
template <class A>
inline void BM_CallScript(const GameObject* a_object, const char* a_name, const A& a_value)
{
    if (BeginScriptCall(a_object, a_name)) {
        AddScriptParam(a_value);
        gmCallScript::End();
    }
}

// 0x8020D3D0
template <class A, class B>
inline void BM_CallScript(const GameObject* a_object, const char* a_name, const A& a_first, const B& a_second)
{
    if (BeginScriptCall(a_object, a_name)) {
        AddScriptParam(a_first);
        AddScriptParam(a_second);
        gmCallScript::End();
    }
}

#endif
