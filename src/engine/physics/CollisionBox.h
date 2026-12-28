#ifndef ENGINE_COLLISIONBOX_H
#define ENGINE_COLLISIONBOX_H

// The file name is made up (the original's isn't known).
// The box, KIND_BOX: the base's center and half extents, tested directly.
// The names are made up; unknown things keep their address names.

#include "engine/physics/CollisionObject.h"

class CollisionBox : public CollisionObject {
public:
    CollisionBox();
    virtual ~CollisionBox();
    virtual bool TestSegment(const Vector3* a_start, const Vector3* a_end, void* a_triangles);
    virtual bool TestSphere(float* a_point, void* a_triangles, float a_radius);
    virtual bool TestBox(const Vector3* a_center, const Vector3* a_extent,
                         void* a_triangles);
    virtual bool TestOrientedBox(const OrientedBox* a_box, void* a_triangles);
    virtual bool CastSegment(const Vector3* a_start, const Vector3* a_end,
                             CollisionHit* a_hit);
    virtual bool CastSphere(const Vector3* a_start, const Vector3* a_end,
                            CollisionHit* a_hit, float a_radius);
    virtual bool CastBox(const Vector3* a_start, const Vector3* a_end,
                         const Vector3* a_extent, CollisionHit* a_hit);
    virtual void DebugDraw(void* a_color);

    // Sets the half extents (only while the box is in no world)
    bool SetExtent(const Vector3* a_extent);
};

#endif
