// The file name is made up (the original's isn't known).
// The collidable that tests against collision mesh data placed by a transform (CollisionObject.h).
// The names are made up; unknown things keep their address names.

#include "engine/physics/CollisionObject.h"
#include "engine/physics/Transform.h"
#include "engine/physics/CollisionMeshData.h"
#include "engine/physics/CollisionMesh.h"
#include "engine/physics/CollisionGeometry.h"

// In this file the vector's default constructor is known (and inlined)
inline Vector3::Vector3() {}

// A vector as the geometry functions take it
#define VEC(vector) ((const Vector3Inline*)(vector))

// 0x8000AB58
CollisionMesh::CollisionMesh() {
    m_transform.m_flags = 0;
    m_inverse.m_flags = 0;
    m_kind = KIND_MESH;
    m_data = 0;
    m_centerOffset.x = m_centerOffset.y = m_centerOffset.z = 0.0f;
}

// 0x8000ABBC
CollisionMesh::~CollisionMesh() {
    if (m_data != 0) {
        m_data->Release();
    }
}

// 0x8000AC30
bool CollisionMesh::TestSegment(const Vector3* a_start, const Vector3* a_end,
                                void* a_triangles) {
    Vector3 localStart;
    Vector3 localEnd;
    TransformPoint(&localStart, a_start, &m_inverse);
    TransformPoint(&localEnd, a_end, &m_inverse);
    return m_data->TestSegment(&localStart, &localEnd, a_triangles);
}

// 0x8000AD1C
bool CollisionMesh::TestSphere(float*, void*, float) {
    return false;
}

// 0x8000AD24
bool CollisionMesh::TestBox(const Vector3* a_center, const Vector3* a_extent,
                            void* a_triangles) {
    return m_data->TestPlacedBox(a_center, a_extent, &m_transform, &m_inverse, a_triangles);
}

// 0x8000AD58
bool CollisionMesh::CastSegment(const Vector3* a_start, const Vector3* a_end,
                                CollisionHit* a_hit) {
    Vector3 localStart;
    Vector3 localEnd;
    TransformPoint(&localStart, a_start, &m_inverse);
    TransformPoint(&localEnd, a_end, &m_inverse);
    if (m_data->CastSegment(&localStart, &localEnd, a_hit)) {
        RotateVector(&a_hit->m_normal, &m_transform);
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
        TransformInPlace(&a_hit->m_point, &m_transform);
        a_hit->m_object = this;
        return true;
    }
    return false;
}

// 0x8000B08C
bool CollisionMesh::CastSphere(const Vector3* a_start, const Vector3* a_end,
                               CollisionHit* a_hit, float a_radius) {
    a_hit->m_object = this;
    return m_data->CastPlacedSphere(a_start, a_end, a_hit, &m_transform, &m_inverse, a_radius);
}

// 0x8000B0BC
bool CollisionMesh::CastBox(const Vector3* a_start, const Vector3* a_end,
                            const Vector3* a_extent, CollisionHit* a_hit) {
    a_hit->m_object = this;
    return m_data->CastPlacedBox(a_start, a_end, a_extent, a_hit, &m_transform, &m_inverse);
}

// 0x8000B0EC
bool CollisionMesh::GetPolygon(int a_index, CollisionPolygon* a_polygon) const {
    return m_data->GetPlacedPolygon(a_index, a_polygon, &m_transform);
}

// 0x8000B118
bool CollisionMesh::SetData(CollisionMeshData* a_data) {
    if (m_world == 0) {
        if (m_data != 0) {
            m_data->Release();
        }
        m_data = a_data;
        if (m_data != 0) {
            m_data->AddRef();
        }
        return true;
    }
    return false;
}

// 0x8000B188
bool CollisionMesh::SetTransform(const Transform* a_transform) {
    if (m_world == 0) {
        Place(a_transform);
        return true;
    }
    return false;
}

// 0x8000B1CC
void CollisionMesh::Place(const Transform* a_transform) {
    m_transform = *a_transform;
    TransformInvert(&m_inverse, &m_transform);
    TransformPoint(&m_center, &m_data->m_center, &m_transform);
    Vector3Inline position = m_transform.m_pos;
    m_centerOffset.x = m_center.x - position.x;
    m_centerOffset.y = m_center.y - position.y;
    m_centerOffset.z = m_center.z - position.z;
    GetRotatedExtent(VEC(&m_data->m_extent), (const float(*)[4])&m_transform, (Vector3Inline*)&m_extent);
}

// 0x8000B358
void CollisionMesh::DebugDraw(void* a_color) {
    if (m_data != 0) {
        m_data->DebugDraw((const PackedColor*)a_color, &m_transform);
    }
}

// 0x8000B38C
bool CollisionMesh::MoveTo(const Vector3*) {
    return false;
}

// 0x8000B394
void CollisionMesh::SetCenter(const Vector3*) {}
