#ifndef ENGINE_COLLISIONMESH_H
#define ENGINE_COLLISIONMESH_H

// The file name is made up (the original's isn't known).
// The collidable mesh placed by a transform (CollisionMesh.cpp). The names are made up; unknown
// things keep their address names.

#include "engine/physics/CollisionMeshData.h"
#include "engine/physics/Transform.h"

// KIND_MESH: collision mesh data and the transform it is placed by
class CollisionMesh : public CollisionObject {
public:
    virtual bool MoveTo(const Vector3* a_position);
    virtual bool CastSegment(const Vector3* a_start, const Vector3* a_end, CollisionHit* a_hit);
    virtual bool CastSphere(const Vector3* a_start, const Vector3* a_end, CollisionHit* a_hit, float a_radius);
    virtual bool CastBox(const Vector3* a_start, const Vector3* a_end, const Vector3* a_extent,
                         CollisionHit* a_hit);
    virtual bool GetPolygon(int a_index, CollisionPolygon* a_polygon) const;
    virtual void Place(const Transform* a_transform);
    virtual void DebugDraw(void* a_color);
    virtual void SetCenter(const Vector3* a_center);
    CollisionMesh();
    virtual ~CollisionMesh();
    virtual bool TestSegment(const Vector3* a_start, const Vector3* a_end, void* a_triangles);
    virtual bool TestSphere(float* a_point, void* a_triangles, float a_radius);
    virtual bool TestBox(const Vector3* a_center, const Vector3* a_extent, void* a_triangles);

    // Sets the mesh data (only while the mesh is in no world)
    bool SetData(CollisionMeshData* a_data);
    // Places the mesh by a_transform (only while it is in no world)
    bool SetTransform(const Transform* a_transform);

    /* 0xA0 */ Transform m_transform;  // mesh to world
    /* 0xE0 */ Transform m_inverse;
    /* 0x120 */ Vector3 m_centerOffset;  // the mesh's center relative to its position
    /* 0x12C */ CollisionMeshData* m_data;
};

#endif
