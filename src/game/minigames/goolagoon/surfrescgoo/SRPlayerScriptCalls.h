#ifndef GAME_SRPLAYERSCRIPTCALLS_H
#define GAME_SRPLAYERSCRIPTCALLS_H

#include "game/system/CallScriptFunction.h"
#include "game/system/ScriptParams.h"

// Surf Resc-Goo: Calling a function of an object's script with objects, a number or integers. The
// file name and the names in it are made up.

// 0x80217B28
// With an object
inline void SR_CallScript(const GameObject* a_object, const char* a_name,
                          const GameObjectHandle& a_param) {
    if (BeginScriptCall(a_object, a_name)) {
        AddScriptParam(a_param);
        gmCallScript::End();
    }
}

// 0x80217E2C
// With two objects
inline void SR_CallScript(const GameObject* a_object, const char* a_name,
                          const GameObjectHandle& a_first, const GameObjectHandle& a_second) {
    if (BeginScriptCall(a_object, a_name)) {
        AddScriptParam(a_first);
        AddScriptParam(a_second);
        gmCallScript::End();
    }
}

// 0x8021820C
// With a number
inline void SR_CallScript(const GameObject* a_object, const char* a_name, const float& a_value) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamFloat(a_value);
        gmCallScript::End();
    }
}

// 0x80218478
// With three integers
inline void SR_CallScript(const GameObject* a_object, const char* a_name, const int& a_first,
                          const int& a_second, const int& a_third) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamInt(a_first);
        gmCallScript::AddParamInt(a_second);
        gmCallScript::AddParamInt(a_third);
        gmCallScript::End();
    }
}

#endif
