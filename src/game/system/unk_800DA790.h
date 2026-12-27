#ifndef GAME_UNK_800DA790_H
#define GAME_UNK_800DA790_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "gmCallScript.h"

// Calling a function of an object's script. It's inline: each file that uses it has its own copy
// (the game's is at the end of unk_800D5EF0.cpp). Placeholder names throughout.

// The script part of an object (0 if it has none)
static inline Struct_8004729C* fn_scriptOf(const Struct_80021F3C* o) {
    return o->unk24;
}

// Starts a call of o's script function name (false if it has none)
static inline bool fn_beginScript(const Struct_80021F3C* o, const char* name) {
    Struct_8004729C* script = fn_scriptOf(o);
    if (script != 0 && gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C())) {
        gmCallScript::Thread()->m_user = (int)o;
        return true;
    }
    return false;
}

// 0x800DA790
// Calls o's script function name
inline void fn_800DA790(Struct_80021F3C* o, const char* name) {
    if (fn_beginScript(o, name)) {
        gmCallScript::End();
    }
}

#endif
