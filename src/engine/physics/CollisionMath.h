#ifndef ENGINE_COLLISIONMATH_H
#define ENGINE_COLLISIONMATH_H

// The file name is made up (the original's isn't known).
// Geometry helpers for moving things (CollisionMath.cpp). The names are made up.

#include "engine/EngineTypes.h"

// Whether a_point (on the plane) is inside the polygon; if not, the nearest point of its edges goes
// to a_closest
bool PointInPolygon(const Vector3* a_point, const Vector3* a_verts, int a_count, const Vector3* a_normal,
                    Vector3* a_closest);
// Slides a_velocity along the planes it goes into (always true)
bool SlideVelocity(const Vector3* a_normals, int a_count, Vector3* a_velocity);
// The smaller root of a_square*x*x + a_linear*x + a_constant, if it's between 0 and a_maxRoot
bool FindQuadraticRoot(float a_square, float a_linear, float a_constant, float a_maxRoot, float* a_root);

#endif
