#ifndef ENGINE_COLLISIONSPHERE_H
#define ENGINE_COLLISIONSPHERE_H

// The file name is made up (the original's isn't known).
// The collidable sphere (CollisionSphere.cpp). The names are made up; unknown things keep their
// address names.

#include "engine/physics/CollisionObject.h"

// The base's center and a radius
class CollisionSphere : public CollisionObject {
public:
    CollisionSphere();
    virtual ~CollisionSphere();
    virtual bool TestSegment(const Vector3* a_start, const Vector3* a_end, void* a_triangles);
    virtual bool TestSphere(float* a_point, void* a_triangles, float a_radius);
    virtual bool TestBox(const Vector3* a_center, const Vector3* a_extent, void* a_triangles);
    virtual bool TestOrientedBox(const OrientedBox* a_box, void* a_triangles);
    virtual bool CastSegment(const Vector3* a_start, const Vector3* a_end, CollisionHit* a_hit);
    virtual bool CastSphere(const Vector3* a_start, const Vector3* a_end, CollisionHit* a_hit, float a_radius);
    virtual bool CastBox(const Vector3* a_start, const Vector3* a_end, const Vector3* a_extent,
                         CollisionHit* a_hit);
    virtual void DebugDraw(void* a_color);

    // Sets the radius (only while the sphere is in no world)
    bool SetRadius(float a_radius);

    /* 0xA0 */ float m_radius;
};

#endif
