// The file name is made up (the original's isn't known).
// Sphere tests: a sphere against a point, a segment, a polygon and another sphere, still or moving.
// The names are made up; unknown things keep their address names. This file also emits unused weak
// copies of the plane's destructor and of a growable array's starting capacity, which the original's
// linker would have stripped.

#include "engine/physics/CollisionObject.h"
#include "engine/physics/CollisionMeshData.h"
#include "engine/physics/SphereTests.h"
#include "engine/physics/CollisionMath.h"
#include "engine/physics/PointOnLine.h"

inline Vector3::Vector3() {}

// The least a nearest point's distance along a segment may be (both 0). They sit in .sdata, so
// the original kept their zeros as data.
#pragma explicit_zero_data on
float g_polygonEdgeStart = 0.0f;
float g_segmentStart = 0.0f;
#pragma explicit_zero_data reset

// The point a_time times a_delta from a_start. The one for Vector3 differs from PointOnLine.h's only
// in taking a delta that isn't const, which this file's code needs
static inline void PointAlong(Vector3* a_out, const Vector3* a_start, Vector3* a_delta, float a_time) {
    a_out->x = a_delta->x * a_time + a_start->x;
    a_out->y = a_delta->y * a_time + a_start->y;
    a_out->z = a_delta->z * a_time + a_start->z;
}
static inline void PointAlong(Vector3Inline* a_out, const Vector3Inline* a_start, const Vector3Inline* a_delta,
                              float a_time) {
    a_out->x = a_delta->x * a_time + a_start->x;
    a_out->y = a_delta->y * a_time + a_start->y;
    a_out->z = a_delta->z * a_time + a_start->z;
}

static inline float VectorLength(const Vector3Inline& a_vector) {
    return sqrtf(Dot(a_vector, a_vector));
}

// 0x800122D4
bool SpheresOverlap(const Vector3Inline* a_center, float a_radius, float* a_point, float a_pointRadius) {
    float sum = a_radius + a_pointRadius;
    float deltaX = a_center->x - a_point[0];
    float deltaY = a_center->y - a_point[1];
    float deltaZ = a_center->z - a_point[2];
    return deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ < sum * sum;
}

// 0x8001231C
bool SweepSphereSphere(const Vector3Inline* a_start, const Vector3Inline* a_end, const Vector3Inline* a_otherStart,
                       const Vector3Inline* a_otherEnd, float* a_time, Vector3Inline* a_point, float a_radius,
                       float a_otherRadius) {
    float reach = a_radius + a_otherRadius;
    Vector3Inline move = *a_end - *a_start;
    Vector3Inline otherMove = *a_otherEnd - *a_otherStart;
    Vector3Inline relativeMove = otherMove - move;
    Vector3Inline offset = *a_otherStart - *a_start;
    float moveSq = Dot(relativeMove, relativeMove);
    float distanceSq = Dot(offset, offset);
    float reachSq = reach * reach;
    if (moveSq > 0.0f) {
        float approach = Dot(offset, relativeMove);
        if (approach <= 0.0f) {
            if (-moveSq <= approach || distanceSq + (2.0f * approach + moveSq) <= reachSq) {
                float gapSq = distanceSq - reachSq;
                float discriminant = approach * approach - moveSq * gapSq;
                if (discriminant >= 0.0f) {
                    if (gapSq <= 0.0f) {
                        *a_time = 0.0f;
                        Vector3Inline sum = *a_start + *a_otherStart;
                        *a_point = sum * 0.5f;
                    } else {
                        *a_time = -(approach + sqrtf(discriminant)) / moveSq;
                        if (*a_time < 0.0f) {
                            *a_time = 0.0f;
                        } else if (*a_time > 1.0f) {
                            *a_time = 1.0f;
                        }
                        Vector3Inline relative = offset + relativeMove * *a_time;
                        *a_point = *a_start + move * *a_time + relative * (a_radius / reach);
                    }
                    return true;
                }
            }
            return false;
        }
    }
    if (distanceSq <= reachSq) {
        *a_time = 0.0f;
        Vector3Inline sum = *a_start + *a_otherStart;
        *a_point = sum * 0.5f;
        return true;
    }
    return false;
}

