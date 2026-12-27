#ifndef GAME_UNK_80241484_H
#define GAME_UNK_80241484_H

#include "game/system/unk_800DA790.h"
#include "engine/math/unk_80093884.h"
#include "gmCallScript.h"
#include "gmVector3Lib.h"

// Breakin' Out: Calling a function of a player's script with parameters. The names are made up.

// The parameters
static inline void fn_addParam(const bool& b) {
    gmCallScript::AddParamInt(b ? 1 : 0);
}

static inline void fn_addParam(int i) {
    gmCallScript::AddParamInt(i);
}

static inline void fn_addParam(const Struct_80007C74& v) {
    gmCallScript::AddParamUser(gmVector3_Create(gmCallScript::Thread()->GetMachine(), &v.x));
}

static inline void fn_addParam(const Struct_80021F3C& o) {
    gmCallScript::AddParamUser(o.unk24->fn_8004724C());
}

// 0x80241484, 0x802416FC, 0x80241C54, 0x80242188
// Calls the function with the given name in o's script, with an argument
template <class A>
inline void fn_80241484(const Struct_80021F3C* o, const char* name, const A& a) {
    if (fn_beginScript(o, name)) {
        fn_addParam(a);
        gmCallScript::End();
    }
}

// 0x80241984, 0x80241EC0
// The same with two
template <class A, class B>
inline void fn_80241984(const Struct_80021F3C* o, const char* name, const A& a, const B& b) {
    if (fn_beginScript(o, name)) {
        fn_addParam(a);
        fn_addParam(b);
        gmCallScript::End();
    }
}

#endif
