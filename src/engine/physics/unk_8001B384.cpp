// The file name is made up (the original's isn't known).
// Geometry helpers for moving things: whether a point is inside a polygon (and the closest point
// on its edges if not), sliding a velocity along the planes hit (unk_80013D40.cpp), and the first
// root of a quadratic within a range. The names are made up.
// NON-MATCHING: 2 of 3 functions still differ (each has a note); the third differs only in its
// literal pool's names.
#include "engine/unk_types.h"

// In this file the vector's default constructor is known (and inlined)
inline Struct_80007C74::Struct_80007C74() {}

// The part of an edge (a to b, e = b - a) closest to p, as how far along it is
inline float fn_edgeT(const Struct_80007C74* p, const Struct_80007C74* a, const Struct_80007C74* b,
                      Struct_80007C74* e) {
    e->x = b->x - a->x;
    e->y = b->y - a->y;
    e->z = b->z - a->z;
    return ((p->x - a->x) * e->x + (p->y - a->y) * e->y + (p->z - a->z) * e->z) /
           (e->x * e->x + e->y * e->y + e->z * e->z);
}

// The point t along the edge a to b, kept on it
inline void fn_edgePoint(const Struct_80007C74* a, const Struct_80007C74* b,
                         const Struct_80007C74* e, float t, Struct_80007C74* out) {
    if (t < 0.0f) {
        *out = *a;
    } else if (t > 1.0f) {
        *out = *b;
    } else {
        Struct_80007C74 d = *e * t;
        out->x = a->x + d.x;
        out->y = a->y + d.y;
        out->z = a->z + d.z;
    }
}

// Whether p (on the plane with normal n) is inside the polygon with the given vertices; if it isn't,
// out (if given) is set to the closest point on its edges, else to p
bool fn_8001B384(const Struct_80007C74* p, const Struct_80007C74* verts, int count,
                 const Struct_80007C74* n, Struct_80007C74* out) {
    // NON-MATCHING: float register allocation (the axis select, the edge projections)
    // Test in the plane of the two axes the normal points least along
    float ay = fabsf(n->y);
    float az = fabsf(n->z);
    float ax = fabsf(n->x);
    int u;
    int v;
    int k;
    if (az < ay) {
        if (ay < ax) {
            u = 1;
            v = 2;
            k = 0;
        } else {
            u = 2;
            v = 0;
            k = 1;
        }
    } else if (az < ax) {
        u = 1;
        v = 2;
        k = 0;
    } else {
        u = 0;
        v = 1;
        k = 2;
    }
    float side = (*n)[k];
    bool inside = true;
    const Struct_80007C74* end = verts + count;
    const Struct_80007C74* a = end - 1;
    const Struct_80007C74* b;
    for (b = verts; b < end; a = b, b++) {
        if ((((*b)[u] - (*a)[u]) * ((*p)[v] - (*a)[v]) - ((*b)[v] - (*a)[v]) * ((*p)[u] - (*a)[u])) *
                side > 0.0f) {
            inside = false;
            break;
        }
    }
    if (inside) {
        if (out != 0) {
            *out = *p;
        }
        return true;
    }
    if (out != 0) {
        // Outside edge a to b: walk round the edges to the closest point
        Struct_80007C74 e;
        float t = fn_edgeT(p, a, b, &e);
        if (t < 0.0f) {
            if (b > verts) {
                *out = *a;
            } else {
                while (a > verts && t < 0.0f) {
                    b = a;
                    a--;
                    t = fn_edgeT(p, a, b, &e);
                }
                fn_edgePoint(a, b, &e, t, out);
            }
        } else if (t > 1.0f) {
            while (b < end - 1 && t > 1.0f) {
                a = b;
                b++;
                t = fn_edgeT(p, a, b, &e);
            }
            fn_edgePoint(a, b, &e, t, out);
        } else {
            Struct_80007C74 d = e * t;
            out->x = a->x + d.x;
            out->y = a->y + d.y;
            out->z = a->z + d.z;
        }
    }
    return false;
}

// v less its part along n (a little more, so it ends up off the plane), less push more
inline Struct_80007C74 fn_clip(const Struct_80007C74& v, const Struct_80007C74& n, float push) {
    float d = fn_dot(n, v);
    if (d < 0.0f) {
        d *= 1.001f;
    } else {
        d /= 1.001f;
    }
    d -= push;
    return v - n * d;
}

// Slides vel along the planes with the given normals it's going into: along each plane, along the
// crease between two, and out of a corner of three. Always true.
bool fn_8001B788(const Struct_80007C74* normals, int count, Struct_80007C74* vel) {
    // NON-MATCHING: register allocation (one more saved register than the original)
    for (int i = 0; i < count; i++) {
        if (fn_dot(*vel, normals[i]) >= 0.1f) {
            continue;
        }
        Struct_80007C74 v = fn_clip(*vel, normals[i], 0.0f);
        for (int j = 0; j < count; j++) {
            if (j == i) {
                continue;
            }
            if (fn_dot(v, normals[j]) >= 0.1f) {
                continue;
            }
            v = fn_clip(v, normals[j], 0.0f);
            if (fn_dot(v, normals[i]) >= 0.0f) {
                continue;
            }
            // Into both: go along the crease
            Struct_80007C74 dir;
            dir.x = normals[i].y * normals[j].z - normals[i].z * normals[j].y;
            dir.y = normals[i].z * normals[j].x - normals[i].x * normals[j].z;
            dir.z = normals[i].x * normals[j].y - normals[i].y * normals[j].x;
            float len = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
            if (len == 0.0f) {
                dir.x = dir.y = dir.z = 0.0f;
            } else {
                float inv = 1.0f / len;
                dir.x *= inv;
                dir.y *= inv;
                dir.z *= inv;
            }
            v = dir * fn_dot(dir, *vel);
            for (int k = 0; k < count; k++) {
                if (k == j || k == i || fn_dot(v, normals[k]) >= 0.1f) {
                    continue;
                }
                // Into a third: push straight off the planes it's going into
                Struct_80007C74 sum(0.0f, 0.0f, 0.0f);
                for (int m = 0; m < count; m++) {
                    if (fn_dot(*vel, normals[m]) >= 0.001f) {
                        continue;
                    }
                    sum += normals[m];
                }
                float l = sqrtf(sum.x * sum.x + sum.y * sum.y + sum.z * sum.z);
                if (l > 0.001f) {
                    *vel = fn_clip(*vel, sum * (1.0f / l), 0.0f);
                }
                return true;
            }
        }
        *vel = v;
    }
    return true;
}

// The smaller root t of a*t*t + b*t + c, if it's between 0 and max
bool fn_8001BC5C(float a, float b, float c, float max, float* t) {
    float disc = b * b - 4.0f * a * c;
    if (disc < 0.0f) {
        return false;
    }
    float s = sqrtf(disc);
    float inv = 1.0f / (2.0f * a);
    float t0 = inv * (-b - s);
    float t1 = inv * (-b + s);
    float first = t0 < t1 ? t0 : t1;
    if (first > 0.0f && first < max) {
        *t = first;
        return true;
    }
    return false;
}
