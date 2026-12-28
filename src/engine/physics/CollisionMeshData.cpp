// The file name is made up (the original's isn't known).
// Collision mesh data: reading and writing it, and testing points, segments, boxes and spheres
// against its triangles through its tree of boxes (CollisionObject.h), and drawing them. Also arrays
// for building mesh data, whose code the original's linker dropped. The names are made up; unknown
// things keep their address names.
// This file also emits a weak copy of the vector's constructor, which the original calls in
// OrientedBoxTests.cpp.

#include <stdint.h>
#include "engine/physics/CollisionObject.h"
#include "engine/physics/Transform.h"
#include "engine/physics/CollisionMeshData.h"
#include "engine/physics/SphereTests.h"
#include "engine/physics/CollisionGeometry.h"
#include "engine/physics/CollisionMath.h"
#include "engine/physics/PointOnLine.h"

// In this file the vector's default constructor is known (and inlined)
inline Vector3::Vector3() {}

// Draws a polygon: its vertices, how many, and its color
extern void (*g_drawPolygon)(Vector3* verts, int count, PackedColor* color);

// The vertices of the polygon handed out last
static Vector3 s_polygonVertices[10];

// The vertices of the polygon handed out last, placed in the world
static Vector3 s_placedVertices[10];

// Arrays for building mesh data: its vertices, vertex indices, triangles, planes, tree nodes,
// materials and ids. The code that used them isn't in the game (the linker dropped it), but they
// are still constructed at startup.
static Array<Vector3> s_buildVertices;
static Array<unsigned short> s_buildIndices;
static Array<MeshTriangle> s_buildTriangles;
static Array<Plane> s_buildPlanes;
static Array<MeshNode> s_buildNodes;
static Array<unsigned int> s_buildMaterials;
static Array<unsigned long> s_buildIds;

// Not in the game: the linker stripped it, so it has no address. Code like it must have been here,
// since the game has this file's copies of the growing of the arrays of vectors, shorts, planes and
// longs (other files call them), and of the plane's destructor. Everything else about it is a
// guess, its name too: it adds a vertex, a vertex index, the plane through the vertex and an id
void AddBuildVertex(const Vector3& a_vertex, unsigned short a_index, const Vector3& a_normal,
                    unsigned long a_id) {
    s_buildVertices.Add(a_vertex);
    s_buildIndices.Add(a_index);
    Plane plane(a_normal, a_vertex);
    s_buildPlanes.Add(plane);
    s_buildIds.Add(a_id);
}

// This function isn't in the game either, and it's a guess: its name, arguments and body. The order
// of the arrays' functions in the file shows that something before the tree walks left the boxes'
// array push as a call, which the compiler does in a function that calls itself. So it's guessed that
// the tree of boxes over the triangles was built by such a function: this one makes the node of count
// triangles from first on, and gives back its index
int BuildNode(int a_first, int a_count) {
    int index = s_buildNodes.m_size;
    MeshNode node;
    node.m_left = -2 - a_first;
    node.m_right = -1;
    s_buildNodes.Add(node);
    if (a_count > 1) {
        int half = a_count / 2;
        s_buildNodes[index].m_left = BuildNode(a_first, half);
        s_buildNodes[index].m_right = BuildNode(a_first + half, a_count - half);
    }
    return index;
}

// a_count points placed by a_transform
static inline void TransformPoints(Vector3* a_out, const Vector3* a_in, int a_count,
                                   const Transform* a_transform) {
    while (a_count--) {
        TransformPoint(a_out, a_in, a_transform);
        a_out++;
        a_in++;
    }
}

// a_point placed by a_transform
static inline void TransformPoint(Vector3* a_out, Vector3& a_point, const Transform* a_transform) {
    a_out->x = a_point.x * a_transform->m_right.x + a_point.y * a_transform->m_up.x +
               a_point.z * a_transform->m_at.x + a_transform->m_pos.x;
    a_out->y = a_point.x * a_transform->m_right.y + a_point.y * a_transform->m_up.y +
               a_point.z * a_transform->m_at.y + a_transform->m_pos.y;
    a_out->z = a_point.x * a_transform->m_right.z + a_point.y * a_transform->m_up.z +
               a_point.z * a_transform->m_at.z + a_transform->m_pos.z;
}

// a_first - a_second
static inline void Subtract(Vector3* a_out, Vector3& a_first, Vector3& a_second) {
    a_out->x = a_first.x - a_second.x;
    a_out->y = a_first.y - a_second.y;
    a_out->z = a_first.z - a_second.z;
}

// a_pointer rounded up to a multiple of a_alignment (a power of two)
static inline char* AlignPointer(char* a_pointer, unsigned int a_alignment) {
    return (char*)(((uintptr_t)a_pointer + a_alignment - 1) & ~(a_alignment - 1));
}

// Debug switches (CollisionGeometry.cpp)
extern unsigned int g_collisionDebugFlags;

// Whether polygons can be hit from behind as well
static inline bool IsTwoSided(const MeshTriangle* a_triangle) {
    unsigned int flags = a_triangle->m_flags;
    return (g_collisionDebugFlags & COLLISION_DEBUG_TWO_SIDED) ? true : (flags & TRIANGLE_TWO_SIDED) != 0;
}

// Where along the segment (*a_fraction, 0-1) it crosses the plane, if it does
static inline bool CrossesPlane(const Plane* a_plane, const Vector3* a_start,
                                const Vector3* a_end, float* a_fraction) {
    float startDistance = a_plane->DistanceTo(*a_start);
    float endDistance = a_plane->DistanceTo(*a_end);
    if (endDistance < 0.0f) {
        if (startDistance < 0.0f) {
            return false;
        }
        *a_fraction = startDistance / (startDistance - endDistance);
        return true;
    } else {
        if (startDistance > 0.0f) {
            return false;
        }
        *a_fraction = startDistance / (startDistance - endDistance);
        return true;
    }
}

