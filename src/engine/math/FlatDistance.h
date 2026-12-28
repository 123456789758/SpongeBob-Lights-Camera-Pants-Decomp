#ifndef ENGINE_FLATDISTANCE_H
#define ENGINE_FLATDISTANCE_H

// The file name is made up (the original's isn't known).
// Lengths and distances along the floor, with the height left out. The names are made up.

#include "engine/EngineTypes.h"

inline float FlatLength(const Vector3& a_vector) {
    return sqrtf(a_vector.x * a_vector.x + a_vector.z * a_vector.z);
}

inline float FlatLength(float a_x, float a_z) {
    return sqrtf(a_x * a_x + a_z * a_z);
}

inline float FlatDistance(const Vector3& a_from, const Vector3& a_to) {
    float offsetX = a_from.x - a_to.x;
    float offsetZ = a_from.z - a_to.z;
    return sqrtf(offsetX * offsetX + offsetZ * offsetZ);
}

inline float FlatDistanceSquared(const Vector3& a_from, const Vector3& a_to) {
    float offsetX = a_from.x - a_to.x;
    float offsetZ = a_from.z - a_to.z;
    return offsetX * offsetX + offsetZ * offsetZ;
}

#endif
