#ifndef GAME_UNK_802933A8_H
#define GAME_UNK_802933A8_H

#include "game/system/unk_800DA790.h"
#include "gmCallScript.h"

// Loot Scootin': Calling a script function of an object with another object. The names are made up.

// 0x802933A8
// Calls o's script function name with an object
inline void fn_802933A8(const Struct_80021F3C* o, const char* name, Struct_80021F3C* other) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(other->unk24->fn_8004724C());
        gmCallScript::End();
    }
}

// 0x80293628
// Calls o's script function name with a flag and an object
inline void fn_80293628(const Struct_80021F3C* o, const char* name, bool* now, const Struct_80021F3C* other) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(*now ? 1 : 0);
        gmCallScript::AddParamUser(other->unk24->fn_8004724C());
        gmCallScript::End();
    }
}

#endif
