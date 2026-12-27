#ifndef GAME_UNK_80234C2C_H
#define GAME_UNK_80234C2C_H

#include "game/system/unk_800DA790.h"

// Breakin' Out: Calling a script function of an object with another object. The names are made up.

// 0x80234C2C
// Calls one of the functions of o's script with obj's script object
inline void fn_80234C2C(const Struct_80021F3C* o, const char* name, Struct_80021F3C* obj) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(obj->unk24->fn_8004724C());
        gmCallScript::End();
    }
}

#endif
