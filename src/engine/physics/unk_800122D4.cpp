// The file name is made up (the original's isn't known).
// Sphere tests: a sphere against a point, a segment, a polygon and another sphere, still or
// moving. The names are made up. This file also emits unused weak copies of the plane's destructor
// and of a growable array's starting capacity, which the original's linker would have stripped.
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_8000C478.h"

inline Struct_80007C74::Struct_80007C74() {}

// Whether point p (on the plane) is inside the polygon; if not, the nearest point of its edges goes
// to closest (unk_8001B384.cpp)
bool fn_8001B384(const Struct_80007C74* p, const Struct_80007C74* verts, int count,
                 const Struct_80007C74* normal, Struct_80007C74* closest);

// The lowest root of a*x*x + b*x + c below maxRoot, if any (unk_8001B384.cpp)
bool fn_8001BC5C(float a, float b, float c, float maxRoot, float* root);

// The least a nearest point's distance along a segment may be (both 0). They sit in .sdata, so
// the original kept their zeros as data.
#pragma explicit_zero_data on
float lbl_804E5428 = 0.0f;
float lbl_804E542C = 0.0f;
#pragma explicit_zero_data reset

// The point t of the way along d from p
static inline void fn_along(Struct_80007C74* out, const Struct_80007C74* p,
                            Struct_80007C74* d, float t) {
    out->x = d->x * t + p->x;
    out->y = d->y * t + p->y;
    out->z = d->z * t + p->z;
}
static inline void fn_along(Struct_800059D4* out, const Struct_800059D4* p,
                            const Struct_800059D4* d, float t) {
    out->x = d->x * t + p->x;
    out->y = d->y * t + p->y;
    out->z = d->z * t + p->z;
}

// The length of v
static inline float fn_length(const Struct_800059D4& v) {
    return sqrtf(fn_dot(v, v));
}

// Sets plane to the one through point v with normal n
static inline void fn_plane(Struct_8000DCDC* plane, Struct_80007C74* n, const Struct_80007C74& v) {
    plane->unkC = n->x * v.x + n->y * v.y + n->z * v.z;
    plane->unk0 = *n;
}

// 0x800122D4
// Whether a sphere (center, radius) touches a sphere around point (radius r)
bool fn_800122D4(const Struct_800059D4* center, float radius, float* point, float r) {
    float sum = radius + r;
    float dx = center->x - point[0];
    float dy = center->y - point[1];
    float dz = center->z - point[2];
    return dx * dx + dy * dy + dz * dz < sum * sum;
}

// 0x8001231C
// Where two moving spheres first touch: a (radius ra) moving from a0 to a1 and b (radius rb)
// moving from b0 to b1. Gives the time t (0-1) and the point where they touch.
bool fn_8001231C(const Struct_800059D4* a0, const Struct_800059D4* a1, const Struct_800059D4* b0,
                 const Struct_800059D4* b1, float* t, Struct_800059D4* point, float ra, float rb) {
    float r = ra + rb;
    Struct_800059D4 va = *a1 - *a0;
    Struct_800059D4 vb = *b1 - *b0;
    Struct_800059D4 vab = vb - va;
    Struct_800059D4 ab = *b0 - *a0;
    float a = fn_dot(vab, vab);
    float c = fn_dot(ab, ab);
    float rr = r * r;
    if (a > 0.0f) {
        float b = fn_dot(ab, vab);
        if (b <= 0.0f) {
            if (-a <= b || c + (2.0f * b + a) <= rr) {
                float cc = c - rr;
                float d = b * b - a * cc;
                if (d >= 0.0f) {
                    if (cc <= 0.0f) {
                        *t = 0.0f;
                        Struct_800059D4 sum = *a0 + *b0;
                        *point = sum * 0.5f;
                    } else {
                        *t = -(b + sqrtf(d)) / a;
                        if (*t < 0.0f) {
                            *t = 0.0f;
                        } else if (*t > 1.0f) {
                            *t = 1.0f;
                        }
                        Struct_800059D4 rel = ab + vab * *t;
                        *point = *a0 + va * *t + rel * (ra / r);
                    }
                    return true;
                }
            }
            return false;
        }
    }
    if (c <= rr) {
        *t = 0.0f;
        Struct_800059D4 sum = *a0 + *b0;
        *point = sum * 0.5f;
        return true;
    }
    return false;
}

