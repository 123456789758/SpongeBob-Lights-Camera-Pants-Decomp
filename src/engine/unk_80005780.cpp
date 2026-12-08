// The file name is made up (the original's isn't known).
// The collision tests between boxes and other shapes: sphere, swept sphere, moving box, polygon
// (separating axes, also swept), ray and segment, plus the push-out normal of a box off another box
// or a point. Also the debug draw hooks and switches the collision code uses. The functions keep
// their address names.
// NON-MATCHING: 6 of 11 functions still differ (each has a note); the other 5 differ only in their
// literal pools' names.
#include <math.h>
#include <stddef.h>
#include "engine/unk_types.h"

// Debug drawing, set by whoever can draw (0 otherwise): a box (center, half extents), an oriented
// box (center, axes, half extents), a sphere, something set at 0x8001EE10, and a polygon (vertices,
// count, color). The callers pass their own last arguments, so each file declares these itself.
void (*lbl_804E6708)(const Struct_80007C74* center, const Struct_80007C74* extent, void* arg);
void (*lbl_804E670C)(const Struct_80007C74* center, const Struct_80007C74* axes,
                     const Struct_800059D4* extent, void* arg);
void (*lbl_804E6710)(const Struct_80007C74* center, void* arg, float radius);
void* lbl_804E6714;
void (*lbl_804E6718)(Struct_80007C74* verts, int count, void* color);

// Debug switches: bit 0 makes every polygon two-sided
unsigned int lbl_804E671C;

// One axis of a segment/box slab test: narrows [*tmin, *tmax] (and records the axis that set
// *tmin); true when the segment misses
bool fn_80005780(float* tmin, float* tmax, int axis, int* hitAxis, float dir, float a, float b,
                 float c, float d) {
    if (d < a) {
        if (dir <= 0.0f) {
            return true;
        }
        float inv = 1.0f / dir;
        float t = inv * (a - d);
        if (t > *tmin) {
            *tmin = t;
            *hitAxis = axis;
        }
        if (*tmin > 1.0f) {
            return true;
        }
        t = inv * (b - c);
        if (t < *tmax) {
            *tmax = t;
        }
        if (*tmin > *tmax) {
            return true;
        }
    } else if (b < c) {
        if (dir >= 0.0f) {
            return true;
        }
        float inv = 1.0f / dir;
        float t = inv * (b - c);
        if (t > *tmin) {
            *tmin = t;
            *hitAxis = axis;
        }
        if (*tmin > 1.0f) {
            return true;
        }
        t = inv * (a - d);
        if (t < *tmax) {
            *tmax = t;
        }
        if (*tmin > *tmax) {
            return true;
        }
    } else if (dir > 0.0f) {
        float t = (b - c) / dir;
        if (t < *tmax) {
            *tmax = t;
        }
        if (*tmin > *tmax) {
            return true;
        }
    } else if (dir < 0.0f) {
        float t = (a - d) / dir;
        if (t < *tmax) {
            *tmax = t;
        }
        if (*tmin > *tmax) {
            return true;
        }
    }
    return false;
}

// Point vs box (center, half extents) within a radius: the squared distance from the point to the
// box is at most radius^2
bool fn_80005910(float* point, float* center, float* extent, float radius) {
    // NON-MATCHING: the unrolled loop's second axis loads with lfsu (the pointers move on by one)
    // and its third at 4(r); ours loads at 4(r) and 8(r).
    float dist = 0.0f;
    for (int i = 0; i < 3; i++, point++, center++, extent++) {
        float lo = *center - *extent;
        if (*point < lo) {
            float d = *point - lo;
            dist += d * d;
        } else {
            float hi = *center + *extent;
            if (*point > hi) {
                float d = *point - hi;
                dist += d * d;
            }
        }
    }
    return dist <= radius * radius;
}

// Moving sphere vs polygon (0x800128F4)
bool fn_800128F4(const Struct_800059D4* start, const Struct_800059D4* end, const Struct_800059D4* normal, const Struct_800059D4* verts,
                 int count, float* t, Struct_800059D4* hit, float radius);

