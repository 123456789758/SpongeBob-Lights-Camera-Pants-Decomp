// The file name is made up (the original's isn't known).
// A path (an object of type 6): a spline through points, each with a tangent, an angle and the
// angle's tangent, and the length to the next point. A place on it is a point's index plus how far
// it is along to the next. The names are made up.
#include "engine/objects/unk_80021BB0.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/objects/unk_80027BDC.h"

inline Struct_80007C74::Struct_80007C74() {}

// 0x80027BDC
Struct_80027BDC::Struct_80027BDC(const Struct_80026CAC& h, int type)
    : Struct_80021F3C(h, type | 0x40) {
    unk70 = false;
    unk78 = 0;
    unk74 = 0;
    unk7C = 0.0f;
}

// 0x80027C3C
Struct_80027BDC::~Struct_80027BDC() {}

// 0x80027CA4
bool Struct_80027BDC::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027CA4* d = static_cast<Struct_80027CA4*>(data);
    Struct_80021F3C::fn_vt24(world, data);
    unk70 = d->unk60 != 0;
    Struct_80027CA4_Chunk* c = static_cast<Struct_80027CA4_Chunk*>(d->fn_findChunk(0xA0007));
    if (c != 0 && c->unk8 > 0) {
        unk74 = c->unk8;
        unk78 = c->unkC;
        unk7C = 0.0f;
        int n = unk70 ? unk74 : unk74 - 1;
        for (int i = 0; i < n; i++) {
            unk7C += unk78[i].unk20;
        }
    }
    return true;
}

inline unsigned int Struct_80027BDC::fn_nearest(const Struct_80007C74* p) const {
    if (unk74 == 0) {
        return 0;
    }
    unsigned int nearest = 0;
    float best = fn_distanceSq(*p, unk78[0].unk0);
    for (int i = 1; i < unk74; i++) {
        float dist = fn_distanceSq(*p, unk78[i].unk0);
        if (dist < best) {
            best = dist;
            nearest = i;
        }
    }
    return nearest;
}

// 0x80027E94
float Struct_80027BDC::fn_80027E94(float t, const Struct_80007C74* p) {
    if (unk74 == 0) {
        return 0.0f;
    }
    float start;
    float dist;
    float step;
    float best;
    float next;
    Struct_80007C74 at;
    // Steps along from start (a twelfth of a point at a time) while it gets nearer
    start = t < 0.0f ? fn_nearest(p) : t;
    best = start;
    fn_80028298(start, &at);
    dist = (at - *p).fn_lengthSq();
    step = 1.0f / 12.0f;
    next = start;
    bool more = fn_80028748(step, &next);
    fn_80028298(next, &at);
    float nextDist = (at - *p).fn_lengthSq();
    if (nextDist < dist) {
        dist = nextDist;
        best = next;
        while (more) {
            more = fn_80028748(step, &next);
            fn_80028298(next, &at);
            nextDist = (at - *p).fn_lengthSq();
            if (nextDist > dist) {
                break;
            }
            dist = nextDist;
            best = next;
        }
    } else {
        // Backwards instead
        next = start;
        more = fn_80028748(-step, &next);
        fn_80028298(next, &at);
        nextDist = (at - *p).fn_lengthSq();
        if (nextDist < dist) {
            dist = nextDist;
            best = next;
            while (more) {
                more = fn_80028748(-step, &next);
                fn_80028298(next, &at);
                nextDist = (at - *p).fn_lengthSq();
                if (nextDist > dist) {
                    break;
                }
                dist = nextDist;
                best = next;
            }
        }
    }
    return best;
}

// Adds v scaled by s to out
static inline void fn_addScaled(Struct_80007C74* out, const Struct_80007C74& v, float s) {
    out->x += v.x * s;
    out->y += v.y * s;
    out->z += v.z * s;
}

// The Hermite spline from a (tangent ta) to b (tangent tb) at f
static inline void fn_hermite(Struct_80007C74* out, const Struct_80007C74& a, const Struct_80007C74& ta,
                              const Struct_80007C74& b, const Struct_80007C74& tb, float f) {
    float f2 = f * f;
    float f3 = f2 * f;
    float h1 = -2.0f * f3 + 3.0f * f2;
    out->x = h1 * (b.x - a.x) + a.x;
    out->y = h1 * (b.y - a.y) + a.y;
    out->z = h1 * (b.z - a.z) + a.z;
    fn_addScaled(out, ta, 3.0f * (f + (f3 - 2.0f * f2)));
    fn_addScaled(out, tb, 3.0f * (f3 - f2));
}

// 0x80028298
void Struct_80027BDC::fn_80028298(float t, Struct_80007C74* out) {
    int i = (int)t;
    Struct_80027BDC_Point* p0 = &unk78[i];
    Struct_80027BDC_Point* p1 = &unk78[(i + 1) % unk74];
    fn_hermite(out, p0->unk0, p0->unkC, p1->unk0, p1->unkC, t - i);
}

