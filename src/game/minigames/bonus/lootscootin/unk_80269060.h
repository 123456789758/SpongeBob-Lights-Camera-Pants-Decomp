#ifndef GAME_UNK_80269060_H
#define GAME_UNK_80269060_H

#include "game/system/unk_800DA790.h"

// Loot Scootin': Calling the script functions of an object with parameters. The names are made up.

// 0x80269060
inline void fn_80269060(const Struct_80021F3C* o, const char* name, const float& v) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamFloat(v);
        gmCallScript::End();
    }
}

// 0x802692CC
inline void fn_802692CC(const Struct_80021F3C* o, const char* name, const bool& b,
                        const Struct_80021F3C* other) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(b ? 1 : 0);
        gmCallScript::AddParamUser(other->unk24->fn_8004724C());
        gmCallScript::End();
    }
}

#endif
