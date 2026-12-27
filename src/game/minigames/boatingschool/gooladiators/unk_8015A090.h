#ifndef GAME_UNK_8015A090_H
#define GAME_UNK_8015A090_H

#include "game/system/unk_800DA790.h"
#include "gmVector3Lib.h"

// Goo-ladiators: Calling script functions with parameters, for the rider (unk_801506B8.cpp). The names
// are made up.

// 0x8015A090
// Calls o's script function name with other and f
inline void fn_8015A090(const Struct_80021F3C* o, const char* name, Struct_80021F3C* other, const float& f) {
    if (fn_beginScript(o, name)) {
        Struct_8004729C* script = other->unk24;
        gmCallScript::AddParamUser(script->fn_8004724C());
        gmCallScript::AddParamFloat(f);
        gmCallScript::End();
    }
}

// 0x8015A358
// Calls o's script function name with f
inline void fn_8015A358(const Struct_80021F3C* o, const char* name, const float& f) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamFloat(f);
        gmCallScript::End();
    }
}

// 0x8015A5C4
// Calls o's script function name with other, v, a, b and c
inline void fn_8015A5C4(const Struct_80021F3C* o, const char* name, Struct_80021F3C* other, const Struct_80007C74& v,
                 const float& a, const float& b, const float& c) {
    if (fn_beginScript(o, name)) {
        Struct_8004729C* script = other->unk24;
        gmCallScript::AddParamUser(script->fn_8004724C());
        gmCallScript::AddParamUser(gmVector3_Create(gmCallScript::Thread()->GetMachine(), &v.x));
        gmCallScript::AddParamFloat(a);
        gmCallScript::AddParamFloat(b);
        gmCallScript::AddParamFloat(c);
        gmCallScript::End();
    }
}

// 0x8015A978
// Calls the global script function name
inline void fn_8015A978(const char* name) {
    if (gmCallScript::BeginGlobal(name)) {
        gmCallScript::End();
    }
}

// 0x8015AB48
// Calls o's script function name with i and other
inline void fn_8015AB48(const Struct_80021F3C* o, const char* name, const int& i, const Struct_80021F3C* other) {
    if (fn_beginScript(o, name)) {
        Struct_8004729C* script = other->unk24;
        gmCallScript::AddParamInt(i);
        gmCallScript::AddParamUser(script->fn_8004724C());
        gmCallScript::End();
    }
}

// 0x8015AE10
// Calls o's script function name with i, a and b
inline void fn_8015AE10(const Struct_80021F3C* o, const char* name, const int& i, const Struct_80021F3C* a, const Struct_80021F3C* b) {
    if (fn_beginScript(o, name)) {
        Struct_8004729C* script = a->unk24;
        gmCallScript::AddParamInt(i);
        gmCallScript::AddParamUser(script->fn_8004724C());
        gmCallScript::AddParamUser(b->unk24->fn_8004724C());
        gmCallScript::End();
    }
}

// 0x8015B134
// Calls o's script function name with other, v, a and b
inline void fn_8015B134(const Struct_80021F3C* o, const char* name, Struct_80021F3C* other, const Struct_80007C74& v,
                 const float& a, const float& b) {
    if (fn_beginScript(o, name)) {
        Struct_8004729C* script = other->unk24;
        gmCallScript::AddParamUser(script->fn_8004724C());
        gmCallScript::AddParamUser(gmVector3_Create(gmCallScript::Thread()->GetMachine(), &v.x));
        gmCallScript::AddParamFloat(a);
        gmCallScript::AddParamFloat(b);
        gmCallScript::End();
    }
}

#endif
