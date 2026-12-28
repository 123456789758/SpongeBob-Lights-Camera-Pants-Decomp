// The file name is made up (the original's isn't known).
// Geometry helpers for moving things: whether a point is inside a polygon (and the closest point on
// its edges if not), sliding a velocity along the planes hit (CollisionWorld.cpp), and the first root
// of a quadratic within a range. The names are made up.

#include "engine/EngineTypes.h"
#include "engine/physics/CollisionMath.h"
#include "engine/math/Vector3Normalize.h"

// In this file the vector's default constructor is known (and inlined)
inline Vector3::Vector3() {}

// How far along an edge the point closest to a_point is (0 at its start, 1 at its end); also gives the
// edge and the way from its start to the point
inline void ProjectOnEdge(const Vector3* a_point, const Vector3* a_start, const Vector3* a_end,
                          Vector3* a_edge, Vector3* a_toPoint, float* a_fraction) {
    a_toPoint->x = a_point->x - a_start->x;
    a_toPoint->y = a_point->y - a_start->y;
    a_toPoint->z = a_point->z - a_start->z;
    a_edge->x = a_end->x - a_start->x;
    a_edge->y = a_end->y - a_start->y;
    a_edge->z = a_end->z - a_start->z;
    *a_fraction = Dot(*a_toPoint, *a_edge) / Dot(*a_edge, *a_edge);
}

// The point a_fraction along an edge, kept on it (a_edge is scaled here)
inline void ClampToEdge(const Vector3* a_start, const Vector3* a_end, Vector3* a_edge,
                        float a_fraction, Vector3* a_out) {
    if (a_fraction < 0.0f) {
        *a_out = *a_start;
    } else if (a_fraction > 1.0f) {
        *a_out = *a_end;
    } else {
        *a_edge *= a_fraction;
        a_out->x = a_start->x + a_edge->x;
        a_out->y = a_start->y + a_edge->y;
        a_out->z = a_start->z + a_edge->z;
    }
}

// 0x8001B384
bool PointInPolygon(const Vector3* a_point, const Vector3* a_verts, int a_count,
                    const Vector3* a_normal, Vector3* a_closest) {
    // Test in the plane of the two axes the normal points least along
    float absX = fabsf(a_normal->x);
    float absY = fabsf(a_normal->y);
    float absZ = fabsf(a_normal->z);
    int axisU;
    int axisV;
    int axisNormal;
    if (absZ < absY) {
        if (absY < absX) {
            axisU = 1;
            axisV = 2;
            axisNormal = 0;
        } else {
            axisU = 2;
            axisV = 0;
            axisNormal = 1;
        }
    } else if (absZ < absX) {
        axisU = 1;
        axisV = 2;
        axisNormal = 0;
    } else {
        axisU = 0;
        axisV = 1;
        axisNormal = 2;
    }
    float facing = (*a_normal)[axisNormal];
    bool inside = true;
    const Vector3* end = a_verts + a_count;
    const Vector3* edgeStart = end - 1;
    const Vector3* edgeEnd;
    for (edgeEnd = a_verts; edgeEnd < end; edgeStart = edgeEnd, edgeEnd++) {
        float cross = ((*edgeEnd)[axisU] - (*edgeStart)[axisU]) * ((*a_point)[axisV] - (*edgeStart)[axisV]) -
                      ((*edgeEnd)[axisV] - (*edgeStart)[axisV]) * ((*a_point)[axisU] - (*edgeStart)[axisU]);
        if (cross * facing > 0.0f) {
            inside = false;
            break;
        }
    }
    if (inside) {
        if (a_closest != 0) {
            *a_closest = *a_point;
        }
        return true;
    }
    if (a_closest != 0) {
        // Outside that edge: walk round the edges to the closest point
        Vector3 edge;
        Vector3 toPoint;
        float fraction;
        ProjectOnEdge(a_point, edgeStart, edgeEnd, &edge, &toPoint, &fraction);
        if (fraction < 0.0f) {
            if (edgeEnd > a_verts) {
                *a_closest = *edgeStart;
            } else {
                while (edgeStart > a_verts && fraction < 0.0f) {
                    edgeEnd = edgeStart;
                    edgeStart--;
                    ProjectOnEdge(a_point, edgeStart, edgeEnd, &edge, &toPoint, &fraction);
                }
                ClampToEdge(edgeStart, edgeEnd, &edge, fraction, a_closest);
            }
        } else if (fraction > 1.0f) {
            while (edgeEnd < end - 1 && fraction > 1.0f) {
                edgeStart = edgeEnd;
                edgeEnd++;
                ProjectOnEdge(a_point, edgeStart, edgeEnd, &edge, &toPoint, &fraction);
            }
            ClampToEdge(edgeStart, edgeEnd, &edge, fraction, a_closest);
        } else {
            edge *= fraction;
            a_closest->x = edgeStart->x + edge.x;
            a_closest->y = edgeStart->y + edge.y;
            a_closest->z = edgeStart->z + edge.z;
        }
    }
    return false;
}