// A sphere moving from start to end vs the four-sided polygon verts, which lies in the plane z = 0
static inline bool fn_800059D4_poly(const Struct_800059D4& start, const Struct_800059D4& end, const Struct_800059D4* verts,
                                    float radius, float* t, Struct_800059D4* hit) {
    Struct_800059D4 normal;
    normal.x = 0.0f;
    normal.y = 0.0f;
    normal.z = 1.0f;
    return fn_800128F4(&start, &end, &normal, verts, 4, t, hit, radius);
}

// One face of a box for fn_800059D4, in the face's frame (it lies in the plane z = 0, with half
// extents ea and eb): a sphere moving from start by delta
static inline bool fn_800059D4_face(const Struct_800059D4& start, const Struct_800059D4& delta, float ea, float eb,
                                    float radius, float* t, Struct_800059D4* hit) {
    Struct_800059D4 end;
    end.x = start.x + delta.x;
    end.y = start.y + delta.y;
    end.z = start.z + delta.z;
    if (end.z - start.z > 0.0f) {
        return false;
    }
    if (end.z > radius) {
        return false;
    }
    Struct_800059D4 verts[4];
    verts[0].x = -ea;
    verts[0].y = -eb;
    verts[0].z = 0.0f;
    verts[1].x = -ea;
    verts[1].y = eb;
    verts[1].z = 0.0f;
    verts[2].x = ea;
    verts[2].y = eb;
    verts[2].z = 0.0f;
    verts[3].x = ea;
    verts[3].y = -eb;
    verts[3].z = 0.0f;
    return fn_800059D4_poly(start, end, verts, radius, t, hit);
}

// A sphere (radius) moving from start by delta vs a box (center, half extents): the earliest hit
// time in *t (1 when none, 0 when it starts inside) and the face's normal in *normal (if given)
bool fn_800059D4(const Struct_800059D4* start, const Struct_800059D4* delta, const Struct_800059D4* center, const Struct_800059D4* extent,
                 float* t, Struct_800059D4* normal, float radius) {
    // NON-MATCHING: same instructions; the face tests' float registers are numbered one apart.
    Struct_800059D4 d = *start - *center;
    float x = d.x;
    float y = d.y;
    float z = d.z;
    float dx = delta->x;
    float dy = delta->y;
    float dz = delta->z;
    int sx = 1;
    if (d.x < 0.0f) {
        x = -d.x;
        sx = -1;
        dx = -dx;
    }
    int sy = 1;
    if (d.y < 0.0f) {
        y = -d.y;
        sy = -1;
        dy = -dy;
    }
    int sz = 1;
    if (d.z < 0.0f) {
        z = -d.z;
        sz = -1;
        dz = -dz;
    }

    bool testX = false;
    bool testY = false;
    bool testZ = false;
    if (x <= extent->x) {
        if (y <= extent->y) {
            if (z <= extent->z) {
                *t = 0.0f;
                return false;
            }
            testZ = true;
        } else if (z <= extent->z) {
            testY = true;
        } else {
            testY = true;
            testZ = true;
        }
    } else if (y <= extent->y) {
        if (z <= extent->z) {
            testX = true;
        } else {
            testX = true;
            testZ = true;
        }
    } else if (z <= extent->z) {
        testX = true;
        testY = true;
    } else {
        testX = true;
        testY = true;
        testZ = true;
    }

    float hitT;
    Struct_800059D4 hit;
    *t = 1.0f;
    if (testZ) {
        if (fn_800059D4_face(Struct_800059D4(x, y, z - extent->z), Struct_800059D4(dx, dy, dz), extent->x, extent->y,
                             radius, &hitT, &hit) &&
            hitT < *t) {
            *t = hitT;
            if (normal != NULL) {
                *normal = Struct_800059D4(hit.x, hit.y, hit.z);
            }
        }
    }
    if (testY) {
        if (fn_800059D4_face(Struct_800059D4(x, z, y - extent->y), Struct_800059D4(dx, dz, dy), extent->x, extent->z,
                             radius, &hitT, &hit) &&
            hitT < *t) {
            *t = hitT;
            if (normal != NULL) {
                *normal = Struct_800059D4(hit.x, hit.z, hit.y);
            }
        }
    }
    if (testX) {
        if (fn_800059D4_face(Struct_800059D4(z, y, x - extent->x), Struct_800059D4(dz, dy, dx), extent->z, extent->y,
                             radius, &hitT, &hit) &&
            hitT < *t) {
            *t = hitT;
            if (normal != NULL) {
                *normal = Struct_800059D4(hit.z, hit.y, hit.x);
            }
        }
    }
    if (*t == 1.0f) {
        return false;
    }
    if (normal != NULL) {
        normal->x *= sx;
        normal->y *= sy;
        normal->z *= sz;
    }
    return true;
}

