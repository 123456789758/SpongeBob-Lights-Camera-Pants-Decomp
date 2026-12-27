#ifndef GAME_UNK_8020CEEC_H
#define GAME_UNK_8020CEEC_H

#include "game/system/unk_800DA790.h"
#include "gmCallScript.h"

// Beats Me: Calling a function of an object's script with parameters. The names are made up.

// A script function's parameter
static inline void fn_addParam(int v)
{
    gmCallScript::AddParamInt(v);
}
static inline void fn_addParam(float v)
{
    gmCallScript::AddParamFloat(v);
}
static inline void fn_addParam(const bool& v)
{
    gmCallScript::AddParamInt(v ? 1 : 0);
}
static inline void fn_addParam(const char* v)
{
    gmCallScript::AddParamString(v);
}

// 0x8020CEEC, 0x8020D158
// Calls o's script function name with one parameter
template <class A>
inline void fn_8020CEEC(const Struct_80021F3C* o, const char* name, const A& a)
{
    if (fn_beginScript(o, name)) {
        fn_addParam(a);
        gmCallScript::End();
    }
}

// 0x8020D3D0
// Calls o's script function name with two parameters
template <class A, class B>
inline void fn_8020D3D0(const Struct_80021F3C* o, const char* name, const A& a, const B& b)
{
    if (fn_beginScript(o, name)) {
        fn_addParam(a);
        fn_addParam(b);
        gmCallScript::End();
    }
}

#endif
