#ifndef ENGINE_COLLISIONGEOMETRY_H
#define ENGINE_COLLISIONGEOMETRY_H

// The file name is made up (the original's isn't known).
// The tests between boxes, spheres, polygons, rays and segments (CollisionGeometry.cpp,
// OrientedBoxTests.cpp). The names are made up; unknown things keep their address names.

#include "engine/EngineTypes.h"

// Narrows the time (*a_enterTime to *a_exitTime) in which a box's range on an axis (a_min to
// a_max), moving at a_speed, overlaps a still range; true if they never do
bool NarrowOverlapTime(float* a_enterTime, float* a_exitTime, int a_axis, int* a_hitAxis, float a_speed,
                       float a_otherMin, float a_otherMax, float a_min, float a_max);
// Boxes are given by their center and half extents
bool SphereTouchesBox(const float* a_point, const float* a_center, const float* a_extent, float a_radius);
// A sphere moving by a_delta: when it first touches the box (*a_time) and the face's normal
bool SweepSphereBox(const Vector3Inline* a_start, const Vector3Inline* a_delta, const Vector3Inline* a_center,
                    const Vector3Inline* a_extent, float* a_time, Vector3Inline* a_normal, float a_radius);
bool SweepBoxBox(const Vector3Inline* a_start, const Vector3Inline* a_end, const Vector3Inline* a_extent,
                 const Vector3Inline* a_otherStart, const Vector3Inline* a_otherEnd,
                 const Vector3Inline* a_otherExtent, float* a_time);
// The polygons are convex, with a_count vertices
bool BoxTouchesPolygon(const Vector3Inline* a_center, const Vector3Inline* a_extent, Vector3Inline* a_normal,
                       const Vector3Inline* a_verts, int a_count);
bool SweepBoxPolygon(const Vector3Inline* a_start, const Vector3Inline* a_end, const Vector3Inline* a_extent,
                     const Vector3Inline* a_normal, const Vector3Inline* a_verts, int a_count, float* a_time,
                     Vector3Inline* a_hitNormal);
bool RayHitsBox(const Vector3Inline* a_center, const Vector3Inline* a_extent, const Vector3Inline* a_origin,
                const Vector3Inline* a_direction, float* a_time);
bool SegmentTouchesBox(const Vector3* a_center, const Vector3* a_extent, const Vector3* a_start,
                       const Vector3* a_end);
// RayHitsBox for a segment; it may start inside the box (*a_time = 0)
bool SegmentHitsBox(const Vector3Inline* a_center, const Vector3Inline* a_extent, const Vector3Inline* a_start,
                    const Vector3Inline* a_end, float* a_time);
// The normal to push a box moving at a_velocity back out of another one
void GetPushNormal(const Vector3Inline* a_center, const Vector3Inline* a_extent, const Vector3Inline* a_otherCenter,
                   const Vector3Inline* a_otherExtent, const Vector3Inline* a_velocity, Vector3Inline* a_normal);
// The normal of the box at a_point
void GetBoxNormal(const Vector3Inline* a_center, const Vector3Inline* a_extent, const Vector3Inline* a_point,
                  Vector3Inline* a_normal);
// The half extents, along the world axes, of a box rotated by a_matrix
void GetRotatedExtent(const Vector3Inline* a_extent, const float (*a_matrix)[4], Vector3Inline* a_out);
bool OrientedBoxesOverlap(const OrientedBox* a_first, const OrientedBox* a_second);
// A sphere vs an oriented box
bool SphereTouchesOrientedBox(float a_radius, const Vector3Inline* a_center, const OrientedBox* a_box);

#endif