// The smaller and larger of two floats
static inline float fn_min(float a, float b) {
    return a < b ? a : b;
}
static inline float fn_max(float a, float b) {
    return a > b ? a : b;
}

// Boxes (centers, half extents) that overlap
static inline bool fn_80005FA8_overlap(const Struct_800059D4& a, const Struct_800059D4& ea, const Struct_800059D4& b,
                                       const Struct_800059D4& eb) {
    if (fabsf(b.x - a.x) > ea.x + eb.x) {
        return false;
    }
    if (fabsf(b.y - a.y) > ea.y + eb.y) {
        return false;
    }
    if (fabsf(b.z - a.z) > ea.z + eb.z) {
        return false;
    }
    return true;
}

// Two boxes (half extents ea and eb) moving from a0 to a1 and from b0 to b1: true when they meet,
// with the first time of contact (0 to 1) in *t
bool fn_80005FA8(const Struct_800059D4* a0, const Struct_800059D4* a1, const Struct_800059D4* ea, const Struct_800059D4* b0, const Struct_800059D4* b1,
                 const Struct_800059D4* eb, float* t) {
    // NON-MATCHING: same instructions; the loop's pointers to amin and bmax (and to amax and bmin)
    // swap registers.
    if (fn_80005FA8_overlap(*a0, *ea, *b0, *eb)) {
        *t = 0.0f;
        return true;
    }
    float vax = a1->x - a0->x;
    float vay = a1->y - a0->y;
    float vaz = a1->z - a0->z;
    float vbx = b1->x - b0->x;
    float vby = b1->y - b0->y;
    float vbz = b1->z - b0->z;
    Struct_800059D4 v;
    v.x = vbx - vax;
    v.y = vby - vay;
    v.z = vbz - vaz;
    Struct_800059D4 u0;
    u0.x = 0.0f;
    u0.y = 0.0f;
    u0.z = 0.0f;
    Struct_800059D4 u1;
    u1.x = 1.0f;
    u1.y = 1.0f;
    u1.z = 1.0f;
    Struct_800059D4 amin;
    amin.x = a0->x - ea->x;
    amin.y = a0->y - ea->y;
    amin.z = a0->z - ea->z;
    Struct_800059D4 amax;
    amax.x = a0->x + ea->x;
    amax.y = a0->y + ea->y;
    amax.z = a0->z + ea->z;
    Struct_800059D4 bmin;
    bmin.x = b0->x - eb->x;
    bmin.y = b0->y - eb->y;
    bmin.z = b0->z - eb->z;
    Struct_800059D4 bmax;
    bmax.x = b0->x + eb->x;
    bmax.y = b0->y + eb->y;
    bmax.z = b0->z + eb->z;
    for (int i = 0; i < 3; i++) {
        // where b's sides reach over the move
        if (amin[i] > fn_max(bmax[i] + v[i], bmax[i]) ||
            amax[i] < fn_min(bmin[i] + v[i], bmin[i])) {
            return false;
        }
        if (v[i] != 0.0f) {
            float inv = 1.0f / v[i];
            if (amax[i] < bmin[i] && v[i] < 0.0f) {
                u0[i] = inv * (amax[i] - bmin[i]);
            } else if (bmax[i] < amin[i] && v[i] > 0.0f) {
                u0[i] = inv * (amin[i] - bmax[i]);
            }
            if (bmax[i] > amin[i] && v[i] < 0.0f) {
                u1[i] = inv * (amin[i] - bmax[i]);
            } else if (amax[i] > bmin[i] && v[i] > 0.0f) {
                u1[i] = inv * (amax[i] - bmin[i]);
            }
        }
    }
    float first = u0.y > u0.z ? u0.y : u0.z;
    first = u0.x > first ? u0.x : first;
    float last = u1.y < u1.z ? u1.y : u1.z;
    last = u1.x < last ? u1.x : last;
    if (first > last) {
        return false;
    }
    *t = first;
    return true;
}

