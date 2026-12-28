#ifndef ENGINE_STATICCOLLISIONMESH_H
#define ENGINE_STATICCOLLISIONMESH_H

// The file name is made up (the original's isn't known).
// The collidable mesh in world space (StaticCollisionMesh.cpp). The names are made up; unknown
// things keep their address names.

#include "engine/physics/CollisionMeshData.h"

// KIND_STATIC_MESH: collision mesh data used as it is
class StaticCollisionMesh : public CollisionObject {
public:
    StaticCollisionMesh();
    virtual ~StaticCollisionMesh();
    virtual bool MoveTo(const Vector3* a_position);
    virtual bool TestSegment(const Vector3* a_start, const Vector3* a_end, void* a_triangles);
    virtual bool TestSphere(float* a_point, void* a_triangles, float a_radius);
    virtual bool TestBox(const Vector3* a_center, const Vector3* a_extent, void* a_triangles);
    virtual bool CastSegment(const Vector3* a_start, const Vector3* a_end, CollisionHit* a_hit);
    virtual bool CastSphere(const Vector3* a_start, const Vector3* a_end, CollisionHit* a_hit, float a_radius);
    virtual bool CastBox(const Vector3* a_start, const Vector3* a_end, const Vector3* a_extent,
                         CollisionHit* a_hit);
    virtual bool GetPolygon(int a_index, CollisionPolygon* a_polygon) const;
    virtual void DebugDraw(void* a_color);

    // Sets the mesh data, and the box from it (only while the object is in no world)
    bool SetData(CollisionMeshData* a_data);

    /* 0xA0 */ CollisionMeshData* m_data;
};

#endif