// RenderWare's stream functions (C)
extern "C" {
RwStream* RwStreamWriteReal(RwStream* stream, const float* reals, unsigned int size);
RwStream* RwStreamWriteInt32(RwStream* stream, const int* ints, unsigned int size);
RwStream* RwStreamWriteInt16(RwStream* stream, const short* ints, unsigned int size);
RwStream* RwStreamReadReal(RwStream* stream, float* reals, unsigned int size);
RwStream* RwStreamReadInt32(RwStream* stream, int* ints, unsigned int size);
RwStream* RwStreamReadInt16(RwStream* stream, short* ints, unsigned int size);
RwStream* RwStreamRead(RwStream* stream, void* bytes, unsigned int size);
RwStream* RwStreamWrite(RwStream* stream, const void* bytes, unsigned int size);
}

// 0x8000C478
CollisionMeshData::CollisionMeshData() {
    m_refCount = 1;
    m_vertexCount = 0;
    m_indexCount = 0;
    m_triangleCount = 0;
    m_planeCount = 0;
    m_nodeCount = 0;
    m_materialCount = 0;
    m_colorCount = 0;
    m_block = 0;
    m_vertices = 0;
    m_indices = 0;
    m_triangles = 0;
    m_planes = 0;
    m_nodes = 0;
    m_materials = 0;
    m_colors = 0;
}

// 0x8000C4C4
CollisionMeshData::~CollisionMeshData() {
    FreeData();
}

// 0x8000C514
void CollisionMeshData::AddRef() {
    m_refCount++;
}

// 0x8000C524
void CollisionMeshData::Release() {
    if (--m_refCount == 0) {
        delete this;
    }
}

// 0x8000C570
void CollisionMeshData::FreeData() {
    if (m_block != 0) {
        delete[] m_block;
        m_block = 0;
    }
}

// 0x8000C5B0
bool CollisionMeshData::Serialize(RwStream* a_stream, bool a_write) {
    if (a_write) {
        // "abt1" has colors, "abt0" only materials, "pabt" neither
        int magic = 'abt1';
        RwStreamWriteInt32(a_stream, &magic, 4);
        RwStreamWriteInt32(a_stream, (int*)&m_vertexCount, 4);
        RwStreamWriteInt32(a_stream, (int*)&m_indexCount, 4);
        RwStreamWriteInt32(a_stream, (int*)&m_triangleCount, 4);
        RwStreamWriteInt32(a_stream, (int*)&m_planeCount, 4);
        RwStreamWriteInt32(a_stream, (int*)&m_nodeCount, 4);
        RwStreamWriteInt32(a_stream, (int*)&m_materialCount, 4);
        RwStreamWriteInt32(a_stream, (int*)&m_colorCount, 4);
        RwStreamWriteReal(a_stream, &m_min.x, 12);
        RwStreamWriteReal(a_stream, &m_max.x, 12);
        RwStreamWriteReal(a_stream, &m_center.x, 12);
        RwStreamWriteReal(a_stream, &m_extent.x, 12);
        if (m_vertexCount != 0) {
            RwStreamWriteReal(a_stream, (float*)m_vertices, m_vertexCount * sizeof(Vector3));
        }
        if (m_indexCount != 0) {
            RwStreamWriteInt16(a_stream, (short*)m_indices, m_indexCount * sizeof(unsigned short));
        }
        if (m_triangleCount != 0) {
            RwStreamWriteInt16(a_stream, (short*)m_triangles, m_triangleCount * sizeof(MeshTriangle));
        }
        if (m_planeCount != 0) {
            RwStreamWriteReal(a_stream, (float*)m_planes, m_planeCount * sizeof(Plane));
        }
        if (m_materialCount != 0) {
            RwStreamWriteInt32(a_stream, m_materials, m_materialCount * sizeof(int));
        }
        if (m_colorCount != 0) {
            RwStreamWrite(a_stream, m_colors, m_colorCount * 3);
        }
        for (unsigned int i = 0; i < m_nodeCount; i++) {
            RwStreamWriteReal(a_stream, &m_nodes[i].m_min.x, 12);
            RwStreamWriteReal(a_stream, &m_nodes[i].m_max.x, 12);
            RwStreamWriteInt16(a_stream, &m_nodes[i].m_left, 2);
            RwStreamWriteInt16(a_stream, &m_nodes[i].m_right, 2);
        }
    } else {
        FreeData();
        int magic = 0;
        RwStreamReadInt32(a_stream, &magic, 4);
        RwStreamReadInt32(a_stream, (int*)&m_vertexCount, 4);
        RwStreamReadInt32(a_stream, (int*)&m_indexCount, 4);
        RwStreamReadInt32(a_stream, (int*)&m_triangleCount, 4);
        RwStreamReadInt32(a_stream, (int*)&m_planeCount, 4);
        RwStreamReadInt32(a_stream, (int*)&m_nodeCount, 4);
        if (magic != 'pabt' && magic != 'abt0' && magic != 'abt1') {
            return false;
        }
        if (magic == 'abt0') {
            RwStreamReadInt32(a_stream, (int*)&m_materialCount, 4);
        } else if (magic == 'abt1') {
            RwStreamReadInt32(a_stream, (int*)&m_materialCount, 4);
            RwStreamReadInt32(a_stream, (int*)&m_colorCount, 4);
        }
        RwStreamReadReal(a_stream, &m_min.x, 12);
        RwStreamReadReal(a_stream, &m_max.x, 12);
        RwStreamReadReal(a_stream, &m_center.x, 12);
        RwStreamReadReal(a_stream, &m_extent.x, 12);
        if (m_vertexCount + m_indexCount + m_triangleCount + m_planeCount + m_materialCount + m_colorCount +
            m_nodeCount == 0) {
            return true;
        }
        AllocData();
        if (m_vertexCount != 0) {
            RwStreamReadReal(a_stream, (float*)m_vertices, m_vertexCount * sizeof(Vector3));
        }
        if (m_indexCount != 0) {
            RwStreamReadInt16(a_stream, (short*)m_indices, m_indexCount * sizeof(unsigned short));
        }
        if (m_triangleCount != 0) {
            RwStreamReadInt16(a_stream, (short*)m_triangles, m_triangleCount * sizeof(MeshTriangle));
        }
        if (m_planeCount != 0) {
            RwStreamReadReal(a_stream, (float*)m_planes, m_planeCount * sizeof(Plane));
        }
        if (magic == 'abt0') {
            if (m_materialCount != 0) {
                RwStreamReadInt32(a_stream, m_materials, m_materialCount * sizeof(int));
            }
        } else if (magic == 'abt1') {
            if (m_materialCount != 0) {
                RwStreamReadInt32(a_stream, m_materials, m_materialCount * sizeof(int));
            }
            if (m_colorCount != 0) {
                RwStreamRead(a_stream, m_colors, m_colorCount * 3);
            }
        }
        for (unsigned int i = 0; i < m_nodeCount; i++) {
            RwStreamReadReal(a_stream, &m_nodes[i].m_min.x, 12);
            RwStreamReadReal(a_stream, &m_nodes[i].m_max.x, 12);
            RwStreamReadInt16(a_stream, &m_nodes[i].m_left, 2);
            RwStreamReadInt16(a_stream, &m_nodes[i].m_right, 2);
        }
    }
    return true;
}

