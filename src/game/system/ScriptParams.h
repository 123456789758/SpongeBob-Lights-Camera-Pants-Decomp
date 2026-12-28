#ifndef GAME_SCRIPTPARAMS_H
#define GAME_SCRIPTPARAMS_H

// The file name is made up (the original's isn't known).
// Adding a parameter of each kind to a script call. The names are made up.

#include "engine/objects/GameObject.h"
#include "engine/objects/parts/IScript.h"
#include "engine/math/MatrixUtil.h"
#include "engine/util/SharedString.h"
#include "gmCallScript.h"
#include "gmVector3Lib.h"

static inline void AddScriptParam(int a_value) {
    gmCallScript::AddParamInt(a_value);
}
static inline void AddScriptParam(float a_value) {
    gmCallScript::AddParamFloat(a_value);
}
static inline void AddScriptParam(const bool& a_value) {
    gmCallScript::AddParamInt(a_value ? 1 : 0);
}
static inline void AddScriptParam(const char* a_value) {
    gmCallScript::AddParamString(a_value);
}
static inline void AddScriptParam(const String& a_value) {
    gmCallScript::AddParamString(a_value.CStr());
}
static inline void AddScriptParam(const Vector3& a_value) {
    gmCallScript::AddParamUser(gmVector3_Create(gmCallScript::Thread()->GetMachine(), &a_value.x));
}
// The script's object (NULL without a script)
static inline void AddScriptParam(IScript* a_script) {
    if (a_script != 0) {
        gmCallScript::AddParamUser(a_script->GetUserObject());
    } else {
        gmCallScript::AddParamNull();
    }
}
// The object's script object (NULL if it's gone)
static inline void AddScriptParam(const GameObjectHandle& a_handle) {
    GameObject* object = GetObject(a_handle);
    if (object != 0) {
        gmCallScript::AddParamUser(object->GetOrCreateScript()->GetUserObject());
    } else {
        gmCallScript::AddParamNull();
    }
}

#endif
