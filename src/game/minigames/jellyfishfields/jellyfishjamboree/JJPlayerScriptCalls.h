#ifndef GAME_JJPLAYERSCRIPTCALLS_H
#define GAME_JJPLAYERSCRIPTCALLS_H

#include "game/minigames/jellyfishfields/jellyfishjamboree/JJJellyfishScriptCalls.h"

// Jellyfish Jamboree: Calls of an object's script functions with parameters, for the player's
// think part (IThink_JJ_Player.cpp).
// The file name is made up (the original's isn't known). The names are made up.

// These call the object's script function of that name, if it has one, with the given parameters

// 0x8018B8A0
inline void JJ_CallScriptWithTwoVectors(const GameObject* a_object, const char* a_name, const Vector3& a_first,
                                        const Vector3& a_second) {
    if (BeginScriptCall(a_object, a_name)) {
        AddScriptParam(a_first);
        AddScriptParam(a_second);
        gmCallScript::End();
    }
}

// 0x8018BB8C
inline void JJ_CallScriptWithVectorObjectAndInt(const GameObject* a_object, const char* a_name, const Vector3& a_vector,
                                                const GameObject* a_other, const int& a_value) {
    if (BeginScriptCall(a_object, a_name)) {
        AddScriptParam(a_vector);
        gmCallScript::AddParamUser(a_other->m_script->GetUserObject());
        gmCallScript::AddParamInt(a_value);
        gmCallScript::End();
    }
}

// 0x8018BEB8
inline void JJ_CallScriptWithCount(const GameObject* a_object, const char* a_name, const int& a_count) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamInt(a_count);
        gmCallScript::End();
    }
}

// 0x8018C124
inline void JJ_CallScriptWithProportion(const GameObject* a_object, const char* a_name, const float& a_proportion) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamFloat(a_proportion);
        gmCallScript::End();
    }
}

#endif
