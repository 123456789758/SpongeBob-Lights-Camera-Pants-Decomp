// The file name is made up (the original's isn't known).
// EffectObject, an object of type 7: a ScriptedObject with nothing of its own. The names are made
// up; unknown things keep their address names.
#include "engine/objects/GameObject.h"
#include "engine/world/World.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/objects/EffectObject.h"

// 0x8002735C
EffectObject::EffectObject(const GameObjectHandle& a_handle, int a_typeFlags)
    : ScriptedObject(a_handle, a_typeFlags | TYPE_FLAG_EFFECT_OBJECT) {}

// 0x800273A4
EffectObject::~EffectObject() {}

// 0x8002740C
bool EffectObject::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    return true;
}