// 0x800126A8
bool MovingSpheresTouch(const Vector3Inline* a_start, const Vector3Inline* a_end, const Vector3Inline* a_otherStart,
                        const Vector3Inline* a_otherEnd, float a_radius, float a_otherRadius) {
    float reach = a_radius + a_otherRadius;
    Vector3Inline move = *a_end - *a_start;
    Vector3Inline otherMove = *a_otherEnd - *a_otherStart;
    Vector3Inline relativeMove = otherMove - move;
    Vector3Inline offset = *a_otherStart - *a_start;
    float moveSq = Dot(relativeMove, relativeMove);
    float distanceSq = Dot(offset, offset);
    float reachSq = reach * reach;
    if (moveSq > 0.0f) {
        float approach = Dot(offset, relativeMove);
        if (approach <= 0.0f) {
            if (-moveSq <= approach || distanceSq + (2.0f * approach + moveSq) <= reachSq) {
                if (approach * approach - moveSq * (distanceSq - reachSq) >= 0.0f) {
                    return true;
                }
            }
            return false;
        }
    }
    if (distanceSq <= reachSq) {
        return true;
    }
    return false;
}

// 0x800127BC
bool SphereTouchesPolygon(const Vector3* a_center, Vector3* a_normal,
                          const Vector3* a_verts, int a_count, float a_radius) {
    Plane plane;
    SetPlaneThrough(&plane, a_normal, a_verts[0]);
    float distance = plane.DistanceTo(*a_center);
    if (fabsf(distance) < a_radius) {
        Vector3 closest;
        Vector3 contact;
        PointAlong(&contact, a_center, a_normal, -distance);
        if (PointInPolygon(&contact, a_verts, a_count, a_normal, &closest)) {
            return true;
        }
        Vector3 toClosest = closest - *a_center;
        if (Dot(toClosest, toClosest) < a_radius * a_radius) {
            return true;
        }
    }
    return false;
}

// How far a_point is in front of the plane
static inline float DistanceToPlane(Plane* a_plane, const Vector3Inline* a_point) {
    return a_plane->m_normal.x * a_point->x + a_plane->m_normal.y * a_point->y +
           a_plane->m_normal.z * a_point->z - a_plane->m_distance;
}

// Makes the vector a unit one (zero if it has no length); gives the length it had
static inline float NormalizeInPlace(Vector3Inline* a_vector) {
    float length = VectorLength(*a_vector);
    if (length == 0.0f) {
        a_vector->x = a_vector->y = a_vector->z = 0.0f;
    } else {
        float inverse = 1.0f / length;
        a_vector->x *= inverse;
        a_vector->y *= inverse;
        a_vector->z *= inverse;
    }
    return length;
}

