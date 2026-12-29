// The file name is made up (the original's isn't known).
// Box tests: against a sphere (still or swept), another moving box, a polygon (separating axes,
// still or swept), a ray and a segment, and the normals to push a box out. Also the debug draw
// hooks and switches of the collision code.
// The names are made up; unknown things keep their address names.

#include <math.h>
#include <stddef.h>
#include "engine/EngineTypes.h"
#include "engine/macros.h"
#include "engine/physics/CollisionGeometry.h"
#include "engine/physics/SphereTests.h"

// Debug drawing, set by whoever can draw (NULL otherwise): a box, an oriented box, a sphere, a line
// and a polygon. The callers pass different last arguments, so each file declares these itself.
void (*g_drawBox)(const Vector3* center, const Vector3* extent, void* arg);
void (*g_drawOrientedBox)(const Vector3* center, const Vector3* axes,
                          const Vector3Inline* extent, void* arg);
void (*g_drawSphere)(const Vector3* center, void* arg, float radius);
void (*g_drawLine)(const Vector3* start, const Vector3* end, void* color);
void (*g_drawPolygon)(Vector3* verts, int count, void* color);

// COLLISION_DEBUG_ flags (CollisionMeshData.h)
unsigned int g_collisionDebugFlags;

// 0x80005780
// Also records in *a_hitAxis the axis that set the enter time
bool NarrowOverlapTime(float* a_enterTime, float* a_exitTime, int a_axis, int* a_hitAxis, float a_speed,
                       float a_otherMin, float a_otherMax, float a_min, float a_max) {

    if (a_max < a_otherMin) {
        if (a_speed <= 0.0f) {
            return true;
        }
        float inverse = 1.0f / a_speed;
        float time = inverse * (a_otherMin - a_max);
        if (time > *a_enterTime) {
            *a_enterTime = time;
            *a_hitAxis = a_axis;
        }
        if (*a_enterTime > 1.0f) {
            return true;
        }
        time = inverse * (a_otherMax - a_min);
        if (time < *a_exitTime) {
            *a_exitTime = time;
        }
        if (*a_enterTime > *a_exitTime) {
            return true;
        }
    } else if (a_otherMax < a_min) {
        if (a_speed >= 0.0f) {
            return true;
        }
        float inverse = 1.0f / a_speed;
        float time = inverse * (a_otherMax - a_min);
        if (time > *a_enterTime) {
            *a_enterTime = time;
            *a_hitAxis = a_axis;
        }
        if (*a_enterTime > 1.0f) {
            return true;
        }
        time = inverse * (a_otherMin - a_max);
        if (time < *a_exitTime) {
            *a_exitTime = time;
        }
        if (*a_enterTime > *a_exitTime) {
            return true;
        }
    } else if (a_speed > 0.0f) {
        float time = (a_otherMax - a_min) / a_speed;
        if (time < *a_exitTime) {
            *a_exitTime = time;
        }
        if (*a_enterTime > *a_exitTime) {
            return true;
        }
    } else if (a_speed < 0.0f) {
        float time = (a_otherMin - a_max) / a_speed;
        if (time < *a_exitTime) {
            *a_exitTime = time;
        }
        if (*a_enterTime > *a_exitTime) {
            return true;
        }
    }
    return false;
}

// 0x80005910
bool SphereTouchesBox(const float* a_point, const float* a_center, const float* a_extent, float a_radius) {
    float distanceSq = 0.0f;
    for (int i = 0; i < 3; i++) {
        float low = a_center[i] - a_extent[i];
        if (a_point[i] < low) {
            float excess = a_point[i] - low;
            distanceSq += excess * excess;
        } else {
            float high = a_center[i] + a_extent[i];
            if (a_point[i] > high) {
                float excess = a_point[i] - high;
                distanceSq += excess * excess;
            }
        }
    }
    return distanceSq <= a_radius * a_radius;
}