// 0x8000CACC
int CollisionMeshData::GetStreamSize() {
    int size = 0x50;  // the magic number, the counts and the box
    size += m_vertexCount * sizeof(Vector3);
    size += m_indexCount * sizeof(unsigned short);
    size += m_triangleCount * sizeof(MeshTriangle);
    size += m_planeCount * sizeof(Plane);
    size += m_nodeCount * sizeof(MeshNode);
    size += m_materialCount * sizeof(int);
    size += m_colorCount * 3;
    return size;
}

// 0x8000CB28
bool CollisionMeshData::TestSegment(const Vector3* a_start, const Vector3* a_end, void* a_triangles) {
    bool found = false;
    if (SegmentTouchesBox(&m_center, &m_extent, a_start, a_end)) {
        Vector3 move(a_end->x - a_start->x, a_end->y - a_start->y, a_end->z - a_start->z);
        FindSegmentTriangles(m_nodes, a_start, a_end, &move, (Array<int>*)a_triangles, &found);
    }
    return found;
}

// 0x8000CBEC
bool CollisionMeshData::TestSphere(const Vector3* a_point, void* a_triangles, float a_radius) {
    bool found = false;
    Vector3 radii;
    radii.x = radii.y = radii.z = a_radius;
    if (BoxesOverlap(&m_center, &m_extent, a_point, &radii)) {
        FindSphereTriangles(m_nodes, a_point, &radii, (Array<int>*)a_triangles, &found);
    }
    return found;
}

// 0x8000CCC4
bool CollisionMeshData::TestBox(const Vector3* a_center, const Vector3* a_extent,
                                void* a_triangles) {
    bool found = false;
    if (BoxesOverlap(&m_center, &m_extent, a_center, a_extent)) {
        MeshBoxQuery query;
        query.m_center = *a_center;
        query.m_localCenter = *a_center;
        query.m_extent = *a_extent;
        query.m_localExtent = *a_extent;
        FindBoxTriangles(m_nodes, &query, (Array<int>*)a_triangles, &found);
    }
    return found;
}

// 0x8000CDDC
bool CollisionMeshData::TestPlacedBox(const Vector3* a_center, const Vector3* a_extent,
                                      const Transform* a_transform, const Transform* a_inverse, void* a_triangles) {
    bool found = false;
    MeshBoxQuery query;
    query.m_transform = a_transform;
    query.m_center = *a_center;
    query.m_extent = *a_extent;
    TransformPoint(&query.m_localCenter, (Vector3&)*a_center, a_inverse);
    GetRotatedExtent((const Vector3Inline*)a_extent, (const float(*)[4])a_inverse,
                     (Vector3Inline*)&query.m_localExtent);
    if (BoxesOverlap(&m_center, &m_extent, &query.m_localCenter, &query.m_localExtent)) {
        FindBoxTriangles(m_nodes, &query, (Array<int>*)a_triangles, &found);
    }
    return found;
}

// 0x8000CF94
bool CollisionMeshData::CastSegment(const Vector3* a_start, const Vector3* a_end,
                                    CollisionHit* a_hit) {
    a_hit->m_fraction = 3.4028235e38f;
    if (SegmentTouchesBox(&m_center, &m_extent, a_start, a_end)) {
        Vector3 move(a_end->x - a_start->x, a_end->y - a_start->y, a_end->z - a_start->z);
        CastSegmentNode(m_nodes, a_start, a_end, &move, a_hit);
    }
    return 3.4028235e38f != a_hit->m_fraction;
}

