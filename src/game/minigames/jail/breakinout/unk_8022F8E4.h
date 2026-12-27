#ifndef GAME_UNK_8022F8E4_H
#define GAME_UNK_8022F8E4_H

#include "game/system/unk_800DA790.h"

// Breakin' Out: Calling the script functions of an object with a parameter. The names are made up.

// 0x8022F8E4
// Calls one of the functions of o's script with a bool
inline void fn_8022F8E4(const Struct_80021F3C* o, const char* name, const bool& value) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(value ? 1 : 0);
        gmCallScript::End();
    }
}

// 0x8022FB5C
// Calls one of the functions of o's script with obj's script object
inline void fn_8022FB5C(const Struct_80021F3C* o, const char* name, Struct_80021F3C* obj) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(obj->unk24->fn_8004724C());
        gmCallScript::End();
    }
}

#endif