// The range [*min, *max] of the polygon verts (count of them) along axis
static inline void fn_8000638C_project(const Struct_800059D4& axis, const Struct_800059D4* verts, int count,
                                       float* min, float* max) {
    float d = fn_dot(axis, verts[0]);
    *min = d;
    *max = d;
    for (int i = 1; i < count; i++) {
        d = fn_dot(axis, verts[i]);
        if (d < *min) {
            *min = d;
        } else if (d > *max) {
            *max = d;
        }
    }
}

// The box's (half extents) radius along axis
static inline float fn_8000638C_radius(const Struct_800059D4& extent, Struct_800059D4& axis) {
    return extent.x * fabsf(axis[0]) + extent.y * fabsf(axis[1]) +
           extent.z * fabsf(axis[2]);
}

// Box (center, half extents) vs convex polygon (normal, count verts, at most 16): separating axis
// test on the polygon's plane, the box's axes and the cross products of the polygon's edges with
// them; true when they overlap
bool fn_8000638C(const Struct_800059D4* center, const Struct_800059D4* extent, Struct_800059D4* normal, const Struct_800059D4* verts,
                 int count) {
    // NON-MATCHING: same instructions; the plane test's and the edge tests' float registers are
    // numbered differently.
    Struct_80007C74 edges[16];
    static Struct_800059D4 axes[3] = {Struct_800059D4(1.0f, 0.0f, 0.0f), Struct_800059D4(0.0f, 1.0f, 0.0f), Struct_800059D4(0.0f, 0.0f, 1.0f)};

    float p = fn_dot(*normal, verts[0]);
    float c = fn_dot(*normal, *center);
    float r = fn_8000638C_radius(*extent, *normal);
    float hi = c + r;
    float lo = c - r;
    if (hi < p || p < lo) {
        return false;
    }

    for (int i = 0; i < 3; i++) {
        float min, max;
        Struct_800059D4 axis = axes[i];
        fn_8000638C_project(axis, verts, count, &min, &max);
        float c = fn_dot(axis, *center);
        float r = (*extent)[i];
        float hi = c + r;
        float lo = c - r;
        if (hi < min || max < lo) {
            return false;
        }
    }

    for (int i = 0, j = count - 1; i < count; j = i, i++) {
        edges[i].x = verts[i].x - verts[j].x;
        edges[i].y = verts[i].y - verts[j].y;
        edges[i].z = verts[i].z - verts[j].z;
    }

    for (int i = 0; i < count; i++) {
        for (int k = 0; k < 3; k++) {
            const Struct_80007C74& e = edges[i];
            const Struct_800059D4& a = axes[k];
            Struct_800059D4 axis;
            axis.x = e.y * a.z - e.z * a.y;
            axis.y = e.z * a.x - e.x * a.z;
            axis.z = e.x * a.y - e.y * a.x;
            float min, max;
            fn_8000638C_project(axis, verts, count, &min, &max);
            float c = fn_dot(axis, *center);
            float r = fn_8000638C_radius(*extent, axis);
            float hi = c + r;
            float lo = c - r;
            if (hi < min || max < lo) {
                return false;
            }
        }
    }
    return true;
}