// The Hermite spline's direction at f, from a (tangent ta) to b (tangent tb)
static inline void fn_hermiteDirection(Struct_80007C74* out, const Struct_80007C74& a, const Struct_80007C74& ta,
                                       const Struct_80007C74& b, const Struct_80007C74& tb, float f) {
    float f2 = f * f;
    float h0 = 6.0f * (f2 - f);
    // The tangents' scale
    float s = 1.0f;
    out->x = a.x * h0;
    out->y = a.y * h0;
    out->z = a.z * h0;
    fn_addScaled(out, ta, s * (3.0f + (9.0f * f2 - 12.0f * f)));
    fn_addScaled(out, tb, s * (9.0f * f2 - 6.0f * f));
    fn_addScaled(out, b, 6.0f * (f - f2));
}

// 0x800283C4
void Struct_80027BDC::fn_800283C4(float t, Struct_80007C74* out) {
    int i = (int)t;
    Struct_80027BDC_Point* p0 = &unk78[i];
    Struct_80027BDC_Point* p1 = &unk78[(i + 1) % unk74];
    fn_hermiteDirection(out, p0->unk0, p0->unkC, p1->unk0, p1->unkC, t - i);
    float len = sqrtf(out->fn_lengthSq());
    if (len == 0.0f) {
        out->x = out->y = out->z = 0.0f;
    } else {
        float inv = 1.0f / len;
        out->x *= inv;
        out->y *= inv;
        out->z *= inv;
    }
}

// 0x80028658
float Struct_80027BDC::fn_80028658(float t) {
    int i = (int)t;
    Struct_80027BDC_Point* p0 = &unk78[i];
    float a0 = p0->unk18;
    Struct_80027BDC_Point* p1 = &unk78[(i + 1) % unk74];
    float a1 = p1->unk18;
    // The shorter way round
    if (fabsf(a1 - a0) > 3.1415927f) {
        if (a1 > a0) {
            a1 -= 6.2831855f;
        } else {
            a1 += 6.2831855f;
        }
    }
    float f = t - i;
    float f2 = f * f;
    float f3 = f2 * f;
    return a0 * (1.0f + (2.0f * f3 - 3.0f * f2)) + p0->unk1C * (3.0f * (f + (f3 - 2.0f * f2))) +
           p1->unk1C * (3.0f * (f3 - f2)) + a1 * (-2.0f * f3 + 3.0f * f2);
}

// 0x80028748
bool Struct_80027BDC::fn_80028748(float distance, float* t) {
    int i = (int)*t;
    *t -= i;
    if (distance >= 0.0f) {
        if (!unk70 && i == unk74 - 1) {
            *t = unk74 - 1;
            return false;
        }
        for (;;) {
            float f = *t;
            float len = unk78[i].unk20;
            float step = distance / len;
            if (f + step < 1.0f) {
                *t = f + (i + step);
                return true;
            }
            i++;
            if (unk70 && i == unk74) {
                i = 0;
            } else if (!unk70 && i == unk74 - 1) {
                *t = unk74 - 1;
                return false;
            }
            distance -= (1.0f - f) * len;
            *t = 0.0f;
        }
    } else {
        for (;;) {
            float f = *t;
            float len = unk78[i].unk20;
            float step = distance / len;
            if (f + step >= 0.0f) {
                *t = f + (i + step);
                return true;
            }
            if (--i < 0) {
                if (unk70) {
                    i = unk74 - 1;
                } else {
                    *t = 0.0f;
                    return false;
                }
            }
            distance += f * len;
            *t = 1.0f;
        }
    }
}

// 0x80028938
float Struct_80027BDC::fn_80028938(float from, float to) {
    int i = (int)from;
    float f = from - i;
    int j = (int)to;
    float g = to - j;
    float d = 0.0f;
    if (i < j) {
        d += (1.0f - f) * unk78[i].unk20;
        f = 0.0f;
        while (++i < j) {
            d += unk78[i].unk20;
        }
    } else if (i > j) {
        d -= f * unk78[i].unk20;
        f = 1.0f;
        while (--i > j) {
            d -= unk78[i].unk20;
        }
    }
    d += unk78[i].unk20 * (g - f);
    // On a closed path, the shorter way round
    if (unk70 && unk7C < 2.0f * fabsf(d)) {
        if (d < 0.0f) {
            d += unk7C;
        } else {
            d -= unk7C;
        }
    }
    return d;
}

// 0x80028A7C
float Struct_80027BDC::fn_80028A7C(float t) {
    int i = (int)t;
    float d = unk78[i].unk20 * (t - i);
    for (int k = 0; k < i; k++) {
        d += unk78[k].unk20;
    }
    return d;
}

// 0x80028B70
float Struct_80027BDC::fn_80028B70(float distance) {
    for (int i = 0; i < unk74; i++) {
        if (distance < unk78[i].unk20) {
            return i + distance / unk78[i].unk20;
        }
        distance -= unk78[i].unk20;
    }
    // Past the end
    return -1.0f;
}
