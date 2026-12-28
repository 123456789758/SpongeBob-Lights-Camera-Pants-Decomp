#ifndef ENGINE_MODELOBJECT_H
#define ENGINE_MODELOBJECT_H

// The file name is made up (the original's isn't known).
// ModelObject, an object of type 1. The names are made up; unknown things keep their address
// names.

#include "engine/objects/GameObject.h"
#include "game/system/GameObjectType.h"

// What a ModelObject is made from: its parts' data (NULL for a part it hasn't got)
struct ModelObjectData : public ObjectData {
    /* 0x60 */ PartData* m_renderData;
    /* 0x64 */ PartData* m_moveData;
    /* 0x68 */ void* m_collideData;  // collision
};

// An object with a model, movement and collision made from its data
class ModelObject : public GameObject {
public:
    ModelObject(const GameObjectHandle& a_handle, int a_typeFlags);
    virtual ~ModelObject();
    virtual bool Init(World* a_world, ObjectData* a_data);
    // 0x80027A04
    virtual unsigned int GetType() { return GOT_MODEL_OBJECT; }
};

#endif
