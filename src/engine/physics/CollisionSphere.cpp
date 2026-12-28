// The file name is made up (the original's isn't known).
// The sphere: a collidable tested as a sphere around the base's center (CollisionObject.h). The
// names are made up; unknown things keep their address names.
// .sdata2 also gets <math.h>'s unused weak sqrtf constants.

#include "engine/physics/CollisionObject.h"
#include "engine/physics/CollisionSphere.h"
#include "engine/physics/SphereTests.h"
#include "engine/physics/CollisionGeometry.h"
#include "engine/physics/PointOnLine.h"

// Draws an object's sphere (set by whoever can draw; NULL otherwise)
extern void (*g_drawSphere)(const Vector3* center, void* arg, float radius);

// The object's center, a vector, and a hit's normal and point, as the geometry functions take them
#define CENTER ((const Vector3Inline*)&m_center)
#define VEC(vector) ((const Vector3Inline*)(vector))
#define NORMAL ((Vector3Inline*)&a_hit->m_normal)
#define POINT ((Vector3Inline*)&a_hit->m_point)

// 0x8000B97C
CollisionSphere::CollisionSphere() {
    m_kind = KIND_SPHERE;
}

// 0x8000B9C0
CollisionSphere::~CollisionSphere() {}

// 0x8000BA20
bool CollisionSphere::SetRadius(float a_radius) {
    if (m_world == 0) {
        m_radius = a_radius;
        m_extent.x = m_extent.y = m_extent.z = m_radius;
        return true;
    }
    return false;
}

// 0x8000BA50
bool CollisionSphere::TestSegment(const Vector3* a_start, const Vector3* a_end, void*) {
    return SphereTouchesSegment(CENTER, m_radius, VEC(a_start), VEC(a_end));
}

// 0x8000BA78
bool CollisionSphere::TestSphere(float* a_point, void*, float a_radius) {
    return SpheresOverlap(CENTER, m_radius, a_point, a_radius);
}

// 0x8000BAA4
bool CollisionSphere::TestBox(const Vector3* a_center, const Vector3* a_extent,
                              void*) {
    return SphereTouchesBox(&m_center.x, &a_center->x, &a_extent->x, m_radius);
}

// 0x8000BACC
bool CollisionSphere::TestOrientedBox(const OrientedBox* a_box, void*) {
    return SphereTouchesOrientedBox(m_radius, CENTER, a_box);
}

// 0x8000BAF4
bool CollisionSphere::CastSegment(const Vector3* a_start, const Vector3* a_end,
                                  CollisionHit* a_hit) {
    if (SegmentHitsSphere(CENTER, VEC(a_start), VEC(a_end), &a_hit->m_fraction, POINT, m_radius)) {
        a_hit->m_triangle = -1;
        a_hit->m_object = this;
        return true;
    }
    return false;
}

// 0x8000BB5C
bool CollisionSphere::CastSphere(const Vector3* a_start, const Vector3* a_end,
                                 CollisionHit* a_hit, float a_radius) {
    if (SweepSphereSphere(CENTER, CENTER, VEC(a_start), VEC(a_end), &a_hit->m_fraction, POINT, m_radius, a_radius)) {
        a_hit->m_normal.x = a_hit->m_point.x - m_center.x;
        a_hit->m_normal.y = a_hit->m_point.y - m_center.y;
        a_hit->m_normal.z = a_hit->m_point.z - m_center.z;
        float length = sqrtf(a_hit->m_normal.x * a_hit->m_normal.x + a_hit->m_normal.y * a_hit->m_normal.y +
                             a_hit->m_normal.z * a_hit->m_normal.z);
        if (length == 0.0f) {
            a_hit->m_normal.x = a_hit->m_normal.y = a_hit->m_normal.z = 0.0f;
        } else {
            float inverse = 1.0f / length;
            a_hit->m_normal.x *= inverse;
            a_hit->m_normal.y *= inverse;
            a_hit->m_normal.z *= inverse;
        }
        a_hit->m_triangle = -1;
        a_hit->m_object = this;
        return true;
    }
    return false;
}

// 0x8000BD44
bool CollisionSphere::CastBox(const Vector3* a_start, const Vector3* a_end,
                              const Vector3* a_extent, CollisionHit* a_hit) {
    Vector3Inline move(a_start->x - a_end->x, a_start->y - a_end->y, a_start->z - a_end->z);
    if (SweepSphereBox(CENTER, &move, VEC(a_start), VEC(a_extent), &a_hit->m_fraction, NORMAL, m_radius)) {
        a_hit->m_normal.x = -a_hit->m_normal.x;
        a_hit->m_normal.y = -a_hit->m_normal.y;
        a_hit->m_normal.z = -a_hit->m_normal.z;
        LerpPoint(&a_hit->m_point, a_start, a_end, a_hit->m_fraction);
        a_hit->m_triangle = -1;
        a_hit->m_object = this;
        return true;
    }
    return false;
}

// 0x8000BE60
void CollisionSphere::DebugDraw(void* a_color) {
    g_drawSphere(&m_center, a_color, m_radius);
}
