#ifndef GAME_HLCUTIL_H
#define GAME_HLCUTIL_H

#include "engine/objects/GameObject.h"
#include "engine/physics/Transform.h"
#include "engine/world/World.h"
#include "engine/world/ObjectWorld.h"

// Hook, Line & Cheddar: Small helpers that several of the minigame's files use.
// The file name is made up (the original's isn't known). The names are made up.

// The think part of the object behind a handle (NULL if the object's gone)
template <class T>
inline T* HLC_GetPart(const GameObjectHandle& a_handle) {
    GameObject* object = LookUpHandle(a_handle);
    if (object != 0) {
        return static_cast<T*>(object->m_think);
    }
    return 0;
}

// Where an object's frame is in the world
inline Vector3 HLC_GetWorldPosition(const GameObject* a_object) {
    Transform matrix = *reinterpret_cast<const Transform*>(RwFrameGetLTM(a_object->m_frame));
    return Vector3(matrix.m_pos.x, matrix.m_pos.y, matrix.m_pos.z);
}

// RenderWare's matrix, aligned wherever it's made
struct HLCAlignedMatrix : public RwMatrixTag {
    HLCAlignedMatrix(const RwMatrixTag& a_matrix) : RwMatrixTag(a_matrix) {}
} __attribute__((aligned(16)));

#endif