// A sphere moving from a_start to a_end vs a quad in the plane z = 0
static inline bool SweepSphereFaceQuad(const Vector3Inline& a_start, const Vector3Inline& a_end,
                                       const Vector3Inline* a_verts, float a_radius, float* a_time,
                                       Vector3Inline* a_normal) {

    Vector3Inline normal;
    normal.x = 0.0f;
    normal.y = 0.0f;
    normal.z = 1.0f;
    return SweepSpherePolygon(&a_start, &a_end, &normal, a_verts, 4, a_time, a_normal, a_radius);
}

// One face of a box, in the face's frame (in the plane z = 0): a sphere moving by a_delta
static inline bool SweepSphereBoxFace(const Vector3Inline& a_start, const Vector3Inline& a_delta, float a_halfWidth,
                                      float a_halfHeight, float a_radius, float* a_time, Vector3Inline* a_normal) {

    Vector3Inline end;
    end.x = a_start.x + a_delta.x;
    end.y = a_start.y + a_delta.y;
    end.z = a_start.z + a_delta.z;
    Vector3Inline move = end - a_start;
    if (move.z > 0.0f) {
        return false;
    }
    if (end.z > a_radius) {
        return false;
    }
    Vector3Inline verts[4];
    verts[0].x = -a_halfWidth;
    verts[0].y = -a_halfHeight;
    verts[0].z = 0.0f;
    verts[1].x = -a_halfWidth;
    verts[1].y = a_halfHeight;
    verts[1].z = 0.0f;
    verts[2].x = a_halfWidth;
    verts[2].y = a_halfHeight;
    verts[2].z = 0.0f;
    verts[3].x = a_halfWidth;
    verts[3].y = -a_halfHeight;
    verts[3].z = 0.0f;
    return SweepSphereFaceQuad(a_start, end, verts, a_radius, a_time, a_normal);
}

// 0x800059D4
// *a_time is 1 when it misses and 0 when it starts inside; a_normal may be NULL
bool SweepSphereBox(const Vector3Inline* a_start, const Vector3Inline* a_delta, const Vector3Inline* a_center,
                    const Vector3Inline* a_extent, float* a_time, Vector3Inline* a_normal, float a_radius) {

    Vector3Inline offset = *a_start - *a_center;
    float absX = offset.x;
    float absY = offset.y;
    float absZ = offset.z;
    float moveX = a_delta->x;
    float moveY = a_delta->y;
    float moveZ = a_delta->z;
    int signX = 1;
    if (offset.x < 0.0f) {
        absX = -offset.x;
        signX = -1;
        moveX = -moveX;
    }
    int signY = 1;
    if (offset.y < 0.0f) {
        absY = -offset.y;
        signY = -1;
        moveY = -moveY;
    }
    int signZ = 1;
    if (offset.z < 0.0f) {
        absZ = -offset.z;
        signZ = -1;
        moveZ = -moveZ;
    }

    bool testX = false;
    bool testY = false;
    bool testZ = false;
    if (absX <= a_extent->x) {
        if (absY <= a_extent->y) {
            if (absZ <= a_extent->z) {
                *a_time = 0.0f;
                return false;
            }
            testZ = true;
        } else if (absZ <= a_extent->z) {
            testY = true;
        } else {
            testY = true;
            testZ = true;
        }
    } else if (absY <= a_extent->y) {
        if (absZ <= a_extent->z) {
            testX = true;
        } else {
            testX = true;
            testZ = true;
        }
    } else if (absZ <= a_extent->z) {
        testX = true;
        testY = true;
    } else {
        testX = true;
        testY = true;
        testZ = true;
    }

    float faceTime;
    Vector3Inline faceNormal;
    *a_time = 1.0f;
    if (testZ) {
        if (SweepSphereBoxFace(Vector3Inline(absX, absY, absZ - a_extent->z), Vector3Inline(moveX, moveY, moveZ),
                               a_extent->x, a_extent->y,
                               a_radius, &faceTime, &faceNormal) &&
            faceTime < *a_time) {
            *a_time = faceTime;
            if (a_normal != NULL) {
                *a_normal = Vector3Inline(faceNormal.x, faceNormal.y, faceNormal.z);
            }
        }
    }
    if (testY) {
        if (SweepSphereBoxFace(Vector3Inline(absX, absZ, absY - a_extent->y), Vector3Inline(moveX, moveZ, moveY),
                               a_extent->x, a_extent->z,
                               a_radius, &faceTime, &faceNormal) &&
            faceTime < *a_time) {
            *a_time = faceTime;
            if (a_normal != NULL) {
                *a_normal = Vector3Inline(faceNormal.x, faceNormal.z, faceNormal.y);
            }
        }
    }
    if (testX) {
        if (SweepSphereBoxFace(Vector3Inline(absZ, absY, absX - a_extent->x), Vector3Inline(moveZ, moveY, moveX),
                               a_extent->z, a_extent->y,
                               a_radius, &faceTime, &faceNormal) &&
            faceTime < *a_time) {
            *a_time = faceTime;
            if (a_normal != NULL) {
                *a_normal = Vector3Inline(faceNormal.z, faceNormal.y, faceNormal.x);
            }
        }
    }
    if (*a_time == 1.0f) {
        return false;
    }
    if (a_normal != NULL) {
        *a_normal = Vector3Inline(a_normal->x * signX, a_normal->y * signY, a_normal->z * signZ);
    }
    return true;
}