// 0x8000D068
bool CollisionMeshData::CastSphere(const Vector3* a_start, const Vector3* a_end,
                                   CollisionHit* a_hit, float a_radius) {
    MeshSweep sweep;
    a_hit->m_fraction = 3.4028235e38f;
    Vector3 radii;
    radii.x = radii.y = radii.z = a_radius;
    for (int i = 0; i < 3; i++) {
        if ((*a_start)[i] < (*a_end)[i]) {
            sweep.m_min[i] = (*a_start)[i] - radii[i];
            sweep.m_max[i] = (*a_end)[i] + radii[i];
        } else {
            sweep.m_min[i] = (*a_end)[i] - radii[i];
            sweep.m_max[i] = (*a_start)[i] + radii[i];
        }
    }
    if (MinMaxBoxesOverlap(&sweep.m_min, &sweep.m_max, &m_min, &m_max)) {
        sweep.m_hit = a_hit;
        sweep.m_start = *a_start;
        sweep.m_end = *a_end;
        Subtract(&sweep.m_move, (Vector3&)*a_end, (Vector3&)*a_start);
        sweep.m_extent.x = sweep.m_extent.y = sweep.m_extent.z = a_radius;
        SweepSphereNode(m_nodes, &sweep);
    }
    return 3.4028235e38f != a_hit->m_fraction;
}

// 0x8000D280
bool CollisionMeshData::CastPlacedSphere(const Vector3* a_start, const Vector3* a_end,
                                         CollisionHit* a_hit, const Transform* a_transform,
                                         const Transform* a_inverse, float a_radius) {
    MeshSweep sweep;
    Vector3 localStart;
    Vector3 localEnd;
    a_hit->m_fraction = 3.4028235e38f;
    Vector3 radii;
    radii.x = radii.y = radii.z = a_radius;
    TransformPoint(&localStart, (Vector3&)*a_start, a_inverse);
    TransformPoint(&localEnd, (Vector3&)*a_end, a_inverse);
    Vector3 center;
    Vector3 extent;
    Vector3 half;
    Subtract(&half, localEnd, localStart);
    half *= 0.5f;
    // The box covering the whole way
    for (int i = 0; i < 3; i++) {
        extent[i] = radii[i] + fabsf(half[i]);
        center[i] = localStart[i] + half[i];
    }
    sweep.m_min = center - extent;
    sweep.m_max = center + extent;
    if (MinMaxBoxesOverlap(&sweep.m_min, &sweep.m_max, &m_min, &m_max)) {
        sweep.m_hit = a_hit;
        sweep.m_start = localStart;
        sweep.m_end = localEnd;
        Subtract(&sweep.m_move, localEnd, localStart);
        sweep.m_extent.x = sweep.m_extent.y = sweep.m_extent.z = a_radius;
        SweepSphereNode(m_nodes, &sweep);
        if (3.4028235e38f != a_hit->m_fraction) {
            TransformInPlace(&a_hit->m_point, a_transform);
            RotateVector(&a_hit->m_normal, a_transform);
        }
    }
    return 3.4028235e38f != a_hit->m_fraction;
}

// 0x8000D644
bool CollisionMeshData::CastBox(const Vector3* a_start, const Vector3* a_end,
                                const Vector3* a_extent, CollisionHit* a_hit) {
    MeshSweep sweep;
    a_hit->m_fraction = 3.4028235e38f;
    for (int i = 0; i < 3; i++) {
        if ((*a_start)[i] < (*a_end)[i]) {
            sweep.m_min[i] = (*a_start)[i] - (*a_extent)[i];
            sweep.m_max[i] = (*a_end)[i] + (*a_extent)[i];
        } else {
            sweep.m_min[i] = (*a_end)[i] - (*a_extent)[i];
            sweep.m_max[i] = (*a_start)[i] + (*a_extent)[i];
        }
    }
    if (MinMaxBoxesOverlap(&sweep.m_min, &sweep.m_max, &m_min, &m_max)) {
        sweep.m_hit = a_hit;
        sweep.m_start = *a_start;
        sweep.m_end = *a_end;
        Subtract(&sweep.m_move, (Vector3&)*a_end, (Vector3&)*a_start);
        sweep.m_extent = *a_extent;
        SweepBoxNode(m_nodes, &sweep);
    }
    return 3.4028235e38f != a_hit->m_fraction;
}

// 0x8000D864
bool CollisionMeshData::CastPlacedBox(const Vector3* a_start, const Vector3* a_end,
                                      const Vector3* a_extent, CollisionHit* a_hit,
                                      const Transform* a_transform, const Transform* a_inverse) {
    MeshSweep sweep;
    Vector3 localStart;
    Vector3 localEnd;
    a_hit->m_fraction = 3.4028235e38f;
    TransformPoint(&localStart, (Vector3&)*a_start, a_inverse);
    TransformPoint(&localEnd, (Vector3&)*a_end, a_inverse);
    Vector3Inline localExtent;
    GetRotatedExtent((const Vector3Inline*)a_extent, (const float(*)[4])a_inverse, &localExtent);
    Vector3 center;
    Vector3 extent;
    Vector3 half;
    Subtract(&half, localEnd, localStart);
    half *= 0.5f;
    // The box covering the whole way
    for (int i = 0; i < 3; i++) {
        extent[i] = localExtent[i] + fabsf(half[i]);
        center[i] = localStart[i] + half[i];
    }
    sweep.m_min = center - extent;
    sweep.m_max = center + extent;
    if (MinMaxBoxesOverlap(&sweep.m_min, &sweep.m_max, &m_min, &m_max)) {
        sweep.m_hit = a_hit;
        sweep.m_start = *a_start;
        sweep.m_end = *a_end;
        Subtract(&sweep.m_move, (Vector3&)*a_end, (Vector3&)*a_start);
        sweep.m_extent = *a_extent;
        sweep.m_transform = a_transform;
        SweepBoxNode(m_nodes, &sweep);
    }
    return 3.4028235e38f != a_hit->m_fraction;
}