// 0x800128F4
// Tests the polygon's plane, then its corners, then its edges
//! @bug: a hit on a corner or an edge takes its normal from where the sphere started, not from where
//! it is when it touches: Seahorse Stampede's ball bounces off an edge at a slightly wrong angle
bool SweepSpherePolygon(const Vector3Inline* a_start, const Vector3Inline* a_end,
                        const Vector3Inline* a_normal, const Vector3Inline* a_verts, int a_count, float* a_time,
                        Vector3Inline* a_hitNormal, float a_radius) {
    Plane plane;
    SetPlaneThrough(&plane, (Vector3*)a_normal, *(const Vector3*)a_verts);
    Vector3Inline move = *a_end - *a_start;
    float startDistance = DistanceToPlane(&plane, a_start);
    float endDistance = DistanceToPlane(&plane, a_end);

    // Where the sphere first touches the plane, with the start read through a pointer that isn't const:
    // the values already read for the center aren't reused
    Vector3Inline* startPoint = (Vector3Inline*)a_start;
    bool found;
    float planeTime;
    Vector3Inline center;
    if (fabsf(startDistance) <= a_radius) {
        planeTime = 0.0f;
        found = true;
        center = Vector3Inline(startPoint->x, startPoint->y, startPoint->z);
    } else if (startDistance > a_radius && endDistance < a_radius) {
        planeTime = (startDistance - a_radius) / (startDistance - endDistance);
        if (planeTime < 0.0f) {
            planeTime = 0.0f;
            center = Vector3Inline(startPoint->x, startPoint->y, startPoint->z);
        } else {
            PointAlong(&center, a_start, &move, planeTime);
        }
        found = true;
    } else if (startDistance < -a_radius && endDistance > -a_radius) {
        planeTime = (startDistance + a_radius) / (startDistance - endDistance);
        if (planeTime < 0.0f) {
            planeTime = 0.0f;
            center = Vector3Inline(startPoint->x, startPoint->y, startPoint->z);
        } else {
            PointAlong(&center, a_start, &move, planeTime);
        }
        found = true;
    } else {
        found = false;
    }
    if (!found) {
        return false;
    }

    // Inside the polygon?
    Vector3Inline contactPoint;
    if (planeTime <= 0.0f) {
        contactPoint = center - *a_normal * startDistance;
    } else {
        contactPoint = center - *a_normal * a_radius;
    }
    if (PointInPolygon((const Vector3*)&contactPoint, (const Vector3*)a_verts, a_count,
                       (Vector3*)a_normal, 0)) {
        if (a_hitNormal != 0) {
            *a_hitNormal = *a_normal;
        }
        *a_time = planeTime;
        return true;
    }

    *a_time = 1.0f;
    float moveSq = move.x * move.x + move.y * move.y + move.z * move.z;
    float radiusSq = a_radius * a_radius;
    Vector3Inline contact;

    // The corners
    const Vector3Inline* corner = a_verts;
    for (int i = 0; i < a_count; i++) {
        float linear = 2.0f * Dot(move, *a_start - *corner);
        float constant = (*corner - *a_start).LengthSquared() - radiusSq;
        float root;
        if (FindQuadraticRoot(moveSq, linear, constant, *a_time, &root)) {
            *a_time = root;
            contact = *corner;
        }
        corner++;
    }

    // The edges
    Vector3Inline from = *a_start;
    const Vector3Inline* vertex = a_verts;
    for (int i = 0; i < a_count; i++) {
        int j = i + 1;
        if (j == a_count) {
            j = 0;
        }
        Vector3Inline edgeStart = *vertex;
        Vector3Inline edge = a_verts[j] - edgeStart;
        Vector3Inline direction = edge;
        float length = NormalizeInPlace(&direction);
        Vector3Inline fromStart = from - edgeStart;
        float moveAlong = Dot(direction, move);
        float startAlong = Dot(direction, fromStart);
        // Already touching the edge?
        float along =
            startAlong < g_polygonEdgeStart ? g_polygonEdgeStart : (startAlong > length ? length : startAlong);
        Vector3Inline closest;
        PointAlong(&closest, &edgeStart, &direction, along);
        if ((closest - from).LengthSquared() < radiusSq) {
            *a_time = 0.0f;
            if (a_hitNormal != 0) {
                *a_hitNormal = *a_normal;
            }
            return true;
        }
        float square = moveSq - moveAlong * moveAlong;
        float linear = 2.0f * (Dot(move, fromStart) - moveAlong * startAlong);
        float constant = Dot(fromStart, fromStart) - startAlong * startAlong - radiusSq;
        float root;
        if (FindQuadraticRoot(square, linear, constant, *a_time, &root)) {
            Vector3Inline contactCenter;
            PointAlong(&contactCenter, &from, &move, root);
            float contactAlong = Dot(direction, contactCenter - edgeStart);
            if (contactAlong >= 0.0f && contactAlong <= length) {
                *a_time = root;
                PointAlong(&contact, &edgeStart, &direction, contactAlong);
            }
        }
        vertex++;
    }
    if (1.0f == *a_time) {
        return false;
    }
    if (a_hitNormal != 0) {
#if FIX_BUGS
        // From the contact to the center as it is when they touch
        Vector3Inline touchCenter;
        PointAlong(&touchCenter, a_start, &move, *a_time);
        *a_hitNormal = touchCenter - contact;
#else
        a_hitNormal->x = a_start->x - contact.x;
        a_hitNormal->y = a_start->y - contact.y;
        a_hitNormal->z = a_start->z - contact.z;
#endif
        NormalizeInPlace(a_hitNormal);
    }
    return true;
}

