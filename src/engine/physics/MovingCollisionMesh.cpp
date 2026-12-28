// The file name is made up (the original's isn't known).
// The moving mesh: a mesh that also keeps where it's going, so its box covers both places
// (CollisionObject.h). The names are made up; unknown things keep their address names.
// .sdata2 also gets <math.h>'s unused weak sqrtf constants.

#include "engine/physics/CollisionWorld.h"
#include "engine/physics/Transform.h"
#include "engine/physics/MovingCollisionMesh.h"
#include "engine/physics/CollisionGeometry.h"

// In this file the vector's default constructor is known (and inlined)
inline Vector3::Vector3() {}

// A vector as the geometry functions take it
#define VEC(vector) ((const Vector3Inline*)(vector))

// The smaller and larger of two floats. Not Lesser and Greater, which change the code here.
static inline float MinOf(float a_first, float a_second) {
    return a_second < a_first ? a_second : a_first;
}
static inline float MaxOf(float a_first, float a_second) {
    return a_second > a_first ? a_second : a_first;
}

// 0x8000B398
MovingCollisionMesh::MovingCollisionMesh() {
    m_targetTransform.m_flags = 0;
    m_targetInverse.m_flags = 0;
    m_kind = KIND_MOVING_MESH;
    m_pushes = 0;
}

// 0x8000B3EC
MovingCollisionMesh::~MovingCollisionMesh() {}

// 0x8000B44C
void MovingCollisionMesh::GetSweptBounds(Vector3* a_center, Vector3* a_extent) {
    Vector3 targetCenter;
    TransformPoint(&targetCenter, &m_data->m_center, &m_targetTransform);
    Vector3Inline targetExtent;
    GetRotatedExtent(VEC(&m_data->m_extent), (const float(*)[4])&m_targetTransform, &targetExtent);
    Vector3 extent = m_extent;
    float high[3];
    float low[3];
    for (int i = 0; i < 3; i++) {
        float& axisLow = low[i];
        axisLow = MinOf(targetCenter[i] - targetExtent[i], m_center[i] - extent[i]);
        float& axisHigh = high[i];
        axisHigh = MaxOf(targetCenter[i] + targetExtent[i], m_center[i] + extent[i]);
    }
    a_extent->x = high[0] - low[0];
    a_extent->y = high[1] - low[1];
    a_extent->z = high[2] - low[2];
    a_extent->x *= 0.5f;
    a_extent->y *= 0.5f;
    a_extent->z *= 0.5f;
    a_center->x = low[0] + a_extent->x;
    a_center->y = low[1] + a_extent->y;
    a_center->z = low[2] + a_extent->z;
}

// 0x8000B640
bool MovingCollisionMesh::MoveTransform(const Transform* a_transform) {
    if (m_world != 0) {
        for (int i = 0; i < 3; i++) {
            m_targetTransform.m_right[i] = a_transform->m_right[i];
            m_targetTransform.m_up[i] = a_transform->m_up[i];
            m_targetTransform.m_at[i] = a_transform->m_at[i];
            m_targetTransform.m_pos[i] = a_transform->m_pos[i];
        }
        TransformInvert(&m_targetInverse, a_transform);
        m_world->MarkMoved(this);
        return true;
    }
    return false;
}

// 0x8000B6F4
bool MovingCollisionMesh::MoveTo(const Vector3*) {
    return false;
}

// 0x8000B6FC
void MovingCollisionMesh::SetCenter(const Vector3*) {}