// 0x8000DBA0
bool CollisionMeshData::GetPolygon(int a_triangle, CollisionPolygon* a_polygon) const {
    MeshTriangle* triangle = &m_triangles[a_triangle];
    for (int j = 0; j < triangle->m_vertexCount; j++) {
        s_polygonVertices[j] = m_vertices[m_indices[triangle->m_firstIndex + j]];
    }
    a_polygon->m_vertices = s_polygonVertices;
    a_polygon->m_normal = m_planes[triangle->m_plane].m_normal;
    a_polygon->m_vertexCount = triangle->m_vertexCount;
    a_polygon->m_flags = triangle->m_flags;
    a_polygon->m_material = GetMaterial(triangle->m_flags & 0xFF);
    if (!GetColor((triangle->m_flags >> 8) & 0x3F, &a_polygon->m_color)) {
        a_polygon->m_color.m_word = 0xFFFFFFFF;
    }
    return true;
}

// 0x8000DCDC
bool CollisionMeshData::GetPlacedPolygon(int a_triangle, CollisionPolygon* a_polygon,
                                         const Transform* a_transform) const {
    MeshTriangle* triangle = &m_triangles[a_triangle];
    for (int j = 0; j < triangle->m_vertexCount; j++) {
        s_polygonVertices[j] = m_vertices[m_indices[triangle->m_firstIndex + j]];
        TransformInPlace(&s_polygonVertices[j], a_transform);
    }
    a_polygon->m_vertices = s_polygonVertices;
    const Vector3* normal = &m_planes[triangle->m_plane].m_normal;
    a_polygon->m_normal.x = normal->x * a_transform->m_right.x + normal->y * a_transform->m_up.x +
                        normal->z * a_transform->m_at.x;
    a_polygon->m_normal.y = normal->x * a_transform->m_right.y + normal->y * a_transform->m_up.y +
                        normal->z * a_transform->m_at.y;
    a_polygon->m_normal.z = normal->x * a_transform->m_right.z + normal->y * a_transform->m_up.z +
                        normal->z * a_transform->m_at.z;
    float length = sqrtf(a_polygon->m_normal.x * a_polygon->m_normal.x + a_polygon->m_normal.y * a_polygon->m_normal.y +
                         a_polygon->m_normal.z * a_polygon->m_normal.z);
    if (length == 0.0f) {
        a_polygon->m_normal.x = a_polygon->m_normal.y = a_polygon->m_normal.z = 0.0f;
    } else {
        float inverse = 1.0f / length;
        a_polygon->m_normal.x *= inverse;
        a_polygon->m_normal.y *= inverse;
        a_polygon->m_normal.z *= inverse;
    }
    a_polygon->m_vertexCount = triangle->m_vertexCount;
    a_polygon->m_flags = triangle->m_flags;
    a_polygon->m_material = GetMaterial(triangle->m_flags & 0xFF);
    if (!GetColor((triangle->m_flags >> 8) & 0x3F, &a_polygon->m_color)) {
        a_polygon->m_color.m_word = 0xFFFFFFFF;
    }
    return true;
}

// 0x8000E068
void CollisionMeshData::DebugDraw(const PackedColor* a_color, const Transform* a_transform) {
    PackedColor color = *a_color;
    for (int i = 0; i < (int)m_triangleCount; i++) {
        int count;
        Vector3* verts = GetVertices(i, &count);
        if (!GetColor((m_triangles[i].m_flags >> 8) & 0x3F, &color)) {
            color = *a_color;
        }
        if (a_transform != 0) {
            Vector3* vertex = verts;
            for (int j = 0; j < count; j++) {
                TransformInPlace(vertex, a_transform);
                vertex++;
            }
        }
        g_drawPolygon(verts, count, &color);
    }
}

// 0x8000E1E8
Vector3* CollisionMeshData::GetVertices(int a_triangle, int* a_count) const {
    MeshTriangle* triangle = &m_triangles[a_triangle];
    for (*a_count = 0; *a_count < triangle->m_vertexCount; (*a_count)++) {
        s_polygonVertices[*a_count] = m_vertices[m_indices[triangle->m_firstIndex + *a_count]];
    }
    return s_polygonVertices;
}

// 0x8000E270
void CollisionMeshData::AllocData() {
    // One block for every array, with room to align each of them
    char* block = new char[m_vertexCount * sizeof(Vector3) + m_indexCount * sizeof(unsigned short) +
                           m_triangleCount * sizeof(MeshTriangle) + m_planeCount * sizeof(Plane) +
                           m_nodeCount * sizeof(MeshNode) + m_materialCount * sizeof(int) + m_colorCount * 3 + 0x80];
    m_block = block;
    block = AlignPointer(block, 16);
    m_vertices = (Vector3*)block;
    block += m_vertexCount * sizeof(Vector3);
    block = AlignPointer(block, 4);
    m_indices = (unsigned short*)block;
    block += m_indexCount * sizeof(unsigned short);
    block = AlignPointer(block, 4);
    m_triangles = (MeshTriangle*)block;
    block += m_triangleCount * sizeof(MeshTriangle);
    block = AlignPointer(block, 16);
    m_planes = (Plane*)block;
    block += m_planeCount * sizeof(Plane);
    block = AlignPointer(block, 16);
    m_nodes = (MeshNode*)block;
    block += m_nodeCount * sizeof(MeshNode);
    block = AlignPointer(block, 4);
    m_materials = (int*)block;
    block += m_materialCount * sizeof(int);
    block = AlignPointer(block, 4);
    m_colors = (unsigned char*)block;
}

