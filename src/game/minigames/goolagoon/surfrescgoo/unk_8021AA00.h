#ifndef GAME_UNK_8021AA00_H
#define GAME_UNK_8021AA00_H

#include "game/system/unk_800DA790.h"
#include "gmCallScript.h"
#include "gmVector3Lib.h"

// Surf Resc-Goo: Calling a script function of an object with a position. The names are made up.

// 0x8021AA00
// Calls a function of o's script, if it has one, with the position
inline void fn_8021AA00(const Struct_80021F3C* o, const char* name, const float* pos) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(gmVector3_Create(gmCallScript::Thread()->GetMachine(), pos));
        gmCallScript::End();
    }
}

#endif
