#ifndef GAME_UNK_801D6984_H
#define GAME_UNK_801D6984_H

#include "game/system/unk_800DA790.h"
#include "gmVector3Lib.h"

// Pedal of Honor: Calling the script functions of an object with parameters, for the player's part
// (unk_801D2C88.cpp). Each calls o's script function name, if it has one. The names are made up.

// 0x801D6984
inline void fn_801D6984(const Struct_80021F3C* o, const char* name, const Struct_8009A2A8& arg) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamString(arg.fn_80069074());
        gmCallScript::End();
    }
}

// 0x801D6BFC
inline void fn_801D6BFC(const Struct_80021F3C* o, const char* name, const int& arg) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(arg);
        gmCallScript::End();
    }
}

// 0x801D6E68
inline void fn_801D6E68(const Struct_80021F3C* o, const char* name, const int& a, const int& b) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(a);
        gmCallScript::AddParamInt(b);
        gmCallScript::End();
    }
}

// 0x801D7118
inline void fn_801D7118(const Struct_80021F3C* o, const char* name, const Struct_80007C74& pos,
                        const Struct_8009A2A8& s) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(
            gmVector3_Create(gmCallScript::Thread()->GetMachine(), &pos.x));
        gmCallScript::AddParamString(s.fn_80069074());
        gmCallScript::End();
    }
}

// 0x801D73F4
inline void fn_801D73F4(const Struct_80021F3C* o, const char* name, const Struct_80026CAC& h) {
    if (fn_beginScript(o, name)) {
        Struct_80021F3C* other = fn_getObject(h);
        if (other != 0) {
            gmCallScript::AddParamUser(other->fn_80022D64()->fn_8004724C());
        } else {
            gmCallScript::AddParamNull();
        }
        gmCallScript::End();
    }
}

#endif
