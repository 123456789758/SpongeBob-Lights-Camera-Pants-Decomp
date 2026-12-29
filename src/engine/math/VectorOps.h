#ifndef ENGINE_VECTOROPS_H
#define ENGINE_VECTOROPS_H

// The file name is made up (the original's isn't known).
// Vector helpers that give their result through a pointer (FollowCameraMode.cpp has their out-of-line
// copies). The names are made up.

#include "engine/EngineTypes.h"

// 0x80051E04
// The length
inline float VectorLength(const Vector3& a_vector) {
    return sqrtf(a_vector.x * a_vector.x + a_vector.y * a_vector.y + a_vector.z * a_vector.z);
}
// 0x80051B94
// Makes it unit length (zero stays zero); returns the old length
inline float NormalizeVector(Vector3* a_vector) {
    float length = VectorLength(*a_vector);
    if (length == 0.0f) {
        a_vector->x = a_vector->y = a_vector->z = 0.0f;
    } else {
        float scale = 1.0f / length;
        a_vector->x *= scale;
        a_vector->y *= scale;
        a_vector->z *= scale;
    }
    return length;
}
// 0x80051CE0
// a_left x a_right
inline void VectorCross(Vector3* a_out, const Vector3& a_left, const Vector3& a_right) {
    a_out->x = a_left.y * a_right.z - a_left.z * a_right.y;
    a_out->y = a_left.z * a_right.x - a_left.x * a_right.z;
    a_out->z = a_left.x * a_right.y - a_left.y * a_right.x;
}
// 0x80051D20
// a_left + a_right
inline void VectorAdd(Vector3* a_out, const Vector3& a_left, const Vector3& a_right) {
    a_out->x = a_left.x + a_right.x;
    a_out->y = a_left.y + a_right.y;
    a_out->z = a_left.z + a_right.z;
}
// 0x80051D54
// Adds a_offset * a_scale
inline void VectorScaleAdd(Vector3* a_vector, const Vector3& a_offset, float a_scale) {
    a_vector->x = a_offset.x * a_scale + a_vector->x;
    a_vector->y = a_offset.y * a_scale + a_vector->y;
    a_vector->z = a_offset.z * a_scale + a_vector->z;
}
// 0x80051D88
// a_left - a_right
inline void VectorSubtract(Vector3* a_out, const Vector3& a_left, const Vector3& a_right) {
    a_out->x = a_left.x - a_right.x;
    a_out->y = a_left.y - a_right.y;
    a_out->z = a_left.z - a_right.z;
}
// 0x80051A6C
// The distance between two points
inline float VectorDistance(const Vector3& a_from, const Vector3& a_to) {
    return sqrtf((a_from - a_to).LengthSquared());
}
// 0x80051DBC
// Divides by a_length (the vector's length)
inline void VectorDivide(Vector3* a_vector, float a_length) {
    //! @bug: no return here, so a zero length gives 0 times infinity (NaN). Nothing uses this: its
    //! one caller checks the length first
    if (a_length == 0.0f) {
        a_vector->x = a_vector->y = a_vector->z = 0.0f;
#if AVOID_UB || FIX_BUGS
        return;
#endif
    }
    float scale = 1.0f / a_length;
    a_vector->x *= scale;
    a_vector->y *= scale;
    a_vector->z *= scale;
}
// 0x80051F08
// a_fraction of the way from a_from to a_to
inline void VectorLerp(Vector3* a_out, const Vector3& a_from, const Vector3& a_to,
                       float a_fraction) {
    a_out->x = a_fraction * (a_to.x - a_from.x) + a_from.x;
    a_out->y = a_fraction * (a_to.y - a_from.y) + a_from.y;
    a_out->z = a_fraction * (a_to.z - a_from.z) + a_from.z;
}
// 0x80051F48
// Adds a_offset
inline void VectorAccumulate(Vector3* a_vector, const Vector3& a_offset) {
    a_vector->x += a_offset.x;
    a_vector->y += a_offset.y;
    a_vector->z += a_offset.z;
}

#endif