// 0x8000E390
bool CollisionMeshData::FindSegmentTriangles(const MeshNode* a_node, const Vector3* a_start,
                                             const Vector3* a_end, const Vector3* a_move,
                                             Array<int>* a_triangles, bool* a_found) {
    if (a_node->m_left < -1) {
        int triangle;
        int count;
        Vector3* verts;
        Plane* plane;
        float fraction;
        Vector3 point;
        triangle = -(a_node->m_left + 2);
        verts = GetVertices(triangle, &count);
        plane = &m_planes[m_triangles[triangle].m_plane];
        if ((IsTwoSided(&m_triangles[triangle]) || Dot(*a_move, plane->m_normal) <= 0.0f) &&
            CrossesPlane(plane, a_start, a_end, &fraction)) {
            point.x = a_move->x * fraction + a_start->x;
            point.y = a_move->y * fraction + a_start->y;
            point.z = a_move->z * fraction + a_start->z;
            if (PointInPolygon(&point, verts, count, &plane->m_normal, 0)) {
                *a_found = true;
                if (a_triangles != 0) {
                    a_triangles->Add(triangle);
                } else {
                    return true;
                }
            }
        }
        if (a_node->m_right < -1) {
            triangle = -(a_node->m_right + 2);
            verts = GetVertices(triangle, &count);
            plane = &m_planes[m_triangles[triangle].m_plane];
            if ((IsTwoSided(&m_triangles[triangle]) || Dot(*a_move, plane->m_normal) <= 0.0f) &&
                CrossesPlane(plane, a_start, a_end, &fraction)) {
                point.x = a_move->x * fraction + a_start->x;
                point.y = a_move->y * fraction + a_start->y;
                point.z = a_move->z * fraction + a_start->z;
                if (PointInPolygon(&point, verts, count, &plane->m_normal, 0)) {
                    *a_found = true;
                    if (a_triangles != 0) {
                        a_triangles->Add(triangle);
                    } else {
                        return true;
                    }
                }
            }
        }
        return false;
    }
    MeshNode* left = &m_nodes[a_node->m_left];
    MeshNode* right = &m_nodes[a_node->m_right];
    Vector3 center;
    Vector3 extent;
    left->GetBox(&center, &extent);
    bool inLeft = SegmentTouchesBox(&center, &extent, a_start, a_end);
    right->GetBox(&center, &extent);
    bool inRight = SegmentTouchesBox(&center, &extent, a_start, a_end);
    if (inLeft && inRight) {
        if (FindSegmentTriangles(left, a_start, a_end, a_move, a_triangles, a_found)) {
            return true;
        }
        if (FindSegmentTriangles(right, a_start, a_end, a_move, a_triangles, a_found)) {
            return true;
        }
    } else if (inLeft) {
        if (FindSegmentTriangles(left, a_start, a_end, a_move, a_triangles, a_found)) {
            return true;
        }
    } else if (inRight) {
        if (FindSegmentTriangles(right, a_start, a_end, a_move, a_triangles, a_found)) {
            return true;
        }
    }
    return false;
}

// 0x8000EA0C
void CollisionMeshData::CastSegmentNode(const MeshNode* a_node, const Vector3* a_start,
                                        const Vector3* a_end, const Vector3* a_move,
                                        CollisionHit* a_hit) {
    if (a_node->m_left < -1) {
        int triangle;
        int count;
        Vector3* verts;
        Plane* plane;
        float fraction;
        Vector3 point;
        // Leaves hold up to two triangles
        {
            triangle = -(a_node->m_left + 2);
            verts = GetVertices(triangle, &count);
            plane = &m_planes[m_triangles[triangle].m_plane];
            if ((IsTwoSided(&m_triangles[triangle]) || Dot(*a_move, plane->m_normal) <= 0.0f) &&
                CrossesPlane(plane, a_start, a_end, &fraction) && fraction < a_hit->m_fraction) {
                point.x = a_move->x * fraction + a_start->x;
                point.y = a_move->y * fraction + a_start->y;
                point.z = a_move->z * fraction + a_start->z;
                if (PointInPolygon(&point, verts, count, &plane->m_normal, 0)) {
                    a_hit->m_normal.x = plane->m_normal.x;
                    a_hit->m_normal.y = plane->m_normal.y;
                    a_hit->m_normal.z = plane->m_normal.z;
                    a_hit->m_point.x = point.x;
                    a_hit->m_point.y = point.y;
                    a_hit->m_point.z = point.z;
                    a_hit->m_fraction = fraction;
                    a_hit->m_triangle = triangle;
                    a_hit->unk20 = 0;
                }
            }
        }
        if (a_node->m_right < -1) {
            triangle = -(a_node->m_right + 2);
            verts = GetVertices(triangle, &count);
            plane = &m_planes[m_triangles[triangle].m_plane];
            if ((IsTwoSided(&m_triangles[triangle]) || Dot(*a_move, plane->m_normal) <= 0.0f) &&
                CrossesPlane(plane, a_start, a_end, &fraction) && fraction < a_hit->m_fraction) {
                point.x = a_move->x * fraction + a_start->x;
                point.y = a_move->y * fraction + a_start->y;
                point.z = a_move->z * fraction + a_start->z;
                if (PointInPolygon(&point, verts, count, &plane->m_normal, 0)) {
                    a_hit->m_normal.x = plane->m_normal.x;
                    a_hit->m_normal.y = plane->m_normal.y;
                    a_hit->m_normal.z = plane->m_normal.z;
                    a_hit->m_point.x = point.x;
                    a_hit->m_point.y = point.y;
                    a_hit->m_point.z = point.z;
                    a_hit->m_fraction = fraction;
                    a_hit->m_triangle = triangle;
                    a_hit->unk20 = 0;
                }
            }
        }
        return;
    }
    MeshNode* left = &m_nodes[a_node->m_left];
    MeshNode* right = &m_nodes[a_node->m_right];
    Vector3 center;
    Vector3 extent;
    left->GetBox(&center, &extent);
    bool inLeft = SegmentTouchesBox(&center, &extent, a_start, a_end);
    right->GetBox(&center, &extent);
    bool inRight = SegmentTouchesBox(&center, &extent, a_start, a_end);
    if (inLeft && inRight) {
        CastSegmentNode(left, a_start, a_end, a_move, a_hit);
        CastSegmentNode(right, a_start, a_end, a_move, a_hit);
    } else if (inLeft) {
        CastSegmentNode(left, a_start, a_end, a_move, a_hit);
    } else if (inRight) {
        CastSegmentNode(right, a_start, a_end, a_move, a_hit);
    }
}