// The velocity less its part along the normal (a little more, so it ends up off the plane), less
// a_push more
inline Vector3 ClipVelocity(const Vector3& a_velocity, const Vector3& a_normal, float a_push) {
    float into = Dot(a_normal, a_velocity);
    if (into < 0.0f) {
        into *= 1.001f;
    } else {
        into /= 1.001f;
    }
    Vector3 removed = a_normal * (into - a_push);
    Vector3 result;
    result.x = a_velocity.x - removed.x;
    result.y = a_velocity.y - removed.y;
    result.z = a_velocity.z - removed.z;
    return result;
}

// 0x8001B788
// Slides along each plane it's going into, along the crease between two, and out of a corner of three
bool SlideVelocity(const Vector3* a_normals, int a_count, Vector3* a_velocity) {
    for (int i = 0; i < a_count; i++) {
        const Vector3& normal = a_normals[i];
        if (Dot(*a_velocity, normal) >= 0.1f) {
            continue;
        }
        Vector3 slid = ClipVelocity(*a_velocity, normal, 0.0f);
        for (int j = 0; j < a_count; j++) {
            if (j == i) {
                continue;
            }
            if (Dot(slid, a_normals[j]) >= 0.1f) {
                continue;
            }
            slid = ClipVelocity(slid, a_normals[j], 0.0f);
            if (Dot(slid, normal) >= 0.0f) {
                continue;
            }
            // Into both: go along the crease
            Vector3 crease;
            crease.x = normal.y * a_normals[j].z - normal.z * a_normals[j].y;
            crease.y = normal.z * a_normals[j].x - normal.x * a_normals[j].z;
            crease.z = normal.x * a_normals[j].y - normal.y * a_normals[j].x;
            SetUnitLength(crease);
            slid = crease * Dot(crease, *a_velocity);
            for (int k = 0; k < a_count; k++) {
                if (k == j || k == i || Dot(slid, a_normals[k]) >= 0.1f) {
                    continue;
                }
                // Into a third: push straight off the planes it's going into
                Vector3 sum(0.0f, 0.0f, 0.0f);
                for (int plane = 0; plane < a_count; plane++) {
                    if (Dot(*a_velocity, a_normals[plane]) >= 0.001f) {
                        continue;
                    }
                    sum += a_normals[plane];
                }
                float length = Length(sum);
                if (length > 0.001f) {
                    sum *= 1.0f / length;
                    *a_velocity = ClipVelocity(*a_velocity, sum, 0.0f);
                }
                return true;
            }
        }
        *a_velocity = slid;
    }
    return true;
}

// 0x8001BC5C
bool FindQuadraticRoot(float a_square, float a_linear, float a_constant, float a_maxRoot, float* a_root) {
    float discriminant = a_linear * a_linear - 4.0f * a_square * a_constant;
    if (discriminant < 0.0f) {
        return false;
    }
    float root = sqrtf(discriminant);
    float inverse = 1.0f / (2.0f * a_square);
    float minusRoot = inverse * (-a_linear - root);
    float plusRoot = inverse * (-a_linear + root);
    float first = minusRoot < plusRoot ? minusRoot : plusRoot;
    if (first > 0.0f && first < a_maxRoot) {
        *a_root = first;
        return true;
    }
    return false;
}
