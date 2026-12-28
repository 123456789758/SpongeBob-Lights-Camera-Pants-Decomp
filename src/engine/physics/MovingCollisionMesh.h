#ifndef ENGINE_MOVINGCOLLISIONMESH_H
#define ENGINE_MOVINGCOLLISIONMESH_H

// The file name is made up (the original's isn't known).
// The collidable mesh that moves (MovingCollisionMesh.cpp). The names are made up; unknown things
// keep their address names.

#include "engine/physics/CollisionMesh.h"
#include "engine/physics/Transform.h"

// KIND_MOVING_MESH: a mesh that also keeps where it's going
class MovingCollisionMesh : public CollisionMesh {
public:
    MovingCollisionMesh();
    virtual ~MovingCollisionMesh();
    virtual bool MoveTo(const Vector3* a_position);
    virtual void GetSweptBounds(Vector3* a_center, Vector3* a_extent);
    virtual void SetCenter(const Vector3* a_center);

    // Moves the mesh to a_transform (only while it is in a world, which is told)
    bool MoveTransform(const Transform* a_transform);

    /* 0x130 */ bool m_pushes;  // set if it pushes what it moves into
    /* 0x134 */ int unk134;     // never used
    /* 0x138 */ int unk138;     // never used
    /* 0x13C */ int unk13C;     // never used
    /* 0x140 */ Transform m_targetTransform;
    /* 0x180 */ Transform m_targetInverse;
};

#endif
