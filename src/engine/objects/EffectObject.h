#ifndef ENGINE_EFFECTOBJECT_H
#define ENGINE_EFFECTOBJECT_H

// The file name is made up (the original's isn't known).
// EffectObject, an object of type 7. The names are made up.

#include "engine/objects/ScriptedObject.h"
#include "game/system/GameObjectType.h"

class EffectObject : public ScriptedObject {
public:
    EffectObject(const GameObjectHandle& a_handle, int a_typeFlags);
    virtual ~EffectObject();
    virtual bool Init(World* a_world, ObjectData* a_data);
    // 0x80027430
    virtual unsigned int GetType() { return GOT_EFFECT_OBJECT; }
};

#endif