// 0x800126A8
// Whether two moving spheres touch: a (radius ra) moving from a0 to a1 and b (radius rb) moving
// from b0 to b1
bool fn_800126A8(const Struct_800059D4* a0, const Struct_800059D4* a1, const Struct_800059D4* b0,
                 const Struct_800059D4* b1, float ra, float rb) {
    float r = ra + rb;
    Struct_800059D4 va = *a1 - *a0;
    Struct_800059D4 vb = *b1 - *b0;
    Struct_800059D4 vab = vb - va;
    Struct_800059D4 ab = *b0 - *a0;
    float a = fn_dot(vab, vab);
    float c = fn_dot(ab, ab);
    float rr = r * r;
    if (a > 0.0f) {
        float b = fn_dot(ab, vab);
        if (b <= 0.0f) {
            if (-a <= b || c + (2.0f * b + a) <= rr) {
                if (b * b - a * (c - rr) >= 0.0f) {
                    return true;
                }
            }
            return false;
        }
    }
    if (c <= rr) {
        return true;
    }
    return false;
}

// 0x800127BC
// Whether a sphere (center, radius) touches a polygon (its normal and vertices)
bool fn_800127BC(const Struct_80007C74* center, Struct_80007C74* normal,
                 const Struct_80007C74* verts, int count, float radius) {
    Struct_8000DCDC p;
    fn_plane(&p, normal, verts[0]);
    float dist = p.fn_distance(*center);
    if (fabsf(dist) < radius) {
        Struct_80007C74 closest;
        Struct_80007C74 q;
        fn_along(&q, center, normal, -dist);
        if (fn_8001B384(&q, verts, count, normal, &closest)) {
            return true;
        }
        Struct_80007C74 d = closest - *center;
        if (fn_dot(d, d) < radius * radius) {
            return true;
        }
    }
    return false;
}

// How far v is in front of the plane
static inline float fn_distance(Struct_8000DCDC* plane, const Struct_800059D4* v) {
    return plane->unk0.x * v->x + plane->unk0.y * v->y + plane->unk0.z * v->z - plane->unkC;
}

// Makes v a unit vector (zero if it has no length); gives the length it had
static inline float fn_normalize(Struct_800059D4* v) {
    float len = fn_length(*v);
    if (len == 0.0f) {
        v->x = v->y = v->z = 0.0f;
    } else {
        float inv = 1.0f / len;
        v->x *= inv;
        v->y *= inv;
        v->z *= inv;
    }
    return len;
}