// 0x8000F02C
bool CollisionMeshData::FindBoxTriangles(const MeshNode* a_node, MeshBoxQuery* a_query,
                                         Array<int>* a_triangles, bool* a_found) {
    if (a_node->m_left < -1) {
        int triangle;
        int count;
        Vector3* verts;
        triangle = -(a_node->m_left + 2);
        verts = GetVertices(triangle, &count);
        Vector3 normal = m_planes[m_triangles[triangle].m_plane].m_normal;
        if (a_query->m_transform != 0) {
            TransformPoints(s_placedVertices, verts, count, a_query->m_transform);
            verts = s_placedVertices;
            RotateVector(&normal, a_query->m_transform);
        }
        if (BoxTouchesPolygon((const Vector3Inline*)&a_query->m_center, (const Vector3Inline*)&a_query->m_extent,
                              (Vector3Inline*)&normal, (const Vector3Inline*)verts, count)) {
            *a_found = true;
            if (a_triangles != 0) {
                a_triangles->Add(triangle);
            } else {
                return true;
            }
        }
        if (a_node->m_right < -1) {
            triangle = -(a_node->m_right + 2);
            verts = GetVertices(triangle, &count);
            Vector3 normal = m_planes[m_triangles[triangle].m_plane].m_normal;
            if (a_query->m_transform != 0) {
                TransformPoints(s_placedVertices, verts, count, a_query->m_transform);
                verts = s_placedVertices;
                RotateVector(&normal, a_query->m_transform);
            }
            if (BoxTouchesPolygon((const Vector3Inline*)&a_query->m_center, (const Vector3Inline*)&a_query->m_extent,
                                  (Vector3Inline*)&normal, (const Vector3Inline*)verts, count)) {
                *a_found = true;
                if (a_triangles != 0) {
                    a_triangles->Add(triangle);
                } else {
                    return true;
                }
            }
        }
        return false;
    }
    MeshNode* left = &m_nodes[a_node->m_left];
    MeshNode* right = &m_nodes[a_node->m_right];
    bool inLeft = left->Overlaps(&a_query->m_localCenter, &a_query->m_localExtent);
    bool inRight = right->Overlaps(&a_query->m_localCenter, &a_query->m_localExtent);
    if (inLeft && inRight) {
        if (FindBoxTriangles(left, a_query, a_triangles, a_found)) {
            return true;
        }
        if (FindBoxTriangles(right, a_query, a_triangles, a_found)) {
            return true;
        }
    } else if (inLeft) {
        if (FindBoxTriangles(left, a_query, a_triangles, a_found)) {
            return true;
        }
    } else if (inRight) {
        if (FindBoxTriangles(right, a_query, a_triangles, a_found)) {
            return true;
        }
    }
    return false;
}

// 0x8000F8E8
void CollisionMeshData::SweepBoxNode(const MeshNode* a_node, MeshSweep* a_sweep) {
    if (a_node->m_left < -1) {
        SweepBoxTriangle(-(a_node->m_left + 2), a_sweep);
        if (a_node->m_right < -1) {
            SweepBoxTriangle(-(a_node->m_right + 2), a_sweep);
        }
        return;
    }
    MeshNode* left = &m_nodes[a_node->m_left];
    MeshNode* right = &m_nodes[a_node->m_right];
    bool inLeft = MinMaxBoxesOverlap(&a_sweep->m_min, &a_sweep->m_max, &left->m_min, &left->m_max);
    bool inRight = MinMaxBoxesOverlap(&a_sweep->m_min, &a_sweep->m_max, &right->m_min, &right->m_max);
    if (inLeft && inRight) {
        SweepBoxNode(left, a_sweep);
        SweepBoxNode(right, a_sweep);
    } else if (inLeft) {
        SweepBoxNode(left, a_sweep);
    } else if (inRight) {
        SweepBoxNode(right, a_sweep);
    }
}

