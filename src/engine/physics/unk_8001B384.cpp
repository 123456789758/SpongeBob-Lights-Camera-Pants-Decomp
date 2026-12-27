// The file name is made up (the original's isn't known).
// Geometry helpers for moving things: whether a point is inside a polygon (and the closest point
// on its edges if not), sliding a velocity along the planes hit (unk_80013D40.cpp), and the first
// root of a quadratic within a range. The names are made up.
#include "engine/unk_types.h"

// In this file the vector's default constructor is known (and inlined)
inline Struct_80007C74::Struct_80007C74() {}

// How far along the edge a to b (e = b - a) the point closest to p (d = p - a) is, in t
inline void fn_edgeT(const Struct_80007C74* p, const Struct_80007C74* a, const Struct_80007C74* b,
                     Struct_80007C74* e, Struct_80007C74* d, float* t) {
    d->x = p->x - a->x;
    d->y = p->y - a->y;
    d->z = p->z - a->z;
    e->x = b->x - a->x;
    e->y = b->y - a->y;
    e->z = b->z - a->z;
    *t = fn_dot(*d, *e) / fn_dot(*e, *e);
}

// The point t along the edge a to b (e = b - a, scaled here), kept on it
inline void fn_edgePoint(const Struct_80007C74* a, const Struct_80007C74* b, Struct_80007C74* e,
                         float t, Struct_80007C74* out) {
    if (t < 0.0f) {
        *out = *a;
    } else if (t > 1.0f) {
        *out = *b;
    } else {
        *e *= t;
        out->x = a->x + e->x;
        out->y = a->y + e->y;
        out->z = a->z + e->z;
    }
}

// 0x8001B384
// Whether p (on the plane with normal n) is inside the polygon with the given vertices; if it isn't,
// out (if given) is set to the closest point on its edges, else to p
bool fn_8001B384(const Struct_80007C74* p, const Struct_80007C74* verts, int count,
                 const Struct_80007C74* n, Struct_80007C74* out) {
    // Test in the plane of the two axes the normal points least along
    float ax = fabsf(n->x);
    float ay = fabsf(n->y);
    float az = fabsf(n->z);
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
        float cross = ((*b)[u] - (*a)[u]) * ((*p)[v] - (*a)[v]) -
                      ((*b)[v] - (*a)[v]) * ((*p)[u] - (*a)[u]);
        if (cross * side > 0.0f) {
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
        Struct_80007C74 d;
        float t;
        fn_edgeT(p, a, b, &e, &d, &t);
        if (t < 0.0f) {
            if (b > verts) {
                *out = *a;
            } else {
                while (a > verts && t < 0.0f) {
                    b = a;
                    a--;
                    fn_edgeT(p, a, b, &e, &d, &t);
                }
                fn_edgePoint(a, b, &e, t, out);
            }
        } else if (t > 1.0f) {
            while (b < end - 1 && t > 1.0f) {
                a = b;
                b++;
                fn_edgeT(p, a, b, &e, &d, &t);
            }
            fn_edgePoint(a, b, &e, t, out);
        } else {
            e *= t;
            out->x = a->x + e.x;
            out->y = a->y + e.y;
            out->z = a->z + e.z;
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
    Struct_80007C74 p = n * (d - push);
    Struct_80007C74 r;
    r.x = v.x - p.x;
    r.y = v.y - p.y;
    r.z = v.z - p.z;
    return r;
}

// Makes d unit length (zero if it has none)
static inline void fn_unit(Struct_80007C74& d) {
    float len = fn_length(d);
    if (len == 0.0f) {
        d.x = d.y = d.z = 0.0f;
    } else {
        float inv = 1.0f / len;
        d.x *= inv;
        d.y *= inv;
        d.z *= inv;
    }
}

// 0x8001B788
// Slides vel along the planes with the given normals it's going into: along each plane, along the
// crease between two, and out of a corner of three. Always true.
bool fn_8001B788(const Struct_80007C74* normals, int count, Struct_80007C74* vel) {
    for (int i = 0; i < count; i++) {
        const Struct_80007C74& n = normals[i];
        if (fn_dot(*vel, n) >= 0.1f) {
            continue;
        }
        Struct_80007C74 v = fn_clip(*vel, n, 0.0f);
        for (int j = 0; j < count; j++) {
            if (j == i) {
                continue;
            }
            if (fn_dot(v, normals[j]) >= 0.1f) {
                continue;
            }
            v = fn_clip(v, normals[j], 0.0f);
            if (fn_dot(v, n) >= 0.0f) {
                continue;
            }
            // Into both: go along the crease
            Struct_80007C74 dir;
            dir.x = n.y * normals[j].z - n.z * normals[j].y;
            dir.y = n.z * normals[j].x - n.x * normals[j].z;
            dir.z = n.x * normals[j].y - n.y * normals[j].x;
            fn_unit(dir);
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
                float l = fn_length(sum);
                if (l > 0.001f) {
                    sum *= 1.0f / l;
                    *vel = fn_clip(*vel, sum, 0.0f);
                }
                return true;
            }
        }
        *vel = v;
    }
    return true;
}

// 0x8001BC5C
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