// 0x800128F4
// Where a sphere (radius) moving from start to end first touches a polygon (its normal and
// vertices): t (0-1) and the normal there. Tests the polygon's plane, then its corners, then its
// edges.
bool fn_800128F4(const Struct_800059D4* start, const Struct_800059D4* end,
                 const Struct_800059D4* normal, const Struct_800059D4* verts, int count, float* t,
                 Struct_800059D4* hit, float radius) {
    Struct_8000DCDC plane;
    fn_plane(&plane, (Struct_80007C74*)normal, *(const Struct_80007C74*)verts);
    Struct_800059D4 vel = *end - *start;
    float d0 = fn_distance(&plane, start);
    float d1 = fn_distance(&plane, end);

    // Where the sphere first touches the plane, with start read through a pointer that isn't const:
    // the values already read for p aren't reused
    Struct_800059D4* from0 = (Struct_800059D4*)start;
    bool found;
    float t0;
    Struct_800059D4 p;
    if (fabsf(d0) <= radius) {
        t0 = 0.0f;
        found = true;
        p = Struct_800059D4(from0->x, from0->y, from0->z);
    } else if (d0 > radius && d1 < radius) {
        t0 = (d0 - radius) / (d0 - d1);
        if (t0 < 0.0f) {
            t0 = 0.0f;
            p = Struct_800059D4(from0->x, from0->y, from0->z);
        } else {
            fn_along(&p, start, &vel, t0);
        }
        found = true;
    } else if (d0 < -radius && d1 > -radius) {
        t0 = (d0 + radius) / (d0 - d1);
        if (t0 < 0.0f) {
            t0 = 0.0f;
            p = Struct_800059D4(from0->x, from0->y, from0->z);
        } else {
            fn_along(&p, start, &vel, t0);
        }
        found = true;
    } else {
        found = false;
    }
    if (!found) {
        return false;
    }

    // Inside the polygon?
    Struct_800059D4 q;
    if (t0 <= 0.0f) {
        q = p - *normal * d0;
    } else {
        q = p - *normal * radius;
    }
    if (fn_8001B384((const Struct_80007C74*)&q, (const Struct_80007C74*)verts, count,
                    (Struct_80007C74*)normal, 0)) {
        if (hit != 0) {
            *hit = *normal;
        }
        *t = t0;
        return true;
    }

    *t = 1.0f;
    float vv = vel.x * vel.x + vel.y * vel.y + vel.z * vel.z;
    float rr = radius * radius;
    Struct_800059D4 contact;

    // The corners
    const Struct_800059D4* corner = verts;
    for (int i = 0; i < count; i++) {
        float b = 2.0f * fn_dot(vel, *start - *corner);
        float c = (*corner - *start).fn_lengthSq() - rr;
        float root;
        if (fn_8001BC5C(vv, b, c, *t, &root)) {
            *t = root;
            contact = *corner;
        }
        corner++;
    }

    // The edges
    Struct_800059D4 from = *start;
    const Struct_800059D4* a = verts;
    for (int i = 0; i < count; i++) {
        int j = i + 1;
        if (j == count) {
            j = 0;
        }
        Struct_800059D4 a0 = *a;
        Struct_800059D4 e = verts[j] - a0;
        Struct_800059D4 dir = e;
        float len = fn_normalize(&dir);
        Struct_800059D4 s = from - a0;
        float dv = fn_dot(dir, vel);
        float ds = fn_dot(dir, s);
        // Already touching the edge?
        float k = ds < lbl_804E5428 ? lbl_804E5428 : (ds > len ? len : ds);
        Struct_800059D4 closest;
        fn_along(&closest, &a0, &dir, k);
        if ((closest - from).fn_lengthSq() < rr) {
            *t = 0.0f;
            if (hit != 0) {
                *hit = *normal;
            }
            return true;
        }
        float qa = vv - dv * dv;
        float qb = 2.0f * (fn_dot(vel, s) - dv * ds);
        float qc = fn_dot(s, s) - ds * ds - rr;
        float root;
        if (fn_8001BC5C(qa, qb, qc, *t, &root)) {
            Struct_800059D4 at;
            fn_along(&at, &from, &vel, root);
            float f = fn_dot(dir, at - a0);
            if (f >= 0.0f && f <= len) {
                *t = root;
                fn_along(&contact, &a0, &dir, f);
            }
        }
        a++;
    }
    if (1.0f == *t) {
        return false;
    }
    if (hit != 0) {
        hit->x = start->x - contact.x;
        hit->y = start->y - contact.y;
        hit->z = start->z - contact.z;
        fn_normalize(hit);
    }
    return true;
}

// 0x800131B0
// How far along a ray (origin, unit direction dir) it first meets a sphere (center, radius): t
bool fn_800131B0(float radius, const Struct_800059D4* center, const Struct_800059D4* origin,
                 const Struct_800059D4* dir, float* t) {
    Struct_800059D4 l = *center - *origin;
    float len = fn_length(l);
    float along = fn_dot(l, *dir);
    *t = radius * radius - (len * len - along * along);
    if (*t < 0.0) {
        return false;
    }
    *t = along - sqrtf(*t);
    return true;
}

