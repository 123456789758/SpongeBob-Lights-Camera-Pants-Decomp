#ifndef ENGINE_SCRIPTVALUES_H
#define ENGINE_SCRIPTVALUES_H

// The file name is made up (the original's isn't known).
// Reading numbers from an object's script. The names are made up.

#include "engine/objects/GameObject.h"
#include "engine/objects/parts/IScript.h"

// A property of the object's script (a_default if there's none)
static inline int GetScriptInt(const GameObject* a_object, const char* a_name, const int& a_default) {
    return a_object->m_script->GetInt(a_name, a_default);
}
static inline float GetScriptFloat(const GameObject* a_object, const char* a_name, const float& a_default) {
    return a_object->m_script->GetFloat(a_name, a_default);
}

#endif
