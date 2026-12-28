#ifndef ENGINE_COLLISIONMESHDATA_H
#define ENGINE_COLLISIONMESHDATA_H

// The file name is made up (the original's isn't known).
// The data of a collision mesh (CollisionMeshData.cpp): polygons under a tree of boxes. The names are
// made up; unknown things keep their address names.

#include "engine/physics/CollisionObject.h"
#include "engine/physics/Transform.h"
#include "engine/physics/BoxOverlap.h"
#include "engine/physics/Plane.h"

// A node of the tree of boxes: its box and its two children (node indices, or -2 - the index for a
// triangle; -1 for none)
struct MeshNode {
    // The box's center and half extents
    void GetBox(Vector3* a_center, Vector3* a_extent) const {
        a_extent->x = m_max.x - m_min.x;
        a_extent->y = m_max.y - m_min.y;
        a_extent->z = m_max.z - m_min.z;
        *a_extent *= 0.5f;
        a_center->x = m_min.x + a_extent->x;
        a_center->y = m_min.y + a_extent->y;
        a_center->z = m_min.z + a_extent->z;
    }

    // Whether the box overlaps the box with this center and half extents
    bool Overlaps(const Vector3* a_center, const Vector3* a_extent) const {
        if (a_center->x - a_extent->x > m_max.x || a_center->x + a_extent->x < m_min.x) {
            return false;
        }
        if (a_center->y - a_extent->y > m_max.y || a_center->y + a_extent->y < m_min.y) {
            return false;
        }
        if (a_center->z - a_extent->z > m_max.z || a_center->z + a_extent->z < m_min.z) {
            return false;
        }
        return true;
    }

    /* 0x00 */ Vector3 m_min;
    /* 0x0C */ Vector3 m_max;
    /* 0x18 */ short m_left;
    /* 0x1A */ short m_right;
};

// A box query: the box, the same box in the mesh's space, and the transform placing the mesh (NULL if
// it's in world space)
struct MeshBoxQuery {
    MeshBoxQuery() { m_transform = 0; }

    /* 0x00 */ Vector3 m_center;
    /* 0x0C */ Vector3 m_extent;
    /* 0x18 */ Vector3 m_localCenter;
    /* 0x24 */ Vector3 m_localExtent;
    /* 0x30 */ const Transform* m_transform;
};

// A swept sphere or box query: the segment and the way along it, the box covering it, the radius on
// each axis or the box's half extents, the transform placing the mesh (NULL if none) and the hit
struct MeshSweep {
    MeshSweep() { m_transform = 0; }

    /* 0x00 */ Vector3 m_start;
    /* 0x0C */ Vector3 m_end;
    /* 0x18 */ Vector3 m_move;
    /* 0x24 */ Vector3 m_min;
    /* 0x30 */ Vector3 m_max;
    /* 0x3C */ Vector3 m_extent;
    /* 0x48 */ const Transform* m_transform;
    /* 0x4C */ struct CollisionHit* m_hit;
};

// Whether two boxes (centers and half extents) overlap
inline bool BoxesOverlap(const Vector3* a_center, const Vector3* a_extent,
                         const Vector3* a_otherCenter, const Vector3* a_otherExtent) {
    if (fabsf(a_center->x - a_otherCenter->x) > a_otherExtent->x + a_extent->x) {
        return false;
    }
    if (fabsf(a_center->y - a_otherCenter->y) > a_otherExtent->y + a_extent->y) {
        return false;
    }
    if (fabsf(a_center->z - a_otherCenter->z) > a_otherExtent->z + a_extent->z) {
        return false;
    }
    return true;
}

// g_collisionDebugFlags
enum {
    COLLISION_DEBUG_TWO_SIDED = 1  // every polygon is two-sided (never set)
};

// MeshTriangle::m_flags and CollisionPolygon::m_flags: the low byte picks the material, the next 6
// bits the color, and then
enum {
    TRIANGLE_TWO_SIDED = 0x8000  // can be hit from behind as well
};

// A triangle (or polygon): flags, its plane, and where its vertex indices start and how many there are
struct MeshTriangle {
    /* 0x00 */ unsigned short m_flags;  // TRIANGLE_ flags, material and color
    /* 0x02 */ unsigned short m_plane;
    /* 0x04 */ unsigned short m_firstIndex;
    /* 0x06 */ unsigned short m_vertexCount;
};

// A color (red, green, blue, alpha), also handled as one word
union PackedColor {
    /* 0x00 */ unsigned char m_bytes[4];
    /* 0x00 */ unsigned int m_word;
};

// A polygon as the mesh data hands it out: normal, vertices (in a shared buffer) and their count,
// material, flags and color
struct CollisionPolygon {
    /* 0x00 */ Vector3 m_normal;
    /* 0x0C */ Vector3* m_vertices;
    /* 0x10 */ int m_vertexCount;
    /* 0x14 */ int m_material;
    /* 0x18 */ unsigned short m_flags;  // TRIANGLE_ flags, material and color
    /* 0x1C */ PackedColor m_color;
};