// 0x800133E4
// Where a segment from p0 to p1 first enters a sphere (center, radius): t (0-1) and the point
bool fn_800133E4(const Struct_800059D4* center, const Struct_800059D4* p0,
                 const Struct_800059D4* p1, float* t, Struct_800059D4* point, float radius) {
    Struct_800059D4 d = *p1 - *p0;
    Struct_800059D4 m = *p0 - *center;
    float a = fn_dot(d, d);
    float b = fn_dot(m, d);
    float c = fn_dot(m, m) - radius * radius;
    float disc = b * b - a * c;
    if (disc < 0.0f) {
        return false;
    }
    if (disc > 0.0f) {
        float s = sqrtf(disc);
        float inv = 1.0f / a;
        float t0 = (-b - s) * inv;
        float t1 = (-b + s) * inv;
        if (t0 > 1.0f || t1 < 0.0f) {
            return false;
        }
        if (t0 >= 0.0f) {
            if (t1 > 1.0f) {
                *point = *p0 + d * t0;
                *t = t0;
                return true;
            }
            *point = *p0 + d * t0;
            *t = t0;
            return true;
        }
        *point = *p0 + d * t1;
        *t = t0;
        return true;
    }
    float t0 = -b / a;
    if (0.0f <= t0 && t0 <= 1.0f) {
        *point = *p0 + d * t0;
        *t = t0;
        return true;
    }
    return false;
}

// 0x800136A4
// Whether a sphere (center, radius) touches the segment from p0 to p1
bool fn_800136A4(const Struct_800059D4* center, float radius, const Struct_800059D4* p0,
                 const Struct_800059D4* p1) {
    Struct_800059D4 d = *p1 - *p0;
    float t = fn_dot(d, *center - *p0);
    float dd = fn_dot(d, d);
    float s = t < lbl_804E542C ? lbl_804E542C : (t > dd ? dd : t);
    s /= dd;
    Struct_800059D4 q;
    q.x = d.x * s + p0->x;
    q.y = d.y * s + p0->y;
    q.z = d.z * s + p0->z;
    return (*center - q).fn_lengthSq() < radius * radius;
}

// v's direction in dir (zero if it has none); returns its length
static inline float fn_direction(const Struct_800059D4& v, Struct_800059D4& dir) {
    dir = v;
    float len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len == 0.0f) {
        dir.x = dir.y = dir.z = 0.0f;
        return len;
    }
    dir = v * (1.0f / len);
    return len;
}

// 0x80013784
// Where a sphere (radius) moving from start to end first touches the segment from a to b: t (0-1)
// and the point of the segment it touches (contact may be 0)
bool fn_80013784(float radius, const Struct_800059D4* start, const Struct_800059D4* end,
                 const Struct_800059D4* a, const Struct_800059D4* b, float* t,
                 Struct_800059D4* contact) {
    Struct_800059D4 spare;
    if (contact == 0) {
        contact = &spare;
    }
    if (fn_800136A4(start, radius, a, b)) {
        *t = 0.0f;
        *contact = *a;
        return true;
    }

    float rr = radius * radius;
    Struct_800059D4 vel;
    vel.x = end->x - start->x;
    vel.y = end->y - start->y;
    vel.z = end->z - start->z;
    float vv = fn_dot(vel, vel);
    float root;
    *t = 1.0f;

    // The ends
    float pb = 2.0f * fn_dot(vel, *start - *a);
    float pc = (*a - *start).fn_lengthSq() - rr;
    if (fn_8001BC5C(vv, pb, pc, *t, &root)) {
        *t = root;
        *contact = *a;
    }
    pb = 2.0f * fn_dot(vel, *start - *b);
    pc = (*b - *start).fn_lengthSq() - rr;
    if (fn_8001BC5C(vv, pb, pc, *t, &root)) {
        *t = root;
        *contact = *b;
    }

    // The segment between them
    Struct_800059D4 from = *start;
    Struct_800059D4 a0 = *a;
    Struct_800059D4 move(end->x - from.x, end->y - from.y, end->z - from.z);
    Struct_800059D4 e = *b - a0;
    Struct_800059D4 dir;
    float len = fn_direction(e, dir);
    Struct_800059D4 s = from - a0;
    float dv = fn_dot(dir, move);
    float ds = fn_dot(dir, s);
    float qa = fn_dot(move, move) - dv * dv;
    float qb = 2.0f * (fn_dot(move, s) - dv * ds);
    float qc = fn_dot(s, s) - ds * ds - rr;
    float hitAt;
    if (fn_8001BC5C(qa, qb, qc, *t, &hitAt)) {
        Struct_800059D4 at;
        fn_along(&at, &from, &move, hitAt);
        float f = fn_dot(dir, at - a0);
        if (f >= 0.0f && f <= len) {
            *t = hitAt;
            fn_along(contact, &a0, &dir, f);
        }
    }
    return 1.0f != *t;
}
