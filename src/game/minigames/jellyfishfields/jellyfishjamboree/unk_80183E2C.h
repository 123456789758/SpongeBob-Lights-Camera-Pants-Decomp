#ifndef GAME_UNK_80183E2C_H
#define GAME_UNK_80183E2C_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/math/unk_80007C74.h"
#include "game/system/unk_800DA790.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"

// Jellyfish Jamboree: Calls of an object's script functions with parameters, for the jellyfish's
// behaviour part (unk_8017F308.cpp). Placeholder names throughout.

// Adds a vector parameter to the call
inline void fn_addParam(const Struct_80007C74& v) {
    gmCallScript::AddParamUser(gmVector3_Create(gmCallScript::Thread()->GetMachine(), &v.x));
}

// Call the script function name of o, if it has one, with the given parameters

// 0x80183E2C
inline void fn_80183E2C(const Struct_80021F3C* o, const char* name, const int& a) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(a);
        gmCallScript::End();
    }
}

// 0x80184098
inline void fn_80184098(const Struct_80021F3C* o, const char* name, const bool& a) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(a ? 1 : 0);
        gmCallScript::End();
    }
}

// 0x80184310
inline void fn_80184310(const Struct_80021F3C* o, const char* name, const Struct_80021F3C* other) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(other->unk24->fn_8004724C());
        gmCallScript::End();
    }
}

// 0x80184590
inline void fn_80184590(const Struct_80021F3C* o, const char* name, const float& a,
                        const Struct_80007C74& v) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamFloat(a);
        fn_addParam(v);
        gmCallScript::End();
    }
}

// 0x80184860
inline void fn_80184860(const Struct_80021F3C* o, const char* name, const int& a,
                        const Struct_80021F3C* other) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(a);
        gmCallScript::AddParamUser(other->unk24->fn_8004724C());
        gmCallScript::End();
    }
}

// 0x80184B28
inline void fn_80184B28(const Struct_80021F3C* o, const char* name, const Struct_80021F3C* other,
                        const Struct_80007C74& v) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(other->unk24->fn_8004724C());
        fn_addParam(v);
        gmCallScript::End();
    }
}

#endif