// 0x8000FE3C
bool CollisionMeshData::SweepBoxTriangle(int a_triangle, MeshSweep* a_sweep) {
    float time;
    Vector3 hitNormal;
    int count;
    Vector3* verts = GetVertices(a_triangle, &count);
    Vector3 normal = m_planes[m_triangles[a_triangle].m_plane].m_normal;
    if (a_sweep->m_transform != 0) {
        TransformPoints(s_placedVertices, verts, count, a_sweep->m_transform);
        verts = s_placedVertices;
        RotateVector(&normal, a_sweep->m_transform);
        float length = sqrtf(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
        if (length == 0.0f) {
            normal.x = normal.y = normal.z = 0.0f;
        } else {
            float inverse = 1.0f / length;
            normal.x *= inverse;
            normal.y *= inverse;
            normal.z *= inverse;
        }
    }
    if (!IsTwoSided(&m_triangles[a_triangle]) && Dot(a_sweep->m_move, normal) > 0.0f) {
        return false;
    }
    if (SweepBoxPolygon((const Vector3Inline*)&a_sweep->m_start, (const Vector3Inline*)&a_sweep->m_end,
                        (const Vector3Inline*)&a_sweep->m_extent, (Vector3Inline*)&normal,
                        (const Vector3Inline*)verts, count, &time, (Vector3Inline*)&hitNormal) &&
        time < a_sweep->m_hit->m_fraction) {
        // Face the normal against the movement
        if (Dot(hitNormal, a_sweep->m_move) > 0.0f) {
            a_sweep->m_hit->m_normal = -hitNormal;
        } else {
            a_sweep->m_hit->m_normal = hitNormal;
        }
        a_sweep->m_hit->m_fraction = time;
        a_sweep->m_hit->m_triangle = a_triangle;
        PointAlong(&a_sweep->m_hit->m_point, &a_sweep->m_start, &a_sweep->m_move, time);
        return true;
    }
    return false;
}

// 0x800103BC
bool CollisionMeshData::FindSphereTriangles(const MeshNode* a_node, const Vector3* a_center,
                                            const Vector3* a_radii, Array<int>* a_triangles, bool* a_found) {
    if (a_node->m_left < -1) {
        int triangle = -(a_node->m_left + 2);
        int count;
        Vector3* verts = GetVertices(triangle, &count);
        if (SphereTouchesPolygon(a_center, &m_planes[m_triangles[triangle].m_plane].m_normal, verts, count,
                                 a_radii->x)) {
            *a_found = true;
            if (a_triangles != 0) {
                a_triangles->Add(triangle);
            } else {
                return true;
            }
        }
        if (a_node->m_right < -1) {
            int triangle = -(a_node->m_right + 2);
            int count;
            Vector3* verts = GetVertices(triangle, &count);
            if (SphereTouchesPolygon(a_center, &m_planes[m_triangles[triangle].m_plane].m_normal, verts, count,
                                     a_radii->x)) {
                *a_found = true;
                if (a_triangles != 0) {
                    a_triangles->Add(triangle);
                } else {
                    return true;
                }
            }
        }
        return false;
    }
    MeshNode* left = &m_nodes[a_node->m_left];
    MeshNode* right = &m_nodes[a_node->m_right];
    bool inLeft = left->Overlaps(a_center, a_radii);
    bool inRight = right->Overlaps(a_center, a_radii);
    if (inLeft && inRight) {
        if (FindSphereTriangles(left, a_center, a_radii, a_triangles, a_found)) {
            return true;
        }
        if (FindSphereTriangles(right, a_center, a_radii, a_triangles, a_found)) {
            return true;
        }
    } else if (inLeft) {
        if (FindSphereTriangles(left, a_center, a_radii, a_triangles, a_found)) {
            return true;
        }
    } else if (inRight) {
        if (FindSphereTriangles(right, a_center, a_radii, a_triangles, a_found)) {
            return true;
        }
    }
    return false;
}

// 0x80010804
void CollisionMeshData::SweepSphereNode(const MeshNode* a_node, MeshSweep* a_sweep) {
    if (a_node->m_left < -1) {
        SweepSphereTriangle(-(a_node->m_left + 2), a_sweep);
        if (a_node->m_right < -1) {
            SweepSphereTriangle(-(a_node->m_right + 2), a_sweep);
        }
        return;
    }
    MeshNode* left = &m_nodes[a_node->m_left];
    MeshNode* right = &m_nodes[a_node->m_right];
    bool inLeft = MinMaxBoxesOverlap(&a_sweep->m_min, &a_sweep->m_max, &left->m_min, &left->m_max);
    bool inRight = MinMaxBoxesOverlap(&a_sweep->m_min, &a_sweep->m_max, &right->m_min, &right->m_max);
    if (inLeft && inRight) {
        SweepSphereNode(left, a_sweep);
        SweepSphereNode(right, a_sweep);
    } else if (inLeft) {
        SweepSphereNode(left, a_sweep);
    } else if (inRight) {
        SweepSphereNode(right, a_sweep);
    }
}

// 0x80010D58
bool CollisionMeshData::SweepSphereTriangle(int a_triangle, MeshSweep* a_sweep) {
    float time;
    Vector3 hitNormal;
    int count;
    Vector3* verts = GetVertices(a_triangle, &count);
    Vector3 normal = m_planes[m_triangles[a_triangle].m_plane].m_normal;
    if (a_sweep->m_transform != 0) {
        TransformPoints(s_placedVertices, verts, count, a_sweep->m_transform);
        verts = s_placedVertices;
        RotateVector(&normal, a_sweep->m_transform);
    }
    if (!IsTwoSided(&m_triangles[a_triangle]) && Dot(a_sweep->m_move, normal) > 0.0f) {
        return false;
    }
    if (SweepSpherePolygon((const Vector3Inline*)&a_sweep->m_start, (const Vector3Inline*)&a_sweep->m_end,
                           (const Vector3Inline*)&normal, (const Vector3Inline*)verts, count, &time,
                           (Vector3Inline*)&hitNormal,
                           a_sweep->m_extent.x) &&
        time < a_sweep->m_hit->m_fraction) {
        // Face the normal against the movement
        if (Dot(hitNormal, a_sweep->m_move) > 0.0f) {
            a_sweep->m_hit->m_normal = -hitNormal;
        } else {
            a_sweep->m_hit->m_normal = hitNormal;
        }
        a_sweep->m_hit->m_fraction = time;
        a_sweep->m_hit->m_triangle = a_triangle;
        PointAlong(&a_sweep->m_hit->m_point, &a_sweep->m_start, &a_sweep->m_move, time);
        return true;
    }
    return false;
}