// A box (half extents) moving from start to end vs convex polygon (normal, count verts, at most
// 10): the separating axis test of fn_8000638C over the move, narrowing the overlap time on each
// axis with fn_80005780. When they meet, the time of contact (0 to 1) goes in *t and the axis they
// meet across in *outNormal (if given)
bool fn_80006998(const Struct_800059D4* start, const Struct_800059D4* end, const Struct_800059D4* extent, Struct_800059D4* normal,
                 const Struct_800059D4* verts, int count, float* t, Struct_800059D4* outNormal) {
    // NON-MATCHING: the plane test is scheduled differently, and the normal copies in the switch
    // load and store in a different order.
    Struct_80007C74 edges[10];
    int hitAxis = 0;
    float tmin = 0.0f;
    float tmax = 3.4028235e38f;
    static Struct_800059D4 axes[3] = {Struct_800059D4(1.0f, 0.0f, 0.0f), Struct_800059D4(0.0f, 1.0f, 0.0f), Struct_800059D4(0.0f, 0.0f, 1.0f)};

    Struct_800059D4 v;
    v.x = end->x - start->x;
    v.y = end->y - start->y;
    v.z = end->z - start->z;

    float p = fn_dot(*normal, verts[0]);
    float c = fn_dot(*normal, *start);
    float r = extent->x * fabsf(normal->x) + extent->y * fabsf(normal->y) +
              extent->z * fabsf(normal->z);
    float dir = fn_dot(*normal, v);
    tmin = 0.0f;
    tmax = 3.4028235e38f;
    if (fn_80005780(&tmin, &tmax, 1, &hitAxis, dir, p, p, c - r, c + r)) {
        return false;
    }

    for (int i = 0; i < 3; i++) {
        float min, max;
        Struct_800059D4 axis = axes[i];
        fn_8000638C_project(axis, verts, count, &min, &max);
        float c = fn_dot(axis, *start);
        float r = (*extent)[i];
        if (fn_80005780(&tmin, &tmax, i + 2, &hitAxis, fn_dot(axis, v), min, max, c - r, c + r)) {
            return false;
        }
    }

    for (int i = 0, j = count - 1; i < count; j = i, i++) {
        edges[i].x = verts[i].x - verts[j].x;
        edges[i].y = verts[i].y - verts[j].y;
        edges[i].z = verts[i].z - verts[j].z;
    }

    for (int i = 0; i < count; i++) {
        for (int k = 0; k < 3; k++) {
            const Struct_80007C74& e = edges[i];
            const Struct_800059D4& a = axes[k];
            Struct_800059D4 axis;
            axis.x = e.y * a.z - e.z * a.y;
            axis.y = e.z * a.x - e.x * a.z;
            axis.z = e.x * a.y - e.y * a.x;
            float min, max;
            fn_8000638C_project(axis, verts, count, &min, &max);
            float c = fn_dot(axis, *start);
            float r = fn_8000638C_radius(*extent, axis);
            if (fn_80005780(&tmin, &tmax, i * 4 + k + 5, &hitAxis, fn_dot(axis, v), min, max,
                            c - r, c + r)) {
                return false;
            }
        }
    }

    *t = tmin;
    if (outNormal != NULL) {
        switch (hitAxis) {
        case 0:
            *outNormal = *normal;
            break;
        case 1:
            *outNormal = *normal;
            break;
        case 2:
        case 3:
        case 4:
            *outNormal = axes[hitAxis - 2];
            break;
        default: {
            int k = (hitAxis - 5) & 3;
            int i = (hitAxis - 5) / 4;
            outNormal->x = axes[k].y * edges[i].z - axes[k].z * edges[i].y;
            outNormal->y = axes[k].z * edges[i].x - axes[k].x * edges[i].z;
            outNormal->z = axes[k].x * edges[i].y - axes[k].y * edges[i].x;
            float len = sqrtf(outNormal->x * outNormal->x + outNormal->y * outNormal->y +
                              outNormal->z * outNormal->z);
            if (len == 0.0f) {
                outNormal->x = outNormal->y = outNormal->z = 0.0f;
            } else {
                float inv = 1.0f / len;
                outNormal->x *= inv;
                outNormal->y *= inv;
                outNormal->z *= inv;
            }
            break;
        }
        }
    }
    return true;
}