// 0x800131B0
bool RayHitsSphere(float a_radius, const Vector3Inline* a_center, const Vector3Inline* a_origin,
                   const Vector3Inline* a_direction, float* a_distance) {
    Vector3Inline toCenter = *a_center - *a_origin;
    float length = VectorLength(toCenter);
    float along = Dot(toCenter, *a_direction);
    *a_distance = a_radius * a_radius - (length * length - along * along);
    if (*a_distance < 0.0) {
        return false;
    }
    *a_distance = along - sqrtf(*a_distance);
    return true;
}

// 0x800133E4
//! @bug: from inside the sphere it gives the point where the segment leaves, but the (negative) time
//! where it would have entered. No effect in the game: Surface Tension's computer players fall
//! into a hole before they could be inside its circle, and the others only use the point
bool SegmentHitsSphere(const Vector3Inline* a_center, const Vector3Inline* a_start,
                       const Vector3Inline* a_end, float* a_time, Vector3Inline* a_point, float a_radius) {
    Vector3Inline move = *a_end - *a_start;
    Vector3Inline fromCenter = *a_start - *a_center;
    float moveSq = Dot(move, move);
    float approach = Dot(fromCenter, move);
    float excess = Dot(fromCenter, fromCenter) - a_radius * a_radius;
    float discriminant = approach * approach - moveSq * excess;
    if (discriminant < 0.0f) {
        return false;
    }
    if (discriminant > 0.0f) {
        float root = sqrtf(discriminant);
        float inverse = 1.0f / moveSq;
        float enter = (-approach - root) * inverse;
        float leave = (-approach + root) * inverse;
        if (enter > 1.0f || leave < 0.0f) {
            return false;
        }
        if (enter >= 0.0f) {
            if (leave > 1.0f) {
                *a_point = *a_start + move * enter;
                *a_time = enter;
                return true;
            }
            *a_point = *a_start + move * enter;
            *a_time = enter;
            return true;
        }
        *a_point = *a_start + move * leave;
#if FIX_BUGS
        *a_time = leave;
#else
        *a_time = enter;
#endif
        return true;
    }
    float enter = -approach / moveSq;
    if (0.0f <= enter && enter <= 1.0f) {
        *a_point = *a_start + move * enter;
        *a_time = enter;
        return true;
    }
    return false;
}

// 0x800136A4
bool SphereTouchesSegment(const Vector3Inline* a_center, float a_radius, const Vector3Inline* a_start,
                          const Vector3Inline* a_end) {
    Vector3Inline segment = *a_end - *a_start;
    float projection = Dot(segment, *a_center - *a_start);
    float lengthSq = Dot(segment, segment);
    float fraction = projection < g_segmentStart ? g_segmentStart : (projection > lengthSq ? lengthSq : projection);
    fraction /= lengthSq;
    Vector3Inline nearest;
    nearest.x = segment.x * fraction + a_start->x;
    nearest.y = segment.y * fraction + a_start->y;
    nearest.z = segment.z * fraction + a_start->z;
    return (*a_center - nearest).LengthSquared() < a_radius * a_radius;
}

