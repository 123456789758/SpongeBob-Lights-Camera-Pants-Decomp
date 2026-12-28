#ifndef ENGINE_POINTONLINE_H
#define ENGINE_POINTONLINE_H

// The file name is made up (the original's isn't known).
// Points along a line, for the collision tests. The names are made up.

#include "engine/EngineTypes.h"

// The point a_fraction of the way from a_from to a_to
inline void LerpPoint(Vector3* a_out, const Vector3* a_from, const Vector3* a_to, float a_fraction) {
    a_out->x = a_fraction * (a_to->x - a_from->x) + a_from->x;
    a_out->y = a_fraction * (a_to->y - a_from->y) + a_from->y;
    a_out->z = a_fraction * (a_to->z - a_from->z) + a_from->z;
}

// The point a_time times a_delta from a_start
inline void PointAlong(Vector3* a_out, const Vector3* a_start, const Vector3* a_delta, float a_time) {
    a_out->x = a_delta->x * a_time + a_start->x;
    a_out->y = a_delta->y * a_time + a_start->y;
    a_out->z = a_delta->z * a_time + a_start->z;
}

#endif