// Ray (origin, dir) vs box (center, half extents): true when the ray's line meets the box ahead of
// the origin, with the entry time (or the exit time when the origin is inside) in *t
bool fn_80007338(const Struct_800059D4* origin, const Struct_800059D4* extent, const Struct_800059D4* center, const Struct_800059D4* dir,
                 float* t) {
    // NON-MATCHING: same instructions; the float registers differ (the target computes dx first but
    // gives dz a higher register than dx and dy, which only this z-first order comes near)
    float dz = origin->z - center->z;
    float dy = origin->y - center->y;
    float dx = origin->x - center->x;
    float tmin = -3.4028235e38f;
    float tmax = 3.4028235e38f;
    if (fabsf(dir->x) > 1e-6f) {
        float inv = 1.0f / dir->x;
        float t1 = inv * (dx + extent->x);
        float t2 = inv * (dx - extent->x);
        if (t1 > t2) {
            float tmp = t1;
            t1 = t2;
            t2 = tmp;
        }
        if (t1 > tmin) {
            tmin = t1;
        }
        if (t2 < tmax) {
            tmax = t2;
        }
        if (tmin > tmax) {
            return false;
        }
        if (tmax < 0.0f) {
            return false;
        }
    }
    if (fabsf(dir->y) > 1e-6f) {
        float inv = 1.0f / dir->y;
        float t1 = inv * (dy + extent->y);
        float t2 = inv * (dy - extent->y);
        if (t1 > t2) {
            float tmp = t1;
            t1 = t2;
            t2 = tmp;
        }
        if (t1 > tmin) {
            tmin = t1;
        }
        if (t2 < tmax) {
            tmax = t2;
        }
        if (tmin > tmax) {
            return false;
        }
        if (tmax < 0.0f) {
            return false;
        }
    }
    if (fabsf(dir->z) > 1e-6f) {
        float inv = 1.0f / dir->z;
        float t1 = inv * (dz + extent->z);
        float t2 = inv * (dz - extent->z);
        if (t1 > t2) {
            float tmp = t1;
            t1 = t2;
            t2 = tmp;
        }
        if (t1 > tmin) {
            tmin = t1;
        }
        if (t2 < tmax) {
            tmax = t2;
        }
        if (tmin > tmax) {
            return false;
        }
        if (tmax < 0.0f) {
            return false;
        }
    }
    if (tmin > 0.0f) {
        *t = tmin;
    } else {
        *t = tmax;
    }
    return true;
}

// Segment (p0, p1) vs box (center, half extents), by separating axes: the box's three and their
// crosses with the segment
bool fn_80007518(const Struct_80007C74* center, const Struct_80007C74* extent, const Struct_80007C74* p0,
                 const Struct_80007C74* p1) {
    float hx = (p1->x - p0->x) / 2.0f;
    float hy = (p1->y - p0->y) / 2.0f;
    float hz = (p1->z - p0->z) / 2.0f;
    float mx = (p0->x + hx) - center->x;
    float my = (p0->y + hy) - center->y;
    float mz = (p0->z + hz) - center->z;
    float ax = fabsf(hx);
    if (fabsf(mx) > ax + extent->x) {
        return false;
    }
    float ay = fabsf(hy);
    if (fabsf(my) > ay + extent->y) {
        return false;
    }
    float az = fabsf(hz);
    if (fabsf(mz) > az + extent->z) {
        return false;
    }
    float cx = hy * mz - hz * my;
    float cy = hz * mx - hx * mz;
    float cz = hx * my - hy * mx;
    if (fabsf(cx) > az * extent->y + ay * extent->z) {
        return false;
    }
    if (fabsf(cy) > az * extent->x + ax * extent->z) {
        return false;
    }
    if (fabsf(cz) > ay * extent->x + ax * extent->y) {
        return false;
    }
    return true;
}

