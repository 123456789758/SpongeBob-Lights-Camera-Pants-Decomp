#ifndef GAME_UNK_801172A8_H
#define GAME_UNK_801172A8_H

#include "game/system/unk_800DA790.h"
#include "gmVector3Lib.h"

// Tethered & Weathered: Calling the script functions of an object with parameters, for the
// tumbleweed manager (unk_8011154C.cpp). The names are made up.

// 0x801172A8
// Calls the script function name of o, with other's script object as its argument
inline void fn_801172A8(const Struct_80021F3C* o, const char* name, Struct_80021F3C* other) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(other->unk24->fn_8004724C());
        gmCallScript::End();
    }
}

// 0x80117528
// Calls the script function name of o, with other's script object and the vector v as its arguments
inline void fn_80117528(const Struct_80021F3C* o, const char* name, Struct_80021F3C* other, const float* v) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(other->unk24->fn_8004724C());
        gmCallScript::AddParamUser(gmVector3_Create(gmCallScript::Thread()->GetMachine(), v));
        gmCallScript::End();
    }
}

#endif
