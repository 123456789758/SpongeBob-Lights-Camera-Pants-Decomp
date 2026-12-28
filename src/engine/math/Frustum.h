#ifndef ENGINE_FRUSTUM_H
#define ENGINE_FRUSTUM_H

// The file name is made up (the original's isn't known).
// View frustums and point-in-polygon tests. The names are made up; unknown things keep their
// address names.

#include "engine/physics/CollisionMeshData.h"

// The near plane's bit (m_planes[0]) in Frustum::ClipPolygon's a_mask
enum { FRUSTUM_NEAR = 1 << 0 };

// A view frustum: its six planes (near, far, left, right, top, bottom), where it's seen from, the
// view's axes and the near and far distances. Set up in FrustumSetup.cpp, used for clipping in
// Frustum.cpp.
class Frustum {
public:
    // 0x8006160C
    virtual ~Frustum() {}
    // Perspective, from the fields of view (radians) across and up
    bool SetPerspective(float a_fovX, float a_fovY, float a_near, float a_far, const Vector3* a_origin,
                        const Vector3* a_forward, const Vector3* a_right, const Vector3* a_up);
    // Box (orthographic), from the half width and height
    bool SetOrthographic(float a_halfWidth, float a_halfHeight, float a_near, float a_far,
                         const Vector3* a_origin, const Vector3* a_forward, const Vector3* a_right,
                         const Vector3* a_up);
    // From six planes (turned round if a_flip)
    bool SetFromPlanes(const Vector3* a_origin, const Vector3* a_forward, const Vector3* a_right,
                       const Vector3* a_up, Plane* a_planes, bool a_flip);
    // Sides through the edges of a polygon (the extent of it seen from a_origin); false if a
    // vertex isn't in front of the near plane
    bool SetThroughPolygon(float a_near, float a_far, const Vector3* a_origin,
                           const Vector3* a_forward, const Vector3* a_right, const Vector3* a_up,
                           const Vector3* a_vertices, int a_count);
    // Sets a_result to the part of this frustum seen through a polygon on a_plane (a portal);
    // false if nothing is
    bool GetPortalFrustum(const Vector3* a_vertices, int a_count, const Plane* a_plane,
                          Frustum* a_result);

    // Clips a polygon by the planes whose bit is set in a_mask; returns the vertex count of the
    // result (0: all clipped away). The result can have at most 12 vertices.
    int ClipPolygon(const Vector3* a_vertices, int a_count, Vector3* a_out, unsigned int a_mask);

    /* 0x04 */ Plane m_planes[6];
    /* 0x64 */ Vector3 m_origin;
    /* 0x70 */ Vector3 m_forward;
    /* 0x7C */ Vector3 m_right;
    /* 0x88 */ Vector3 m_up;
    /* 0x94 */ float m_near;
    /* 0x98 */ float m_far;
};

// Whether a point on a polygon's plane is inside it; a_out (may be NULL) gets the point, or the
// nearest point on the polygon's edge
bool IsPointInPolygon(const Vector3Inline* a_point, const Vector3Inline* a_vertices, int a_count,
                      const Vector3Inline* a_normal, Vector3Inline* a_out);

#endif
