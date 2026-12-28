#ifndef ENGINE_SPHERETESTS_H
#define ENGINE_SPHERETESTS_H

// The file name is made up (the original's isn't known).
// Sphere tests (SphereTests.cpp): a sphere against a point, a segment, a polygon and another sphere,
// still or moving. The names are made up; unknown things keep their address names.

#include "engine/EngineTypes.h"

// Whether a sphere touches the sphere around a_point
bool SpheresOverlap(const Vector3Inline* a_center, float a_radius, float* a_point, float a_pointRadius);
// Where two moving spheres first touch: the time (0-1) and the point
bool SweepSphereSphere(const Vector3Inline* a_start, const Vector3Inline* a_end, const Vector3Inline* a_otherStart,
                       const Vector3Inline* a_otherEnd, float* a_time, Vector3Inline* a_point, float a_radius,
                       float a_otherRadius);
// Whether two moving spheres touch
bool MovingSpheresTouch(const Vector3Inline* a_start, const Vector3Inline* a_end, const Vector3Inline* a_otherStart,
                        const Vector3Inline* a_otherEnd, float a_radius, float a_otherRadius);
// Whether a sphere touches a polygon
bool SphereTouchesPolygon(const Vector3* a_center, Vector3* a_normal, const Vector3* a_verts, int a_count,
                          float a_radius);
// Where a moving sphere first touches a polygon: the time (0-1) and the normal there (may be NULL)
bool SweepSpherePolygon(const Vector3Inline* a_start, const Vector3Inline* a_end, const Vector3Inline* a_normal,
                        const Vector3Inline* a_verts, int a_count, float* a_time, Vector3Inline* a_hitNormal,
                        float a_radius);
// How far along a ray (a_direction of length 1) it first meets a sphere
bool RayHitsSphere(float a_radius, const Vector3Inline* a_center, const Vector3Inline* a_origin,
                   const Vector3Inline* a_direction, float* a_distance);
// Where a segment first enters a sphere: the time (0-1) and the point
bool SegmentHitsSphere(const Vector3Inline* a_center, const Vector3Inline* a_start, const Vector3Inline* a_end,
                       float* a_time, Vector3Inline* a_point, float a_radius);
// Whether a sphere touches a segment
bool SphereTouchesSegment(const Vector3Inline* a_center, float a_radius, const Vector3Inline* a_start,
                          const Vector3Inline* a_end);
// Where a moving sphere first touches a segment: the time (0-1) and the point of the segment it
// touches (a_contact may be NULL)
bool SweepSphereSegment(float a_radius, const Vector3Inline* a_start, const Vector3Inline* a_end,
                        const Vector3Inline* a_segmentStart, const Vector3Inline* a_segmentEnd, float* a_time,
                        Vector3Inline* a_contact);

#endif
