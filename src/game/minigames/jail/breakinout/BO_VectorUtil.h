#ifndef GAME_BO_VECTORUTIL_H
#define GAME_BO_VECTORUTIL_H

// Breakin' Out: where a line meets a plane, for several of its files.
// The file name is made up (the original's isn't known). The names are made up.

#include "engine/physics/Plane.h"
#include "engine/math/VectorSet.h"
#include <math.h>

// Where the line from a_position along a_direction meets the plane (false if it runs along it).
// Not Plane.h's IntersectPlane, which changes the code here.
static inline bool BO_HitPlane(const Vector3& a_position, const Vector3& a_direction,
                               const Plane& a_plane, float* a_time) {
    float denominator = Dot(a_plane.m_normal, a_direction);
    if (fabsf(denominator) < 0.000001f) {
        return false;
    }
    *a_time = -((Dot(a_plane.m_normal, a_position) - a_plane.m_distance) / denominator);
    return true;
}

#endif
