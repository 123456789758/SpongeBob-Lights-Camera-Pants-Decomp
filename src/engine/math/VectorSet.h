#ifndef ENGINE_VECTORSET_H
#define ENGINE_VECTORSET_H

// The file name is made up (the original's isn't known).
// Setting, combining, comparing and copying vectors component by component. The names are made up.

#include "engine/EngineTypes.h"

inline void SetVector(Vector3& a_out, float a_x, float a_y, float a_z) {
    a_out.x = a_x;
    a_out.y = a_y;
    a_out.z = a_z;
}

inline void SetVector(Vector3& a_out, const Vector3& a_vector) {
    SetVector(a_out, a_vector.x, a_vector.y, a_vector.z);
}

// a_first + a_second
inline void SetSum(Vector3& a_out, const Vector3& a_first, const Vector3& a_second) {
    SetVector(a_out, a_first.x + a_second.x, a_first.y + a_second.y, a_first.z + a_second.z);
}

// a_first - a_second
inline void SetDifference(Vector3& a_out, const Vector3& a_first, const Vector3& a_second) {
    SetVector(a_out, a_first.x - a_second.x, a_first.y - a_second.y, a_first.z - a_second.z);
}

// a_vector * a_scale
inline void SetScaled(Vector3& a_out, const Vector3& a_vector, float a_scale) {
    SetVector(a_out, a_vector.x * a_scale, a_vector.y * a_scale, a_vector.z * a_scale);
}

// Adds a_vector * a_scale
inline void AddScaled(Vector3& a_point, const Vector3& a_vector, float a_scale) {
    a_point.x += a_vector.x * a_scale;
    a_point.y += a_vector.y * a_scale;
    a_point.z += a_vector.z * a_scale;
}

// a_left x a_right
inline void SetCross(Vector3& a_out, const Vector3& a_left, const Vector3& a_right) {
    SetVector(a_out, a_left.y * a_right.z - a_left.z * a_right.y, a_left.z * a_right.x - a_left.x * a_right.z,
              a_left.x * a_right.y - a_left.y * a_right.x);
}

inline Vector3 CrossProduct(const Vector3& a_left, const Vector3& a_right) {
    Vector3 result;
    result.x = a_left.y * a_right.z - a_left.z * a_right.y;
    result.y = a_left.z * a_right.x - a_left.x * a_right.z;
    result.z = a_left.x * a_right.y - a_left.y * a_right.x;
    return result;
}

// The point a_fraction of the way from a_from to a_to
inline void SetLerp(Vector3& a_out, const Vector3& a_from, const Vector3& a_to, float a_fraction) {
    a_out.x = a_fraction * (a_to.x - a_from.x) + a_from.x;
    a_out.y = a_fraction * (a_to.y - a_from.y) + a_from.y;
    a_out.z = a_fraction * (a_to.z - a_from.z) + a_from.z;
}

inline Vector3 LerpedVector(const Vector3& a_from, const Vector3& a_to, float a_fraction) {
    Vector3 result;
    result.x = a_fraction * (a_to.x - a_from.x) + a_from.x;
    result.y = a_fraction * (a_to.y - a_from.y) + a_from.y;
    result.z = a_fraction * (a_to.z - a_from.z) + a_from.z;
    return result;
}

inline void SetZeroVector(Vector3& a_vector) {
    a_vector.x = 0.0f;
    a_vector.y = 0.0f;
    a_vector.z = 0.0f;
}

// Copies a vector taken by value
inline void AssignVector(Vector3& a_out, Vector3 a_vector) {
    a_out.x = a_vector.x;
    a_out.y = a_vector.y;
    a_out.z = a_vector.z;
}

// A Vector3 into one of RenderWare's
inline void CopyToRw(RwV3d& a_out, const Vector3& a_vector) {
    a_out.x = a_vector.x;
    a_out.y = a_vector.y;
    a_out.z = a_vector.z;
}

// Compared member by member
inline bool IsSameVector(const Vector3& a_first, const Vector3& a_second) {
    return a_first.x == a_second.x && a_first.y == a_second.y && a_first.z == a_second.z;
}

inline bool IsDifferentVector(const Vector3& a_first, const Vector3& a_second) {
    return a_first.x != a_second.x || a_first.y != a_second.y || a_first.z != a_second.z;
}

#endif