// The vector's direction (zero if it has none); returns its length
static inline float GetDirection(const Vector3Inline& a_vector, Vector3Inline& a_direction) {
    a_direction = a_vector;
    float length = sqrtf(a_vector.x * a_vector.x + a_vector.y * a_vector.y + a_vector.z * a_vector.z);
    if (length == 0.0f) {
        a_direction.x = a_direction.y = a_direction.z = 0.0f;
        return length;
    }
    a_direction = a_vector * (1.0f / length);
    return length;
}

// 0x80013784
//! @bug: already touching at the start, it gives the segment's first end as the contact, whichever
//! part is touched. Nothing uses this: Goo-ladiators' check for goo streams meeting never runs
bool SweepSphereSegment(float a_radius, const Vector3Inline* a_start, const Vector3Inline* a_end,
                        const Vector3Inline* a_segmentStart, const Vector3Inline* a_segmentEnd, float* a_time,
                        Vector3Inline* a_contact) {
    Vector3Inline spare;
    if (a_contact == 0) {
        a_contact = &spare;
    }
    if (SphereTouchesSegment(a_start, a_radius, a_segmentStart, a_segmentEnd)) {
        *a_time = 0.0f;
#if FIX_BUGS
        // The segment's nearest point, which is in the sphere
        Vector3Inline segment = *a_segmentEnd - *a_segmentStart;
        float lengthSq = Dot(segment, segment);
        float projection = Dot(segment, *a_start - *a_segmentStart);
        float fraction = projection < 0.0f ? 0.0f : (projection > lengthSq ? lengthSq : projection);
        fraction /= lengthSq;  // not 0: SphereTouchesSegment gives false for a segment of no length
        PointAlong(a_contact, a_segmentStart, &segment, fraction);
#else
        *a_contact = *a_segmentStart;
#endif
        return true;
    }

    float radiusSq = a_radius * a_radius;
    Vector3Inline velocity;
    velocity.x = a_end->x - a_start->x;
    velocity.y = a_end->y - a_start->y;
    velocity.z = a_end->z - a_start->z;
    float velocitySq = Dot(velocity, velocity);
    float root;
    *a_time = 1.0f;

    // The ends
    float linear = 2.0f * Dot(velocity, *a_start - *a_segmentStart);
    float constant = (*a_segmentStart - *a_start).LengthSquared() - radiusSq;
    if (FindQuadraticRoot(velocitySq, linear, constant, *a_time, &root)) {
        *a_time = root;
        *a_contact = *a_segmentStart;
    }
    linear = 2.0f * Dot(velocity, *a_start - *a_segmentEnd);
    constant = (*a_segmentEnd - *a_start).LengthSquared() - radiusSq;
    if (FindQuadraticRoot(velocitySq, linear, constant, *a_time, &root)) {
        *a_time = root;
        *a_contact = *a_segmentEnd;
    }

    // The segment between them
    Vector3Inline from = *a_start;
    Vector3Inline edgeStart = *a_segmentStart;
    Vector3Inline move(a_end->x - from.x, a_end->y - from.y, a_end->z - from.z);
    Vector3Inline edge = *a_segmentEnd - edgeStart;
    Vector3Inline direction;
    float length = GetDirection(edge, direction);
    Vector3Inline fromStart = from - edgeStart;
    float moveAlong = Dot(direction, move);
    float startAlong = Dot(direction, fromStart);
    float square = Dot(move, move) - moveAlong * moveAlong;
    float edgeLinear = 2.0f * (Dot(move, fromStart) - moveAlong * startAlong);
    float edgeConstant = Dot(fromStart, fromStart) - startAlong * startAlong - radiusSq;
    float edgeTime;
    if (FindQuadraticRoot(square, edgeLinear, edgeConstant, *a_time, &edgeTime)) {
        Vector3Inline contactCenter;
        PointAlong(&contactCenter, &from, &move, edgeTime);
        float contactAlong = Dot(direction, contactCenter - edgeStart);
        if (contactAlong >= 0.0f && contactAlong <= length) {
            *a_time = edgeTime;
            PointAlong(a_contact, &edgeStart, &direction, contactAlong);
        }
    }
    return 1.0f != *a_time;
}
