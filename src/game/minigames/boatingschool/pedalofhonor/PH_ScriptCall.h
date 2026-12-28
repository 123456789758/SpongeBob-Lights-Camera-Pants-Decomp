#ifndef GAME_PH_SCRIPTCALL_H
#define GAME_PH_SCRIPTCALL_H

#include "game/system/CallScriptFunction.h"
#include "gmVector3Lib.h"

// Pedal of Honor: Calling an object's script function with parameters, for the player's think part.
// Each does nothing if the object has no script.
// The file name is made up (the original's isn't known), as are the names.

// 0x801D6984
inline void PH_CallScriptString(const GameObject* a_object, const char* a_name, const String& a_value) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamString(a_value.CStr());
        gmCallScript::End();
    }
}

// 0x801D6BFC
inline void PH_CallScriptInt(const GameObject* a_object, const char* a_name, const int& a_value) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamInt(a_value);
        gmCallScript::End();
    }
}

// 0x801D6E68
inline void PH_CallScriptInts(const GameObject* a_object, const char* a_name, const int& a_first, const int& a_second) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamInt(a_first);
        gmCallScript::AddParamInt(a_second);
        gmCallScript::End();
    }
}

// 0x801D7118
inline void PH_CallScriptVector(const GameObject* a_object, const char* a_name, const Vector3& a_position,
                                const String& a_string) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamUser(
            gmVector3_Create(gmCallScript::Thread()->GetMachine(), &a_position.x));
        gmCallScript::AddParamString(a_string.CStr());
        gmCallScript::End();
    }
}

// 0x801D73F4
inline void PH_CallScriptObject(const GameObject* a_object, const char* a_name, const GameObjectHandle& a_handle) {
    if (BeginScriptCall(a_object, a_name)) {
        GameObject* other = GetObject(a_handle);
        if (other != 0) {
            gmCallScript::AddParamUser(other->GetOrCreateScript()->GetUserObject());
        } else {
            gmCallScript::AddParamNull();
        }
        gmCallScript::End();
    }
}

#endif
