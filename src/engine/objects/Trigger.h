#ifndef ENGINE_TRIGGER_H
#define ENGINE_TRIGGER_H

// The file name is made up (the original's isn't known).
// Trigger, an object of type 4. OnTriggerEnter and OnTriggerLeave are real names (script
// functions); the other names are made up.

#include "engine/objects/GameObject.h"
#include "game/system/GameObjectType.h"

// What a trigger is made from
struct TriggerData : public ObjectData {
    /* 0x60 */ int m_shape;          // 0 box, 1 sphere
    /* 0x64 */ int m_collisionMask;  // what it collides with
    /* 0x68 */ PartData* m_moveData;
    /* 0x6C */ PartData* m_scriptData;
};

// Calls its script's OnTriggerEnter and OnTriggerLeave as objects come into it and leave it
class Trigger : public GameObject {
public:
    Trigger(const GameObjectHandle& a_handle, int a_typeFlags);
    virtual ~Trigger();
    virtual bool Init(World* a_world, ObjectData* a_data);
    // 0x80029540
    virtual unsigned int GetType() { return GOT_TRIGGER; }
};

#endif