static inline bool BoxesOverlapAtStart(const Vector3Inline& a_center, const Vector3Inline& a_extent,
                                       const Vector3Inline& a_otherCenter,
                                       const Vector3Inline& a_otherExtent) {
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

// 0x80005FA8
// Two moving boxes: true when they meet, with the time of first contact (0-1) in *a_time
bool SweepBoxBox(const Vector3Inline* a_start, const Vector3Inline* a_end, const Vector3Inline* a_extent,
                 const Vector3Inline* a_otherStart, const Vector3Inline* a_otherEnd,
                 const Vector3Inline* a_otherExtent, float* a_time) {
    if (BoxesOverlapAtStart(*a_start, *a_extent, *a_otherStart, *a_otherExtent)) {
        *a_time = 0.0f;
        return true;
    }
    float moveX = a_end->x - a_start->x;
    float moveY = a_end->y - a_start->y;
    float moveZ = a_end->z - a_start->z;
    float otherMoveX = a_otherEnd->x - a_otherStart->x;
    float otherMoveY = a_otherEnd->y - a_otherStart->y;
    float otherMoveZ = a_otherEnd->z - a_otherStart->z;
    Vector3Inline relativeMove;
    relativeMove.x = otherMoveX - moveX;
    relativeMove.y = otherMoveY - moveY;
    relativeMove.z = otherMoveZ - moveZ;
    Vector3Inline enter;
    enter.x = 0.0f;
    enter.y = 0.0f;
    enter.z = 0.0f;
    Vector3Inline exit;
    exit.x = 1.0f;
    exit.y = 1.0f;
    exit.z = 1.0f;
    Vector3Inline boxMin;
    boxMin.x = a_start->x - a_extent->x;
    boxMin.y = a_start->y - a_extent->y;
    boxMin.z = a_start->z - a_extent->z;
    Vector3Inline boxMax;
    boxMax.x = a_start->x + a_extent->x;
    boxMax.y = a_start->y + a_extent->y;
    boxMax.z = a_start->z + a_extent->z;
    Vector3Inline otherMin;
    otherMin.x = a_otherStart->x - a_otherExtent->x;
    otherMin.y = a_otherStart->y - a_otherExtent->y;
    otherMin.z = a_otherStart->z - a_otherExtent->z;
    Vector3Inline otherMax;
    otherMax.x = a_otherStart->x + a_otherExtent->x;
    otherMax.y = a_otherStart->y + a_otherExtent->y;
    otherMax.z = a_otherStart->z + a_otherExtent->z;
    for (int i = 0; i < 3; i++) {
        const float& low = boxMin[i];
        const float& speed = relativeMove[i];
        const float& otherHigh = otherMax[i];
        const float& high = boxMax[i];
        const float& otherLow = otherMin[i];
        // where the other box's sides reach over the move
        if (low > Greater(otherHigh + speed, otherHigh) || high < Lesser(otherLow + speed, otherLow)) {
            return false;
        }
        if (speed != 0.0f) {
            float inverse = 1.0f / speed;
            if (high < otherLow && speed < 0.0f) {
                enter[i] = inverse * (high - otherLow);
            } else if (otherHigh < low && speed > 0.0f) {
                enter[i] = inverse * (low - otherHigh);
            }
            if (otherHigh > low && speed < 0.0f) {
                exit[i] = inverse * (low - otherHigh);
            } else if (high > otherLow && speed > 0.0f) {
                exit[i] = inverse * (high - otherLow);
            }
        }
    }
    float enterTime = enter.y > enter.z ? enter.y : enter.z;
    enterTime = enter.x > enterTime ? enter.x : enterTime;
    float exitTime = exit.y < exit.z ? exit.y : exit.z;
    exitTime = exit.x < exitTime ? exit.x : exitTime;
    if (enterTime > exitTime) {
        return false;
    }
    *a_time = enterTime;
    return true;
}

// The range of the polygon along a_axis
static inline void ProjectPolygon(const Vector3Inline& a_axis, const Vector3Inline* a_verts, int a_count,
                                  float* a_min, float* a_max) {
    float along = Dot(a_axis, a_verts[0]);
    *a_min = along;
    *a_max = along;
    for (int i = 1; i < a_count; i++) {
        along = Dot(a_axis, a_verts[i]);
        if (along < *a_min) {
            *a_min = along;
        } else if (along > *a_max) {
            *a_max = along;
        }
    }
}

static inline void DotInto(const Vector3Inline& a_first, const Vector3Inline& a_second, float* a_dot) {
    *a_dot = a_first.x * a_second.x + a_first.y * a_second.y + a_first.z * a_second.z;
}

// The box's radius along a_axis
static inline float BoxRadiusAlong(const Vector3Inline& a_extent, Vector3Inline& a_axis) {
    return a_extent.x * fabsf(a_axis[0]) + a_extent.y * fabsf(a_axis[1]) + a_extent.z * fabsf(a_axis[2]);
}

// The box's radius along a coordinate axis
static inline float BoxRadiusAlong(const Vector3Inline& a_extent, int a_axisIndex) {
    return a_extent[a_axisIndex];
}

// 0x8000638C
// Separating axes: the polygon's plane, the box's axes and their crosses with the polygon's
// edges. At most 16 vertices
bool BoxTouchesPolygon(const Vector3Inline* a_center, const Vector3Inline* a_extent, Vector3Inline* a_normal,
                       const Vector3Inline* a_verts, int a_count) {

    Vector3 edges[16];
#if AVOID_UB
    // more corners than this would run past the edges
    if (a_count > ARRAY_SIZE(edges)) {
        a_count = ARRAY_SIZE(edges);
    }
#endif
    static Vector3Inline axes[3] = {Vector3Inline(1.0f, 0.0f, 0.0f), Vector3Inline(0.0f, 1.0f, 0.0f),
                                    Vector3Inline(0.0f, 0.0f, 1.0f)};

    Vector3Inline axis;
    float min, max;
    float planeDistance;
    DotInto(*a_normal, a_verts[0], &planeDistance);
    float middle = Dot(*a_normal, *a_center);
    float radius = BoxRadiusAlong(*a_extent, *a_normal);
    float high = middle + radius;
    float low = middle - radius;
    if (high < planeDistance || planeDistance < low) {
        return false;
    }

    for (int i = 0; i < ARRAY_SIZE(axes); i++) {
        axis = axes[i];
        ProjectPolygon(axis, a_verts, a_count, &min, &max);
        float middle = Dot(axis, *a_center);
        float radius = BoxRadiusAlong(*a_extent, i);
        float high = middle + radius;
        float low = middle - radius;
        if (high < min || max < low) {
            return false;
        }
    }

    for (int i = 0, j = a_count - 1; i < a_count; j = i, i++) {
        edges[i].x = a_verts[i].x - a_verts[j].x;
        edges[i].y = a_verts[i].y - a_verts[j].y;
        edges[i].z = a_verts[i].z - a_verts[j].z;
    }

    for (int i = 0; i < a_count; i++) {
        for (int k = 0; k < ARRAY_SIZE(axes); k++) {
            const Vector3& edge = edges[i];
            const Vector3Inline& boxAxis = axes[k];
            axis.x = edge.y * boxAxis.z - edge.z * boxAxis.y;
            axis.y = edge.z * boxAxis.x - edge.x * boxAxis.z;
            axis.z = edge.x * boxAxis.y - edge.y * boxAxis.x;
            ProjectPolygon(axis, a_verts, a_count, &min, &max);
            float middle = Dot(axis, *a_center);
            float radius = BoxRadiusAlong(*a_extent, axis);
            float high = middle + radius;
            float low = middle - radius;
            if (high < min || max < low) {
                return false;
            }
        }
    }
    return true;
}

// 0x80006998
// BoxTouchesPolygon over a move, narrowing the overlap time on each axis. When they meet, the
// time (0-1) goes in *a_time and the axis they meet across in *a_hitNormal (may be NULL).
// At most 10 vertices
bool SweepBoxPolygon(const Vector3Inline* a_start, const Vector3Inline* a_end, const Vector3Inline* a_extent,
                     const Vector3Inline* a_normal, const Vector3Inline* a_verts, int a_count, float* a_time,
                     Vector3Inline* a_hitNormal) {

    Vector3 edges[10];
#if AVOID_UB
    // more corners than this would run past the edges
    if (a_count > ARRAY_SIZE(edges)) {
        a_count = ARRAY_SIZE(edges);
    }
#endif
    int hitAxis = 0;
    float enterTime = 0.0f;
    float exitTime = 3.4028235e38f;
    static Vector3Inline axes[3] = {Vector3Inline(1.0f, 0.0f, 0.0f), Vector3Inline(0.0f, 1.0f, 0.0f),
                                    Vector3Inline(0.0f, 0.0f, 1.0f)};

    Vector3Inline move;
    move.x = a_end->x - a_start->x;
    move.y = a_end->y - a_start->y;
    move.z = a_end->z - a_start->z;

    int i;
    enterTime = 0.0f;
    exitTime = 3.4028235e38f;
    float planeDistance = Dot(*a_normal, a_verts[0]);
    float middle = Dot(*a_normal, *a_start);
    float radius = a_extent->x * fabsf(a_normal->x) + a_extent->y * fabsf(a_normal->y) +
                   a_extent->z * fabsf(a_normal->z);
    if (NarrowOverlapTime(&enterTime, &exitTime, 1, &hitAxis, Dot(*a_normal, move), planeDistance, planeDistance,
                          middle - radius, middle + radius)) {
        return false;
    }

    for (int i = 0; i < ARRAY_SIZE(axes); i++) {
        float min, max;
        Vector3Inline axis = axes[i];
        ProjectPolygon(axis, a_verts, a_count, &min, &max);
        float middle = Dot(axis, *a_start);
        float radius = BoxRadiusAlong(*a_extent, i);
        if (NarrowOverlapTime(&enterTime, &exitTime, i + 2, &hitAxis, Dot(axis, move), min, max, middle - radius,
                              middle + radius)) {
            return false;
        }
    }

    int j;
    for (j = a_count - 1, i = 0; i < a_count; j = i, i++) {
        edges[i].x = a_verts[i].x - a_verts[j].x;
        edges[i].y = a_verts[i].y - a_verts[j].y;
        edges[i].z = a_verts[i].z - a_verts[j].z;
    }

    for (i = 0; i < a_count; i++) {
        for (int k = 0; k < ARRAY_SIZE(axes); k++) {
            const Vector3& edge = edges[i];
            const Vector3Inline& boxAxis = axes[k];
            Vector3Inline axis;
            axis.x = edge.y * boxAxis.z - edge.z * boxAxis.y;
            axis.y = edge.z * boxAxis.x - edge.x * boxAxis.z;
            axis.z = edge.x * boxAxis.y - edge.y * boxAxis.x;
            float min, max;
            ProjectPolygon(axis, a_verts, a_count, &min, &max);
            float middle = Dot(axis, *a_start);
            float radius = BoxRadiusAlong(*a_extent, axis);
            if (NarrowOverlapTime(&enterTime, &exitTime, i * 4 + k + 5, &hitAxis, Dot(axis, move), min, max,
                                  middle - radius, middle + radius)) {
                return false;
            }
        }
    }

    *a_time = enterTime;
    if (a_hitNormal != NULL) {
        // hitAxis: 1 the polygon's plane, 2-4 the box's axes, 5 + edge * 4 + box axis their crosses
        switch (hitAxis) {
        case 0:
            *a_hitNormal = *a_normal;
            break;
        case 1:
            *a_hitNormal = *a_normal;
            break;
        case 2:
        case 3:
        case 4: {
            int axisIndex = hitAxis - 2;
            a_hitNormal->x = axes[axisIndex].x;
            a_hitNormal->y = axes[axisIndex].y;
            a_hitNormal->z = axes[axisIndex].z;
            break;
        }
        default: {
            int axisIndex = (hitAxis - 5) & 3;
            int edgeIndex = (hitAxis - 5) / 4;
            a_hitNormal->x = axes[axisIndex].y * edges[edgeIndex].z - axes[axisIndex].z * edges[edgeIndex].y;
            a_hitNormal->y = axes[axisIndex].z * edges[edgeIndex].x - axes[axisIndex].x * edges[edgeIndex].z;
            a_hitNormal->z = axes[axisIndex].x * edges[edgeIndex].y - axes[axisIndex].y * edges[edgeIndex].x;
            float length = sqrtf(a_hitNormal->x * a_hitNormal->x + a_hitNormal->y * a_hitNormal->y +
                                 a_hitNormal->z * a_hitNormal->z);
            if (length == 0.0f) {
                a_hitNormal->x = a_hitNormal->y = a_hitNormal->z = 0.0f;
            } else {
                float inverse = 1.0f / length;
                a_hitNormal->x *= inverse;
                a_hitNormal->y *= inverse;
                a_hitNormal->z *= inverse;
            }
            break;
        }
        }
    }
    return true;
}

// 0x80007338
// True when the ray meets the box; *a_time is where it enters (or leaves, if it starts inside)
//! @bug: an axis the ray runs parallel to is skipped, so it can hit a box it passes beside. No
//! effect in the game: only boxes the ray really touches are tested
bool RayHitsBox(const Vector3Inline* a_center, const Vector3Inline* a_extent, const Vector3Inline* a_origin,
                const Vector3Inline* a_direction, float* a_time) {

    Vector3Inline offset;
    offset.x = a_center->x - a_origin->x;
    offset.y = a_center->y - a_origin->y;
    offset.z = a_center->z - a_origin->z;
    float enterTime = -3.4028235e38f;
    float exitTime = 3.4028235e38f;
    float inverse;
    float nearTime;
    float farTime;
    float swap;
    float speed;
#if FIX_BUGS
    // Parallel to an axis and beside the box on it: passes it
    if ((fabsf(a_direction->x) <= 1e-6f && fabsf(offset.x) > a_extent->x) ||
        (fabsf(a_direction->y) <= 1e-6f && fabsf(offset.y) > a_extent->y) ||
        (fabsf(a_direction->z) <= 1e-6f && fabsf(offset.z) > a_extent->z)) {
        return false;
    }
#endif
    speed = a_direction->x;
    if (fabsf(speed) > 1e-6f) {
        inverse = 1.0f / speed;
        nearTime = inverse * (offset.x + a_extent->x);
        farTime = inverse * (offset.x - a_extent->x);
        if (nearTime > farTime) {
            swap = nearTime;
            nearTime = farTime;
            farTime = swap;
        }
        if (nearTime > enterTime) {
            enterTime = nearTime;
        }
        if (farTime < exitTime) {
            exitTime = farTime;
        }
        if (enterTime > exitTime) {
            return false;
        }
        if (exitTime < 0.0f) {
            return false;
        }
    }
    speed = a_direction->y;
    if (fabsf(speed) > 1e-6f) {
        inverse = 1.0f / speed;
        nearTime = inverse * (offset.y + a_extent->y);
        farTime = inverse * (offset.y - a_extent->y);
        if (nearTime > farTime) {
            swap = nearTime;
            nearTime = farTime;
            farTime = swap;
        }
        if (nearTime > enterTime) {
            enterTime = nearTime;
        }
        if (farTime < exitTime) {
            exitTime = farTime;
        }
        if (enterTime > exitTime) {
            return false;
        }
        if (exitTime < 0.0f) {
            return false;
        }
    }
    speed = a_direction->z;
    if (fabsf(speed) > 1e-6f) {
        inverse = 1.0f / speed;
        nearTime = inverse * (offset.z + a_extent->z);
        farTime = inverse * (offset.z - a_extent->z);
        if (nearTime > farTime) {
            swap = nearTime;
            nearTime = farTime;
            farTime = swap;
        }
        if (nearTime > enterTime) {
            enterTime = nearTime;
        }
        if (farTime < exitTime) {
            exitTime = farTime;
        }
        if (enterTime > exitTime) {
            return false;
        }
        if (exitTime < 0.0f) {
            return false;
        }
    }
    if (enterTime > 0.0f) {
        *a_time = enterTime;
    } else {
        *a_time = exitTime;
    }
    return true;
}

// 0x80007518
// Separating axes: the box's three and their crosses with the segment
bool SegmentTouchesBox(const Vector3* a_center, const Vector3* a_extent, const Vector3* a_start,
                       const Vector3* a_end) {
    float halfX = (a_end->x - a_start->x) / 2.0f;
    float halfY = (a_end->y - a_start->y) / 2.0f;
    float halfZ = (a_end->z - a_start->z) / 2.0f;
    float middleX = (a_start->x + halfX) - a_center->x;
    float middleY = (a_start->y + halfY) - a_center->y;
    float middleZ = (a_start->z + halfZ) - a_center->z;
    float absX = fabsf(halfX);
    if (fabsf(middleX) > absX + a_extent->x) {
        return false;
    }
    float absY = fabsf(halfY);
    if (fabsf(middleY) > absY + a_extent->y) {
        return false;
    }
    float absZ = fabsf(halfZ);
    if (fabsf(middleZ) > absZ + a_extent->z) {
        return false;
    }
    float crossX = halfY * middleZ - halfZ * middleY;
    float crossY = halfZ * middleX - halfX * middleZ;
    float crossZ = halfX * middleY - halfY * middleX;
    if (fabsf(crossX) > absZ * a_extent->y + absY * a_extent->z) {
        return false;
    }
    if (fabsf(crossY) > absZ * a_extent->x + absX * a_extent->z) {
        return false;
    }
    if (fabsf(crossZ) > absY * a_extent->x + absX * a_extent->y) {
        return false;
    }
    return true;
}

// 0x80007680
bool SegmentHitsBox(const Vector3Inline* a_center, const Vector3Inline* a_extent, const Vector3Inline* a_start,
                    const Vector3Inline* a_end, float* a_time) {

    Vector3Inline offset;
    offset.x = a_center->x - a_start->x;
    offset.y = a_center->y - a_start->y;
    offset.z = a_center->z - a_start->z;
    if (fabsf(offset.x) <= a_extent->x && fabsf(offset.y) <= a_extent->y && fabsf(offset.z) <= a_extent->z) {
        *a_time = 0.0f;
        return true;
    }
    offset.x = a_end->x - a_start->x;
    offset.y = a_end->y - a_start->y;
    offset.z = a_end->z - a_start->z;
    return RayHitsBox(a_center, a_extent, a_start, &offset, a_time);
}

// 0x8000775C
// The first axis the box is moving into the other on, else (already overlapping) the one it's
// deepest along
void GetPushNormal(const Vector3Inline* a_center, const Vector3Inline* a_extent, const Vector3Inline* a_otherCenter,
                   const Vector3Inline* a_otherExtent, const Vector3Inline* a_velocity, Vector3Inline* a_normal) {

    int i;
    Vector3Inline offset = *a_center - *a_otherCenter;
    offset.x *= 1.01f;
    offset.y *= 1.01f;
    offset.z *= 1.01f;
    Vector3Inline reach = *a_extent + *a_otherExtent;
    a_normal->x = a_normal->y = a_normal->z = 0.0f;
    for (i = 0; i < 3; i++) {
        if (offset[i] >= reach[i] && (*a_velocity)[i] < 0.0f) {
            (*a_normal)[i] = 1.0f;
            break;
        }
        if (offset[i] <= -reach[i] && (*a_velocity)[i] > 0.0f) {
            (*a_normal)[i] = -1.0f;
            break;
        }
    }
    if (i == 3) {
        float absX = fabsf(offset.x);
        float absY = fabsf(offset.y);
        float absZ = fabsf(offset.z);
        int axis;
        if (absX > absY) {
            if (absX > absZ) {
                axis = 0;
            } else {
                axis = 2;
            }
        } else {
            if (absY > absZ) {
                axis = 1;
            } else {
                axis = 2;
            }
        }
        if (offset[axis] < 0.0f) {
            (*a_normal)[axis] = -1.0f;
        } else {
            (*a_normal)[axis] = 1.0f;
        }
    }
}

// 0x800079AC
// Points towards a_point on each axis it's beyond the box (inset a little) on; zero inside
void GetBoxNormal(const Vector3Inline* a_center, const Vector3Inline* a_extent, const Vector3Inline* a_point,
                  Vector3Inline* a_normal) {
    a_normal->x = a_normal->y = a_normal->z = 0.0f;
    if (a_point->x > a_center->x + (a_extent->x - 0.001f)) {
        a_normal->x = 1.0f;
    } else if (a_point->x < a_center->x - (a_extent->x - 0.001f)) {
        a_normal->x = -1.0f;
    }
    if (a_point->y > a_center->y + (a_extent->y - 0.001f)) {
        a_normal->y = 1.0f;
    } else if (a_point->y < a_center->y - (a_extent->y - 0.001f)) {
        a_normal->y = -1.0f;
    }
    if (a_point->z > a_center->z + (a_extent->z - 0.001f)) {
        a_normal->z = 1.0f;
    } else if (a_point->z < a_center->z - (a_extent->z - 0.001f)) {
        a_normal->z = -1.0f;
    }
    float length = sqrtf(a_normal->x * a_normal->x + a_normal->y * a_normal->y + a_normal->z * a_normal->z);
    if (length == 0.0f) {
        a_normal->x = a_normal->y = a_normal->z = 0.0f;
    } else {
        float inverse = 1.0f / length;
        a_normal->x *= inverse;
        a_normal->y *= inverse;
        a_normal->z *= inverse;
    }
}
