#ifndef GAME_UNK_80217B28_H
#define GAME_UNK_80217B28_H

#include "game/system/unk_800DA790.h"

// Surf Resc-Goo: Calling the script functions of an object with parameters. The names are made up.

// Adds an object to the call (null if it's gone)
static inline void fn_addObject(const Struct_80026CAC& h) {
    Struct_80021F3C* who = fn_getObject(h);
    if (who != 0) {
        gmCallScript::AddParamUser(who->fn_80022D64()->fn_8004724C());
    } else {
        gmCallScript::AddParamNull();
    }
}

// 0x80217B28
// Calls o's script function name with an object
inline void fn_80217B28(const Struct_80021F3C* o, const char* name, const Struct_80026CAC& h) {
    if (fn_beginScript(o, name)) {
        fn_addObject(h);
        gmCallScript::End();
    }
}

// 0x80217E2C
// Calls o's script function name with two objects
inline void fn_80217E2C(const Struct_80021F3C* o, const char* name, const Struct_80026CAC& h,
                 const Struct_80026CAC& h2) {
    if (fn_beginScript(o, name)) {
        fn_addObject(h);
        fn_addObject(h2);
        gmCallScript::End();
    }
}

// 0x8021820C
// Calls o's script function name(f)
inline void fn_8021820C(const Struct_80021F3C* o, const char* name, const float& f) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamFloat(f);
        gmCallScript::End();
    }
}

// 0x80218478
// Calls o's script function name(a, b, c)
inline void fn_80218478(const Struct_80021F3C* o, const char* name, const int& a, const int& b, const int& c) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(a);
        gmCallScript::AddParamInt(b);
        gmCallScript::AddParamInt(c);
        gmCallScript::End();
    }
}

#endif
