#ifndef ENGINE_MOVEHELPERS_H
#define ENGINE_MOVEHELPERS_H

// The file name is made up (the original's isn't known).
// Inline helpers shared by the movement parts; PlaceObject by others too. The names are made up.

#include "engine/objects/GameObject.h"
#include "engine/math/Quaternion.h"
#include "engine/physics/CollisionObject.h"

static inline void PlaceObject(GameObject* a_object, RwMatrixTag* a_matrix) {
    a_matrix->flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(a_object->m_frame, a_matrix, 0);
}

static inline void MultiplyQuat(RtQuat* a_quat, const RtQuat* a_by) {
    float quatX = a_quat->imag.x;
    float quatW = a_quat->real;
    float quatZ = a_quat->imag.z;
    float quatY = a_quat->imag.y;
    a_quat->imag.x = quatW * a_by->imag.x + quatX * a_by->real + quatY * a_by->imag.z - quatZ * a_by->imag.y;
    a_quat->imag.y = quatW * a_by->imag.y - quatX * a_by->imag.z + quatY * a_by->real + quatZ * a_by->imag.x;
    a_quat->imag.z = quatW * a_by->imag.z + quatX * a_by->imag.y - quatY * a_by->imag.x + quatZ * a_by->real;
    a_quat->real = quatW * a_by->real - quatX * a_by->imag.x - quatY * a_by->imag.y - quatZ * a_by->imag.z;
}

static inline bool HasFlag(const CollisionObject* a_collision, int a_flag) {
    return (a_collision->m_moveFlags & a_flag) == a_flag;
}

#endif