// fn_80007338 for a ray that may start inside the box: there the hit is at once (*t = 0)
bool fn_80007680(const Struct_800059D4* origin, const Struct_800059D4* extent, const Struct_800059D4* center, const Struct_800059D4* end,
                 float* t) {
    Struct_800059D4 d;
    d.x = origin->x - center->x;
    d.y = origin->y - center->y;
    d.z = origin->z - center->z;
    if (fabsf(d.x) <= extent->x && fabsf(d.y) <= extent->y && fabsf(d.z) <= extent->z) {
        *t = 0.0f;
        return true;
    }
    d.x = end->x - center->x;
    d.y = end->y - center->y;
    d.z = end->z - center->z;
    return fn_80007338(origin, extent, center, &d, t);
}

// The normal to push box a (center, half extents) off box b along, given a's velocity vel: the first
// axis it's moving into b on, else (already overlapping) the axis it's deepest along
void fn_8000775C(const Struct_800059D4* a, const Struct_800059D4* ea, const Struct_800059D4* b, const Struct_800059D4* eb, const Struct_800059D4* vel,
                 Struct_800059D4* normal) {
    int i;
    Struct_800059D4 d = *a - *b;
    d.x *= 1.01f;
    d.y *= 1.01f;
    d.z *= 1.01f;
    Struct_800059D4 e = *ea + *eb;
    normal->x = normal->y = normal->z = 0.0f;
    for (i = 0; i < 3; i++) {
        if (d[i] >= e[i] && (*vel)[i] < 0.0f) {
            (*normal)[i] = 1.0f;
            break;
        }
        if (d[i] <= -e[i] && (*vel)[i] > 0.0f) {
            (*normal)[i] = -1.0f;
            break;
        }
    }
    if (i == 3) {
        float ax = fabsf(d.x);
        float ay = fabsf(d.y);
        float az = fabsf(d.z);
        int k;
        if (ax > ay) {
            if (ax > az) {
                k = 0;
            } else {
                k = 2;
            }
        } else {
            if (ay > az) {
                k = 1;
            } else {
                k = 2;
            }
        }
        if (d[k] < 0.0f) {
            (*normal)[k] = -1.0f;
        } else {
            (*normal)[k] = 1.0f;
        }
    }
}

// The unit normal pointing from box (center, half extents, inset a little) out towards point: +-1
// on each axis the point is beyond the box on, normalised (zero when it's inside)
void fn_800079AC(const Struct_800059D4* center, const Struct_800059D4* extent, const Struct_800059D4* point, Struct_800059D4* normal) {
    normal->x = normal->y = normal->z = 0.0f;
    if (point->x > center->x + (extent->x - 0.001f)) {
        normal->x = 1.0f;
    } else if (point->x < center->x - (extent->x - 0.001f)) {
        normal->x = -1.0f;
    }
    if (point->y > center->y + (extent->y - 0.001f)) {
        normal->y = 1.0f;
    } else if (point->y < center->y - (extent->y - 0.001f)) {
        normal->y = -1.0f;
    }
    if (point->z > center->z + (extent->z - 0.001f)) {
        normal->z = 1.0f;
    } else if (point->z < center->z - (extent->z - 0.001f)) {
        normal->z = -1.0f;
    }
    float len = sqrtf(normal->x * normal->x + normal->y * normal->y + normal->z * normal->z);
    if (len == 0.0f) {
        normal->x = normal->y = normal->z = 0.0f;
    } else {
        float inv = 1.0f / len;
        normal->x *= inv;
        normal->y *= inv;
        normal->z *= inv;
    }
}
