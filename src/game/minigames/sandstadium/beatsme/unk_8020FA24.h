#ifndef GAME_UNK_8020FA24_H
#define GAME_UNK_8020FA24_H

#include "game/system/unk_800DA790.h"
#include "gmCallScript.h"

// Beats Me: Calling a function of a band member's script with parameters. The names are made up.

// A script function's parameter
static inline void fn_addParam(const int& v) {
    gmCallScript::AddParamInt(v);
}
static inline void fn_addParam(const bool& v) {
    gmCallScript::AddParamInt(v ? 1 : 0);
}

// 0x8020FA24, 0x8020FF58
// Calls o's script function name(a)
template <class A>
inline void fn_8020FA24(const Struct_80021F3C* o, const char* name, const A& a) {
    if (fn_beginScript(o, name)) {
        fn_addParam(a);
        gmCallScript::End();
    }
}

// 0x8020FC90
// Calls o's script function name(a, b)
template <class A, class B>
inline void fn_8020FC90(const Struct_80021F3C* o, const char* name, const A& a, const B& b) {
    if (fn_beginScript(o, name)) {
        fn_addParam(a);
        fn_addParam(b);
        gmCallScript::End();
    }
}

#endif
