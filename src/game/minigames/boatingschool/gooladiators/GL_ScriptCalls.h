#ifndef GAME_GL_SCRIPTCALLS_H
#define GAME_GL_SCRIPTCALLS_H

#include "game/system/CallScriptFunction.h"
#include "gmVector3Lib.h"

// Goo-ladiators: calling script functions with various parameters, for IThink_GL_Player.cpp.
// The file name is made up (the original's isn't known), and so are the functions' names.
// Each calls the function a_name of a_object's script, if it has one, except GL_CallGlobalScript.

// 0x8015A090
inline void GL_CallScriptObjectFloat(const GameObject* a_object, const char* a_name, GameObject* a_other,
                                     const float& a_value) {
    if (BeginScriptCall(a_object, a_name)) {
        IScript* script = a_other->m_script;
        gmCallScript::AddParamUser(script->GetUserObject());
        gmCallScript::AddParamFloat(a_value);
        gmCallScript::End();
    }
}

// 0x8015A358
inline void GL_CallScriptFloat(const GameObject* a_object, const char* a_name, const float& a_value) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamFloat(a_value);
        gmCallScript::End();
    }
}

// 0x8015A5C4
inline void GL_CallScriptObjectVectorThreeFloats(const GameObject* a_object, const char* a_name,
                                                 GameObject* a_other, const Vector3& a_vector,
                                                 const float& a_first, const float& a_second,
                                                 const float& a_third) {
    if (BeginScriptCall(a_object, a_name)) {
        IScript* script = a_other->m_script;
        gmCallScript::AddParamUser(script->GetUserObject());
        gmCallScript::AddParamUser(gmVector3_Create(gmCallScript::Thread()->GetMachine(), &a_vector.x));
        gmCallScript::AddParamFloat(a_first);
        gmCallScript::AddParamFloat(a_second);
        gmCallScript::AddParamFloat(a_third);
        gmCallScript::End();
    }
}

// 0x8015A978
inline void GL_CallGlobalScript(const char* a_name) {
    if (gmCallScript::BeginGlobal(a_name)) {
        gmCallScript::End();
    }
}

// 0x8015AB48
inline void GL_CallScriptIntObject(const GameObject* a_object, const char* a_name, const int& a_value,
                                   const GameObject* a_other) {
    if (BeginScriptCall(a_object, a_name)) {
        IScript* script = a_other->m_script;
        gmCallScript::AddParamInt(a_value);
        gmCallScript::AddParamUser(script->GetUserObject());
        gmCallScript::End();
    }
}

// 0x8015AE10
inline void GL_CallScriptIntTwoObjects(const GameObject* a_object, const char* a_name, const int& a_value,
                                       const GameObject* a_first, const GameObject* a_second) {
    if (BeginScriptCall(a_object, a_name)) {
        IScript* script = a_first->m_script;
        gmCallScript::AddParamInt(a_value);
        gmCallScript::AddParamUser(script->GetUserObject());
        gmCallScript::AddParamUser(a_second->m_script->GetUserObject());
        gmCallScript::End();
    }
}

// 0x8015B134
inline void GL_CallScriptObjectVectorTwoFloats(const GameObject* a_object, const char* a_name,
                                               GameObject* a_other, const Vector3& a_vector,
                                               const float& a_first, const float& a_second) {
    if (BeginScriptCall(a_object, a_name)) {
        IScript* script = a_other->m_script;
        gmCallScript::AddParamUser(script->GetUserObject());
        gmCallScript::AddParamUser(gmVector3_Create(gmCallScript::Thread()->GetMachine(), &a_vector.x));
        gmCallScript::AddParamFloat(a_first);
        gmCallScript::AddParamFloat(a_second);
        gmCallScript::End();
    }
}

#endif
