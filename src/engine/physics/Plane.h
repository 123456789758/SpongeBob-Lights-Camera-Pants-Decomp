#ifndef ENGINE_PLANE_H
#define ENGINE_PLANE_H

// The file name is made up (the original's isn't known).
// The plane, and finding the best object of a list. That the two share a header shows in the
// order of the code in the files that use both. The names are made up; unknown things keep their
// address names.

#include "engine/EngineTypes.h"
#include "engine/objects/GameObjectHandle.h"

// SIDE_ flags: Plane::ClassifyPoints' result
enum { SIDE_FRONT = 1, SIDE_BEHIND = 2 };

// A plane: the normal and distance
struct Plane {
    // 0x8006167C
    Plane() {}
    // 0x800111A8
    ~Plane() {}
    // The plane through a_point with normal a_normal
    Plane(const Vector3& a_normal, const Vector3& a_point) {
        m_distance = Dot(a_normal, a_point);
        m_normal = a_normal;
    }
    // Sets the plane to the one through a_point with normal a_normal
    void Set(const Vector3& a_normal, const Vector3& a_point) {
        m_normal = a_normal;
        m_distance = Dot(a_normal, a_point);
    }
    // How far a_point is in front of the plane
    float DistanceTo(const Vector3& a_point) const { return Dot(m_normal, a_point) - m_distance; }
    // Which sides of the plane the a_count points are, more than a_epsilon away: SIDE_ flags, 0 if
    // all are on it (PlaneMath.cpp)
    int ClassifyPoints(const Vector3* a_points, int a_count, float a_epsilon) const;
    // Clips the polygon a_in (a_count vertices) by the plane into a_out; how many vertices are left
    // (PlaneMath.cpp)
    int ClipPolygon(const Vector3* a_in, int a_count, Vector3* a_out) const;

    /* 0x00 */ Vector3 m_normal;
    /* 0x0C */ float m_distance;
};

// Sets the plane to the one through a_point with normal a_normal
inline void SetPlaneThrough(Plane* a_plane, Vector3* a_normal, const Vector3& a_point) {
    a_plane->m_distance = a_normal->x * a_point.x + a_normal->y * a_point.y + a_normal->z * a_point.z;
    a_plane->m_normal = *a_normal;
}

// Whether a_first is the smaller (JJBot.cpp)
bool IsSmaller(const float* a_first, const float* a_second);
// How far the object a_handle is for is from a_position (MotionUtil.cpp)
float DistanceSqToObject(const GameObjectHandle* a_handle, const Vector3* a_position);

template <class T, class Key, class Context>
GameObjectHandle FindBest(const Array<T>& a_list, Key a_key,
                          float (*a_score)(const GameObjectHandle*, Key),
                          bool (*a_better)(const float*, const float*),
                          bool (*a_filter)(const GameObjectHandle*, Context), Context a_context,
                          float* a_bestScore);

// 0x80237FDC, 0x80242418
// The object nearest to a_position, of those the filter lets through
template <class T, class Context>
GameObjectHandle FindNearest(const Array<T>& a_list, const Vector3* a_position,
                             bool (*a_filter)(const GameObjectHandle*, Context), Context a_context) {
    return FindBest(a_list, a_position, DistanceSqToObject, IsSmaller, a_filter, a_context, 0);
}

// 0x80234A1C, 0x80234B24, 0x80238028, 0x80242464
// The object whose score for a_key is the best (as a_better says), of those the filter lets through.
// Its score goes to a_bestScore
template <class T, class Key, class Context>
GameObjectHandle FindBest(const Array<T>& a_list, Key a_key,
                          float (*a_score)(const GameObjectHandle*, Key),
                          bool (*a_better)(const float*, const float*),
                          bool (*a_filter)(const GameObjectHandle*, Context), Context a_context,
                          float* a_bestScore) {
    GameObjectHandle best;
    float bestSoFar;
    for (unsigned int i = 0; i < a_list.m_size; i++) {
        GameObjectHandle handle = a_list[i];
        if (a_filter == 0 || a_filter(&handle, a_context)) {
            float score = a_score(&handle, a_key);
            if (best.m_value == 0 || a_better(&score, &bestSoFar)) {
                best = handle;
                bestSoFar = score;
            }
        }
    }
    if (best.m_value != 0 && a_bestScore != 0) {
        *a_bestScore = bestSoFar;
    }
    return best;
}

// How far along a_direction the line from a_point meets the plane; false if it runs along it
inline bool IntersectPlane(const Plane& a_plane, const Vector3& a_point, const Vector3& a_direction,
                           float& a_distance) {
    float slope = Dot(a_plane.m_normal, a_direction);
    if (fabsf(slope) < 1e-6f) {
        return false;
    }
    a_distance = -((Dot(a_plane.m_normal, a_point) - a_plane.m_distance) / slope);
    return true;
}

#endif