// Shared and reference counted: vertices, triangles with their planes and a tree of boxes over them,
// all in one block
class CollisionMeshData {
public:
    CollisionMeshData();
    ~CollisionMeshData();
    // Takes and drops a reference (the last one deletes it)
    void AddRef();
    void Release();
    // Frees the block
    void FreeData();
    // Writes (a_write true) or reads the data
    bool Serialize(RwStream* a_stream, bool a_write);
    // The size written
    int GetStreamSize();
    // Lays out the block for the counts read
    void AllocData();
    // The tests, in the mesh's own space (a_transform places the mesh, a_inverse is its inverse).
    // a_triangles, if set, gets the indices of all the triangles touched
    bool TestSegment(const Vector3* a_start, const Vector3* a_end, void* a_triangles);
    bool TestSphere(const Vector3* a_point, void* a_triangles, float a_radius);
    bool TestBox(const Vector3* a_center, const Vector3* a_extent, void* a_triangles);
    bool TestPlacedBox(const Vector3* a_center, const Vector3* a_extent, const Transform* a_transform,
                       const Transform* a_inverse, void* a_triangles);
    bool CastSegment(const Vector3* a_start, const Vector3* a_end, struct CollisionHit* a_hit);
    bool CastSphere(const Vector3* a_start, const Vector3* a_end, struct CollisionHit* a_hit, float a_radius);
    bool CastPlacedSphere(const Vector3* a_start, const Vector3* a_end, struct CollisionHit* a_hit,
                          const Transform* a_transform, const Transform* a_inverse, float a_radius);
    bool CastBox(const Vector3* a_start, const Vector3* a_end, const Vector3* a_extent,
                 struct CollisionHit* a_hit);
    bool CastPlacedBox(const Vector3* a_start, const Vector3* a_end, const Vector3* a_extent,
                       struct CollisionHit* a_hit, const Transform* a_transform, const Transform* a_inverse);
    // A triangle as a polygon (placed by a_transform)
    bool GetPolygon(int a_triangle, CollisionPolygon* a_polygon) const;
    bool GetPlacedPolygon(int a_triangle, CollisionPolygon* a_polygon, const Transform* a_transform) const;
    // Draws the triangles; a_color is for those without their own
    void DebugDraw(const PackedColor* a_color, const Transform* a_transform);
    // Copies a triangle's vertices to the shared buffer (*a_count set to how many)
    Vector3* GetVertices(int a_triangle, int* a_count) const;
    // The material and the color at an index (0 and false if there is none)
    int GetMaterial(int a_index) const {
        return a_index < (int)m_materialCount ? m_materials[a_index] : 0;
    }
    bool GetColor(unsigned int a_index, PackedColor* a_color) const {
        if (a_index < m_colorCount) {
            a_color->m_bytes[0] = m_colors[a_index * 3];
            a_color->m_bytes[1] = m_colors[a_index * 3 + 1];
            a_color->m_bytes[2] = m_colors[a_index * 3 + 2];
            a_color->m_bytes[3] = 0xFF;
            return true;
        }
        return false;
    }
    // The tree walks under a_node
    bool FindSegmentTriangles(const MeshNode* a_node, const Vector3* a_start, const Vector3* a_end,
                              const Vector3* a_move, Array<int>* a_triangles, bool* a_found);
    void CastSegmentNode(const MeshNode* a_node, const Vector3* a_start, const Vector3* a_end,
                         const Vector3* a_move, struct CollisionHit* a_hit);
    bool FindBoxTriangles(const MeshNode* a_node, MeshBoxQuery* a_query, Array<int>* a_triangles, bool* a_found);
    bool FindSphereTriangles(const MeshNode* a_node, const Vector3* a_center, const Vector3* a_radii,
                             Array<int>* a_triangles, bool* a_found);
    void SweepBoxNode(const MeshNode* a_node, MeshSweep* a_sweep);
    // The swept box against a triangle: true if it hits sooner than the sweep's hit so far
    bool SweepBoxTriangle(int a_triangle, MeshSweep* a_sweep);
    void SweepSphereNode(const MeshNode* a_node, MeshSweep* a_sweep);
    bool SweepSphereTriangle(int a_triangle, MeshSweep* a_sweep);

    /* 0x00 */ Vector3 m_min;
    /* 0x0C */ Vector3 m_max;
    /* 0x18 */ Vector3 m_center;
    /* 0x24 */ Vector3 m_extent;  // half extents
    /* 0x30 */ unsigned int m_vertexCount;
    /* 0x34 */ unsigned int m_indexCount;
    /* 0x38 */ unsigned int m_triangleCount;
    /* 0x3C */ unsigned int m_planeCount;
    /* 0x40 */ unsigned int m_nodeCount;
    /* 0x44 */ unsigned int m_materialCount;
    /* 0x48 */ unsigned int m_colorCount;
    /* 0x4C */ char* m_block;
    /* 0x50 */ Vector3* m_vertices;
    /* 0x54 */ unsigned short* m_indices;
    /* 0x58 */ MeshTriangle* m_triangles;
    /* 0x5C */ Plane* m_planes;
    /* 0x60 */ MeshNode* m_nodes;
    /* 0x64 */ int* m_materials;
    /* 0x68 */ unsigned char* m_colors;
    /* 0x6C */ int m_refCount;
};

inline bool BoxesOverlap(const Vector3& a_center, const Vector3& a_extent,
                         const Vector3& a_otherCenter, const Vector3& a_otherExtent) {
    if (fabsf(a_otherCenter.x - a_center.x) > a_extent.x + a_otherExtent.x) {
        return false;
    }
    if (fabsf(a_otherCenter.y - a_center.y) > a_extent.y + a_otherExtent.y) {
        return false;
    }
    if (fabsf(a_otherCenter.z - a_center.z) > a_extent.z + a_otherExtent.z) {
        return false;
    }
    return true;
}

#endif
