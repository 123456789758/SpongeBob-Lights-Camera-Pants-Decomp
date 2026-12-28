#ifndef ENGINE_OBJECTWORLD_H
#define ENGINE_OBJECTWORLD_H

// The file name is made up (the original's isn't known).
// An object in its world: its collision world, zone and position, and queueing it to be destroyed.
// The names are made up.

#include "engine/objects/GameObject.h"
#include "engine/world/World.h"
#include "engine/world/Zone.h"

static inline ZoneCollisionWorld* GetCollisionWorld(const GameObject* a_object) {
    return a_object->m_world->m_collisionWorld;
}
static inline Zone* GetZone(const GameObject* a_object) {
    return a_object->m_zones[0];
}
static inline const char* GetZoneName(const GameObject* a_object) {
    return a_object->m_zones[0]->m_data->m_name;
}

// Where the object is
inline void CopyPosition(GameObject* a_object, Vector3& a_position) {
    const RwV3d& position = a_object->m_frame->modelling.pos;
    a_position.x = position.x;
    a_position.y = position.y;
    a_position.z = position.z;
}

// Puts the object in the world's queue of objects to destroy, once
inline void QueueDestroy(World* a_world, GameObject* a_object) {
    GameObjectHandle handle(a_object);
    if (a_world->m_destroyQueue.Find(handle) == -1) {
        a_world->m_destroyQueue.Add(handle);
    }
}

#endif
