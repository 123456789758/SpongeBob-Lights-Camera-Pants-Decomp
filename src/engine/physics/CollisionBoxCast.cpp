// The file name is made up (the original's isn't known).
// The box's segment and sweep tests (CollisionObject.h). The names are made up; unknown things keep
// their address names.

#include "engine/physics/CollisionObject.h"
#include "engine/physics/CollisionBox.h"
#include "engine/physics/CollisionGeometry.h"
#include "engine/physics/PointOnLine.h"

// Draws an object's box (set by whoever can draw; NULL otherwise)
extern void (*g_drawBox)(const Vector3* center, const Vector3* extent, void* arg,
                         CollisionObject* object);

// The object's center and half extents, and a hit's normal and point, as the geometry functions take
// them
#define CENTER ((const Vector3Inline*)&m_center)
#define EXTENT ((const Vector3Inline*)&m_extent)
#define NORMAL ((Vector3Inline*)&a_hit->m_normal)
#define POINT ((Vector3Inline*)&a_hit->m_point)

// 0x8000A870
bool CollisionBox::CastSegment(const Vector3* a_start, const Vector3* a_end, CollisionHit* a_hit) {
    if (SegmentHitsBox(CENTER, EXTENT, (const Vector3Inline*)a_start, (const Vector3Inline*)a_end,
                       &a_hit->m_fraction)) {
        LerpPoint(&a_hit->m_point, a_start, a_end, a_hit->m_fraction);
        GetBoxNormal(CENTER, EXTENT, POINT, NORMAL);
        a_hit->m_triangle = -1;
        a_hit->m_object = this;
        return true;
    }
    return false;
}

// 0x8000A948
bool CollisionBox::CastSphere(const Vector3* a_start, const Vector3* a_end, CollisionHit* a_hit,
                              float a_radius) {
    Vector3Inline move(a_end->x - a_start->x, a_end->y - a_start->y, a_end->z - a_start->z);
    if (SweepSphereBox((const Vector3Inline*)a_start, &move, CENTER, EXTENT, &a_hit->m_fraction, NORMAL, a_radius)) {
        LerpPoint(&a_hit->m_point, a_start, a_end, a_hit->m_fraction);
        a_hit->m_triangle = -1;
        a_hit->m_object = this;
        return true;
    }
    return false;
}

// 0x8000AA40
bool CollisionBox::CastBox(const Vector3* a_start, const Vector3* a_end, const Vector3* a_extent,
                           CollisionHit* a_hit) {
    if (SweepBoxBox((const Vector3Inline*)a_start, (const Vector3Inline*)a_end, (const Vector3Inline*)a_extent,
                    CENTER, CENTER, EXTENT, &a_hit->m_fraction)) {
        LerpPoint(&a_hit->m_point, a_start, a_end, a_hit->m_fraction);
        Vector3Inline move(a_end->x - a_start->x, a_end->y - a_start->y, a_end->z - a_start->z);
        GetPushNormal(POINT, (const Vector3Inline*)a_extent, CENTER, EXTENT, &move, NORMAL);
        a_hit->m_triangle = -1;
        a_hit->m_object = this;
        return true;
    }
    return false;
}

// 0x8000AB20
void CollisionBox::DebugDraw(void* a_color) {
    g_drawBox(&m_center, &m_extent, a_color, this);
}
