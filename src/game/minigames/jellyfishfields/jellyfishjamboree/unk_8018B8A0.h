#ifndef GAME_UNK_8018B8A0_H
#define GAME_UNK_8018B8A0_H

#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_80183E2C.h"

// Jellyfish Jamboree: Calls of an object's script functions with parameters, for the net catcher's
// part (unk_80187194.cpp). Placeholder names throughout.

// Call the script function name of o, if it has one, with the given parameters

// 0x8018B8A0
inline void fn_8018B8A0(const Struct_80021F3C* o, const char* name, const Struct_80007C74& a,
                        const Struct_80007C74& b) {
    if (fn_beginScript(o, name)) {
        fn_addParam(a);
        fn_addParam(b);
        gmCallScript::End();
    }
}

// 0x8018BB8C
inline void fn_8018BB8C(const Struct_80021F3C* o, const char* name, const Struct_80007C74& a,
                        const Struct_80021F3C* other, const int& n) {
    if (fn_beginScript(o, name)) {
        fn_addParam(a);
        gmCallScript::AddParamUser(other->unk24->fn_8004724C());
        gmCallScript::AddParamInt(n);
        gmCallScript::End();
    }
}

// 0x8018BEB8
inline void fn_8018BEB8(const Struct_80021F3C* o, const char* name, const int& a) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(a);
        gmCallScript::End();
    }
}

// 0x8018C124
inline void fn_8018C124(const Struct_80021F3C* o, const char* name, const float& a) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamFloat(a);
        gmCallScript::End();
    }
}

#endif
