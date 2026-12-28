// The file name is made up (the original's isn't known).
// The collidable that tests against collision mesh data as it is, in world space (CollisionObject.h).
// The names are made up; unknown things keep their address names.

#include "engine/physics/CollisionObject.h"
#include "engine/physics/CollisionMeshData.h"
#include "engine/physics/StaticCollisionMesh.h"

// 0x8000B700
StaticCollisionMesh::StaticCollisionMesh() {
    m_kind = KIND_STATIC_MESH;
    m_data = 0;
}

// 0x8000B74C
StaticCollisionMesh::~StaticCollisionMesh() {
    if (m_data != 0) {
        m_data->Release();
    }
}

// 0x8000B7C0
bool StaticCollisionMesh::SetData(CollisionMeshData* a_data) {
    if (m_world == 0) {
        if (m_data != 0) {
            m_data->Release();
        }
        m_data = a_data;
        if (m_data != 0) {
            m_data->AddRef();
            m_center = m_data->m_center;
            m_extent = m_data->m_extent;
        }
        return true;
    }
    return false;
}

// 0x8000B868
bool StaticCollisionMesh::TestSegment(const Vector3* a_start, const Vector3* a_end,
                                      void* a_triangles) {
    return m_data->TestSegment(a_start, a_end, a_triangles);
}

// 0x8000B88C
bool StaticCollisionMesh::TestSphere(float* a_point, void* a_triangles, float a_radius) {
    return m_data->TestSphere((const Vector3*)a_point, a_triangles, a_radius);
}

// 0x8000B8B0
bool StaticCollisionMesh::TestBox(const Vector3* a_center, const Vector3* a_extent,
                                  void* a_triangles) {
    return m_data->TestBox(a_center, a_extent, a_triangles);
}

// 0x8000B8D4
bool StaticCollisionMesh::CastSegment(const Vector3* a_start, const Vector3* a_end,
                                      CollisionHit* a_hit) {
    a_hit->m_object = this;
    return m_data->CastSegment(a_start, a_end, a_hit);
}

// 0x8000B8FC
bool StaticCollisionMesh::CastSphere(const Vector3* a_start, const Vector3* a_end,
                                     CollisionHit* a_hit, float a_radius) {
    a_hit->m_object = this;
    return m_data->CastSphere(a_start, a_end, a_hit, a_radius);
}

// 0x8000B924
bool StaticCollisionMesh::CastBox(const Vector3* a_start, const Vector3* a_end,
                                  const Vector3* a_extent, CollisionHit* a_hit) {
    a_hit->m_object = this;
    return m_data->CastBox(a_start, a_end, a_extent, a_hit);
}

// 0x8000B94C
bool StaticCollisionMesh::GetPolygon(int a_index, CollisionPolygon* a_polygon) const {
    return m_data->GetPolygon(a_index, a_polygon);
}

// 0x8000B970
void StaticCollisionMesh::DebugDraw(void*) {}

// 0x8000B974
bool StaticCollisionMesh::MoveTo(const Vector3*) {
    return false;
}
