// The file name is made up (the original's isn't known).
// Clipping a polygon by a frustum's planes, and testing whether a point is inside a polygon (or
// finding the nearest point on it). The names are made up; unknown things keep their address names.
#include "engine/math/Frustum.h"
#include "engine/macros.h"

// 0x80093398
int Frustum::ClipPolygon(const Vector3* a_vertices, int a_count, Vector3* a_out,
                         unsigned int a_mask) {
    // Clipped from one buffer into the other, a plane at a time
#if AVOID_UB
    // Nothing limits the corners, and a polygon with many runs past the buffers and a_out. Only 12
    // are kept; the buffers are twice that, as a plane can give two corners for each one.
    const int MAX_CORNERS = 12;
    Vector3 buffers[2][2 * MAX_CORNERS];
    if (a_count > MAX_CORNERS) {
        a_count = MAX_CORNERS;
    }
#else
    Vector3 buffers[2][12];
#endif
    memcpy(buffers[0], a_vertices, a_count * sizeof(Vector3));
    int current = 0;
    unsigned int bit = 1;
    for (int left = ARRAY_SIZE(m_planes), i = 0; left != 0; left--, i++, bit <<= 1) {
        if (a_mask & bit) {
            a_count = m_planes[i].ClipPolygon(buffers[current], a_count, buffers[current ^ 1]);
            if (a_count == 0) {
                return 0;
            }
#if AVOID_UB
            if (a_count > MAX_CORNERS) {
                a_count = MAX_CORNERS;
            }
#endif
            current ^= 1;
        }
    }
    memcpy(a_out, buffers[current], a_count * sizeof(Vector3));
    return a_count;
}

// a_out = a_left - a_right
static inline void SetDifference(Vector3Inline& a_out, const Vector3Inline& a_left,
                                 const Vector3Inline& a_right) {
    a_out.x = a_left.x - a_right.x;
    a_out.y = a_left.y - a_right.y;
    a_out.z = a_left.z - a_right.z;
}

// The point a_fraction of the way along an edge (a_edge becomes the step)
static inline void PointOnEdge(Vector3Inline* a_out, const Vector3Inline* a_start,
                               Vector3Inline& a_edge, float a_fraction) {
    a_edge.x *= a_fraction;
    a_edge.y *= a_fraction;
    a_edge.z *= a_fraction;
    a_out->x = a_start->x + a_edge.x;
    a_out->y = a_start->y + a_edge.y;
    a_out->z = a_start->z + a_edge.z;
}

// 0x80093480
bool IsPointInPolygon(const Vector3Inline* a_point, const Vector3Inline* a_vertices, int a_count,
                      const Vector3Inline* a_normal, Vector3Inline* a_out) {
    // Tested in 2D, dropping the axis in which the normal is largest
    int axisU;
    int axisV;
    int dropped;
    float absX = fabsf(a_normal->x);
    float absY = fabsf(a_normal->y);
    float absZ = fabsf(a_normal->z);
    if (absZ < absY) {
        if (absY < absX) {
            axisU = 1;
            axisV = 2;
            dropped = 0;
        } else {
            axisU = 2;
            axisV = 0;
            dropped = 1;
        }
    } else if (absZ < absX) {
        axisU = 1;
        axisV = 2;
        dropped = 0;
    } else {
        axisU = 0;
        axisV = 1;
        dropped = 2;
    }
    // Inside if it's on the inner side of every edge
    float facing = (*a_normal)[dropped];
    const Vector3Inline* end = a_vertices + a_count;
    const Vector3Inline* prev = end - 1;
    const Vector3Inline* vertex;
    bool inside = true;
    for (vertex = a_vertices; vertex < end; prev = vertex, vertex++) {
        float side = ((*vertex)[axisU] - (*prev)[axisU]) * ((*a_point)[axisV] - (*prev)[axisV]) -
                     ((*vertex)[axisV] - (*prev)[axisV]) * ((*a_point)[axisU] - (*prev)[axisU]);
        if (side * facing > 0.0f) {
            inside = false;
            break;
        }
    }
    if (inside) {
        if (a_out != 0) {
            *a_out = *a_point;
        }
        return true;
    }
    if (a_out != 0) {
        // The nearest point on the edge it's outside of, going on round the polygon while the
        // nearest point is past the edge's end
        Vector3Inline toPoint;
        Vector3Inline edge;
        SetDifference(toPoint, *a_point, *prev);
        SetDifference(edge, *vertex, *prev);
        float fraction = Dot(toPoint, edge) / edge.LengthSquared();
        if (fraction < 0.0f) {
            if (vertex > a_vertices) {
                *a_out = *prev;
            } else {
                while (prev > a_vertices && fraction < 0.0f) {
                    vertex = prev;
                    prev--;
                    SetDifference(toPoint, *a_point, *prev);
                    SetDifference(edge, *vertex, *prev);
                    fraction = Dot(toPoint, edge) / edge.LengthSquared();
                }
                if (fraction < 0.0f) {
                    *a_out = *prev;
                } else if (fraction > 1.0f) {
                    *a_out = *vertex;
                } else {
                    PointOnEdge(a_out, prev, edge, fraction);
                }
            }
        } else if (fraction > 1.0f) {
            while (vertex < end - 1 && fraction > 1.0f) {
                prev = vertex;
                vertex++;
                SetDifference(toPoint, *a_point, *prev);
                SetDifference(edge, *vertex, *prev);
                fraction = Dot(toPoint, edge) / edge.LengthSquared();
            }
            if (fraction < 0.0f) {
                *a_out = *prev;
            } else if (fraction > 1.0f) {
                *a_out = *vertex;
            } else {
                PointOnEdge(a_out, prev, edge, fraction);
            }
        } else {
            PointOnEdge(a_out, prev, edge, fraction);
        }
    }
    return false;
}
