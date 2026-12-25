// The file name is made up (the original's isn't known).
// A hash table that keeps its chains in its own entries, and the transform helpers: from a
// quaternion, looking at a point, inverting, taking out the scale and multiplying. Then the
// identity and zero transforms. The names are made up.
// NON-MATCHING: the matrix and quaternion helpers (the quaternion to matrix conversions, the static
// initialiser, fn_80094F10 and fn_800953D0 are the furthest off).
#include "engine/math/unk_80093884.h"
#include "engine/objects/parts/unk_80039F30.h"
#include <math.h>

// v scaled to length 1 (zero if it has no length); its length
template <class V>
static inline float fn_normalize(V& v) {
    float len = sqrtf(v.fn_lengthSq());
    if (len == 0.0f) {
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
    } else {
        float inv = 1.0f / len;
        v.x *= inv;
        v.y *= inv;
        v.z *= inv;
    }
    return len;
}

Struct_80093884::Struct_80093884(unsigned int min, unsigned int (*hash)(const void* key),
                                 int (*compare)(const void* a, const void* b)) {
    if (min < 4) {
        min = 4;
    }
    unk0 = 0;
    unk4 = 0;
    unkC = 0;
    unk8 = min;
    unk10 = 0;
    unk14 = hash;
    unk18 = compare;
}

Struct_80093884::~Struct_80093884() {
    if (unk0 != 0) {
        delete[] unk0;
    }
}

void Struct_80093884::fn_80093910() {
    if (unkC == 0) {
        return;
    }
    Struct_80093910* e = unk0;
    for (unsigned int i = unkC; i != 0; i--, e++) {
        e->unk8 = 0;
        e->unkC = 0;
    }
    unk10 = 0;
    unk4 = &unk0[unkC - 1];
}

void* Struct_80093884::fn_800939BC(void* key, void* value, bool replace) {
    // NON-MATCHING: register allocation
    if (unk10 >= unkC * 3 / 4) {
        fn_80093C48(1);
    }
    unsigned int i = unk14(key) & (unkC - 1);
    Struct_80093910* home = &unk0[i];
    Struct_80093910* e;
    for (e = home; e != 0 && (e->unk8 & 1); e = e->unkC) {
        if (unk18(key, e->unk0) == 0) {
            if (replace) {
                void* old = e->unk4;
                e->unk4 = value;
                return old;
            }
            return value;
        }
    }
    if (home != e) {
        // Its home entry is in use: chain a free entry after it if it holds the same chain,
        // else move what it holds out to the free entry
        unsigned int j = unk14(home->unk0) & (unkC - 1);
        if (j == i) {
            unk4->unkC = home->unkC;
            home->unkC = unk4;
            home = unk4;
        } else {
            Struct_80093910* prev = &unk0[j];
            while (prev->unkC != home) {
                prev = prev->unkC;
            }
            prev->unkC = unk4;
            *unk4 = *home;
            home->unkC = 0;
        }
    }
    home->unk0 = key;
    home->unk4 = value;
    home->unk8 |= 1;
    unk10++;
    // On to the next free entry
    while (unk4->unk8 & 1) {
        if (unk4 == unk0) {
            unk4 = &unk0[unkC - 1];
        } else {
            unk4--;
        }
    }
    return 0;
}

void* Struct_80093884::fn_80093B94(const void* key) {
    // NON-MATCHING: register allocation
    if (unkC != 0) {
        for (Struct_80093910* e = &unk0[unk14(key) & (unkC - 1)]; e != 0 && (e->unk8 & 1);
             e = e->unkC) {
            if (unk18(key, e->unk0) == 0) {
                return e->unk4;
            }
        }
    }
    return 0;
}

bool Struct_80093884::fn_80093C48(int grow) {
    // NON-MATCHING: register moves; register allocation (1 fewer instruction than the original)
    unsigned int count = unkC;
    unsigned int n;
    if (grow) {
        n = count << 1;
        if (n < unk8) {
            n = unk8;
        }
    } else {
        n = count >> 1;
        if (n <= unk8) {
            return false;
        }
    }
    Struct_80093910* old = unk0;
    Struct_80093910* e = old;
    unk0 = new Struct_80093910[n];
    unkC = n;
    Struct_80093910* fresh = unk0;
    for (unsigned int i = n; i != 0; i--, fresh++) {
        fresh->unk0 = 0;
        fresh->unk4 = 0;
        fresh->unk8 = 0;
        fresh->unkC = 0;
    }
    unk4 = &unk0[unkC - 1];
    unk10 = 0;
    // Everything back in
    while (count-- != 0) {
        if (e->unk8 & 1) {
            fn_800939BC(e->unk0, e->unk4, false);
        }
        e++;
    }
    if (old != 0) {
        delete[] old;
    }
    return true;
}

extern "C" void fn_80093DFC(RwMatrix* m, const RtQuat* q) {
    // NON-MATCHING: float register allocation
    float x2 = 2.0f * q->imag.x;
    float y2 = 2.0f * q->imag.y;
    float z2 = 2.0f * q->imag.z;
    float xx = x2 * q->imag.x;
    float yy = y2 * q->imag.y;
    float zz = z2 * q->imag.z;
    float xy = y2 * q->imag.x;
    float xz = z2 * q->imag.x;
    float yz = z2 * q->imag.y;
    float xw = x2 * q->real;
    float yw = y2 * q->real;
    float zw = z2 * q->real;
    m->unk0.x = 1.0f - (yy + zz);
    m->unk10.x = xy - zw;
    m->unk20.x = xz + yw;
    m->unk0.y = xy + zw;
    m->unk10.y = 1.0f - (xx + zz);
    m->unk20.y = yz - xw;
    m->unk0.z = xz - yw;
    m->unk10.z = yz + xw;
    m->unk20.z = 1.0f - (xx + yy);
    m->unk30.z = 0.0f;
    m->unk30.y = 0.0f;
    m->unk30.x = 0.0f;
}

void fn_80093ED4(RwMatrix* m, const Struct_80007C74* eye, const Struct_80007C74* target,
                 const Struct_80007C74* up) {
    // NON-MATCHING: register moves; float register allocation (1 fewer instruction than the original)
    Struct_80007C74 at = *target - *eye;
    fn_normalize(at);
    Struct_80007C74 right = fn_cross(at, *up);
    fn_normalize(right);
    m->unk10.x = at.x;
    m->unk10.y = at.y;
    m->unk10.z = at.z;
    m->unk0.x = right.x;
    m->unk0.y = right.y;
    m->unk0.z = right.z;
    m->unk20.x = right.y * at.z - right.z * at.y;
    m->unk20.y = right.z * at.x - right.x * at.z;
    m->unk20.z = right.x * at.y - right.y * at.x;
    m->unk30.x = eye->x;
    m->unk30.y = eye->y;
    m->unk30.z = eye->z;
}

void fn_800941A4(Struct_80007BC8* m, const Struct_80007C74* eye, const Struct_80007C74* target,
                 const Struct_80007C74* up) {
    // NON-MATCHING: register moves; float register allocation (1 fewer instruction than the original)
    Struct_80007C74 at = *target - *eye;
    fn_normalize(at);
    Struct_80007C74 right = fn_cross(at, *up);
    fn_normalize(right);
    m->unk10.x = right.y * at.z - right.z * at.y;
    m->unk10.y = right.z * at.x - right.x * at.z;
    m->unk10.z = right.x * at.y - right.y * at.x;
    m->unk0.x = -right.x;
    m->unk0.y = -right.y;
    m->unk0.z = -right.z;
    m->unk20.x = at.x;
    m->unk20.y = at.y;
    m->unk20.z = at.z;
    m->unk30.x = eye->x;
    m->unk30.y = eye->y;
    m->unk30.z = eye->z;
}

// Sets the axis (0-2, or 3-5 for the opposite way) of v to 1 (or -1)
static inline void fn_unitAxis(float* v, int axis) {
    if (axis > 2) {
        int i = axis - 3;
        v[i] = -1.0f;
    } else {
        v[axis] = 1.0f;
    }
}

void fn_80094480(RwMatrix* m, const Struct_80007C74* eye, const Struct_80007C74* target,
                 const Struct_80007C74* up, int axisA, int axisB) {
    // NON-MATCHING: float loads and stores; float register allocation (1 fewer instruction than the original)
    // The axes picked by number (0-2, or 3-5 for the opposite ways)
    Struct_80031DC8_Matrix look;
    look.unkC = 0;
    float a[3];
    float b[3];
    a[0] = a[1] = a[2] = 0.0f;
    b[0] = b[1] = b[2] = 0.0f;
    fn_unitAxis(a, axisA);
    fn_unitAxis(b, axisB);
    m->unk10.x = a[0];
    m->unk10.y = a[1];
    m->unk10.z = a[2];
    m->unk0.x = a[1] * b[2] - a[2] * b[1];
    m->unk0.y = a[2] * b[0] - a[0] * b[2];
    m->unk0.z = a[0] * b[1] - a[1] * b[0];
    m->unk20.x = b[0];
    m->unk20.y = b[1];
    m->unk20.z = b[2];
    m->unk30.x = 0.0f;
    m->unk30.y = 0.0f;
    m->unk30.z = 0.0f;
    fn_80093ED4(&look, eye, target, up);
    fn_800951F8(m, &look);
}

void fn_800945B8(RwMatrix* m, const RtQuat* q) {
    // NON-MATCHING: float loads and stores; float register allocation, stack layout (4 more instructions than the original)
    Struct_80031DC8_Matrix rot;
    rot.unkC = 0;
    fn_80093DFC(&rot, q);
    fn_800951F8(m, &rot);
}

void fn_800946A0(RwMatrix* m, const RtQuat* q) {
    // NON-MATCHING: float loads and stores; float register allocation, stack layout (4 more instructions than the original)
    Struct_80031DC8_Matrix rot;
    rot.unkC = 0;
    fn_80093DFC(&rot, q);
    fn_800953D0(m, &rot);
}

void fn_80094788(Struct_80007BC8* m) {
    // NON-MATCHING: float register allocation
    // The axes are at right angles: the turn's inverse is its transpose
    float t = m->unk0.y;
    m->unk0.y = m->unk10.x;
    m->unk10.x = t;
    t = m->unk0.z;
    m->unk0.z = m->unk20.x;
    m->unk20.x = t;
    t = m->unk10.z;
    m->unk10.z = m->unk20.y;
    m->unk20.y = t;
    m->unk30.x = -m->unk30.x;
    m->unk30.y = -m->unk30.y;
    m->unk30.z = -m->unk30.z;
    fn_rotate(&m->unk30, m);
}

void fn_80094840(RwMatrix* m) {
    Struct_80031DC8_Matrix copy = *m;
    fn_800948F4((Struct_80007BC8*)m, (Struct_80007BC8*)&copy);
}

// a * b - c * d
static inline float fn_det2(float a, float b, float c, float d) {
    float p = a * b;
    float q = c * d;
    return p - q;
}

void fn_800948F4(Struct_80007BC8* out, const Struct_80007BC8* in) {
    // NON-MATCHING: float register allocation, offsets or constants
    float m0 = in->unk0.x;
    float m1 = in->unk0.y;
    float m2 = in->unk0.z;
    float m4 = in->unk10.x;
    float m5 = in->unk10.y;
    float m6 = in->unk10.z;
    float m8 = in->unk20.x;
    float m9 = in->unk20.y;
    float m10 = in->unk20.z;
    float m12 = in->unk30.x;
    float m13 = in->unk30.y;
    float m14 = in->unk30.z;
    float c1 = fn_det2(m1, m10, m9, m2);
    float c0 = fn_det2(m5, m10, m9, m6);
    float c2 = fn_det2(m1, m6, m5, m2);
    float inv = 1.0f / (m0 * c0 - m4 * c1 + m8 * c2);
    out->unk0.x = c0 * inv;
    out->unk0.y = -c1 * inv;
    out->unk0.z = c2 * inv;
    float d0 = fn_det2(m5, m14, m13, m6);
    out->unk10.x = inv * -(m4 * m10 - m8 * m6);
    float d1 = fn_det2(m1, m14, m13, m2);
    out->unk10.y = inv * (m0 * m10 - m8 * m2);
    float d2 = fn_det2(m9, m14, m13, m10);
    out->unk10.z = inv * -(m0 * m6 - m4 * m2);
    out->unk20.y = inv * -(m0 * m9 - m8 * m1);
    out->unk20.z = inv * (m0 * m5 - m4 * m1);
    out->unk20.x = inv * (m4 * m9 - m8 * m5);
    out->unk30.x = inv * -(m4 * d2 - m8 * d0 + m12 * c0);
    out->unk30.y = inv * (m0 * d2 - m8 * d1 + m12 * c1);
    out->unk30.z = inv * -(m0 * d0 - m4 * d1 + m12 * c2);
}

void fn_80094AF4(Struct_80007BC8* out, const Struct_80007BC8* a, const Struct_80007BC8* b) {
    Struct_80007BC8 inv;
    inv.unkC = 0;
    fn_800948F4(&inv, a);
    fn_80095608(out, b, &inv);
}

void fn_80094B58(Struct_80007BC8* m, Struct_80007C74* scale) {
    // NON-MATCHING: register moves; float register allocation (3 more instructions than the original)
    Struct_800059D4 right = m->unk0;
    Struct_800059D4 up = m->unk10;
    Struct_800059D4 at = m->unk20;
    float sx = fn_normalize(right);
    float sy = fn_normalize(up);
    float sz = fn_normalize(at);
    if (scale != 0) {
        scale->x = sx;
        scale->y = sy;
        scale->z = sz;
    }
    m->unk0 = right;
    m->unk10 = up;
    m->unk20 = at;
}

void fn_80094F10(const RwMatrix* m, Struct_80007C74* scale) {
    // NON-MATCHING: multiply-adds fused differently, float arithmetic; register allocation (integer and float) (6 more instructions than the original)
    scale->x = sqrtf(m->unk0.x * m->unk0.x + m->unk0.y * m->unk0.y + m->unk0.z * m->unk0.z);
    scale->y =
        sqrtf(m->unk10.x * m->unk10.x + m->unk10.y * m->unk10.y + m->unk10.z * m->unk10.z);
    scale->z =
        sqrtf(m->unk20.x * m->unk20.x + m->unk20.y * m->unk20.y + m->unk20.z * m->unk20.z);
}

void fn_800951F8(RwMatrix* m, const RwMatrix* b) {
    // NON-MATCHING: register allocation (integer and float), offsets or constants
    float m0 = m->unk0.x;
    float m1 = m->unk0.y;
    float m2 = m->unk0.z;
    float m4 = m->unk10.x;
    float m5 = m->unk10.y;
    float m6 = m->unk10.z;
    float m8 = m->unk20.x;
    float m9 = m->unk20.y;
    float m10 = m->unk20.z;
    float m12 = m->unk30.x;
    float m13 = m->unk30.y;
    float m14 = m->unk30.z;
    m->unk0.x = m0 * b->unk0.x + m1 * b->unk10.x + m2 * b->unk20.x;
    m->unk10.x = m4 * b->unk0.x + m5 * b->unk10.x + m6 * b->unk20.x;
    m->unk20.x = m8 * b->unk0.x + m9 * b->unk10.x + m10 * b->unk20.x;
    m->unk30.x = m12 * b->unk0.x + m13 * b->unk10.x + m14 * b->unk20.x + b->unk30.x;
    m->unk0.y = m0 * b->unk0.y + m1 * b->unk10.y + m2 * b->unk20.y;
    m->unk10.y = m4 * b->unk0.y + m5 * b->unk10.y + m6 * b->unk20.y;
    m->unk20.y = m8 * b->unk0.y + m9 * b->unk10.y + m10 * b->unk20.y;
    m->unk30.y = m12 * b->unk0.y + m13 * b->unk10.y + m14 * b->unk20.y + b->unk30.y;
    m->unk0.z = m0 * b->unk0.z + m1 * b->unk10.z + m2 * b->unk20.z;
    m->unk10.z = m4 * b->unk0.z + m5 * b->unk10.z + m6 * b->unk20.z;
    m->unk20.z = m8 * b->unk0.z + m9 * b->unk10.z + m10 * b->unk20.z;
    m->unk30.z = m12 * b->unk0.z + m13 * b->unk10.z + m14 * b->unk20.z + b->unk30.z;
}

void fn_800953D0(RwMatrix* m, const RwMatrix* b) {
    // NON-MATCHING: float loads and stores; float register allocation, stack layout (4 fewer instructions than the original)
    float m0 = m->unk0.x;
    float m1 = m->unk0.y;
    float m2 = m->unk0.z;
    float m4 = m->unk10.x;
    float m5 = m->unk10.y;
    float m6 = m->unk10.z;
    float m8 = m->unk20.x;
    float m9 = m->unk20.y;
    float m10 = m->unk20.z;
    float m12 = m->unk30.x;
    float m13 = m->unk30.y;
    float m14 = m->unk30.z;
    m->unk0.x = m0 * b->unk0.x + m4 * b->unk0.y + m8 * b->unk0.z;
    m->unk10.x = m0 * b->unk10.x + m4 * b->unk10.y + m8 * b->unk10.z;
    m->unk20.x = m0 * b->unk20.x + m4 * b->unk20.y + m8 * b->unk20.z;
    m->unk30.x = m12 + (m0 * b->unk30.x + m4 * b->unk30.y + m8 * b->unk30.z);
    m->unk0.y = m1 * b->unk0.x + m5 * b->unk0.y + m9 * b->unk0.z;
    m->unk10.y = m1 * b->unk10.x + m5 * b->unk10.y + m9 * b->unk10.z;
    m->unk20.y = m1 * b->unk20.x + m5 * b->unk20.y + m9 * b->unk20.z;
    m->unk30.y = m13 + (m1 * b->unk30.x + m5 * b->unk30.y + m9 * b->unk30.z);
    m->unk0.z = m2 * b->unk0.x + m6 * b->unk0.y + m10 * b->unk0.z;
    m->unk10.z = m2 * b->unk10.x + m6 * b->unk10.y + m10 * b->unk10.z;
    m->unk20.z = m2 * b->unk20.x + m6 * b->unk20.y + m10 * b->unk20.z;
    m->unk30.z = m14 + (m2 * b->unk30.x + m6 * b->unk30.y + m10 * b->unk30.z);
}

void fn_80095608(Struct_80007BC8* out, const Struct_80007BC8* a, const Struct_80007BC8* b) {
    // NON-MATCHING: register allocation (integer and float), offsets or constants
    out->unk0.x = b->unk0.x * a->unk0.x + b->unk0.y * a->unk10.x + b->unk0.z * a->unk20.x;
    out->unk10.x = b->unk10.x * a->unk0.x + b->unk10.y * a->unk10.x + b->unk10.z * a->unk20.x;
    out->unk20.x = b->unk20.x * a->unk0.x + b->unk20.y * a->unk10.x + b->unk20.z * a->unk20.x;
    out->unk30.x =
        b->unk30.x * a->unk0.x + b->unk30.y * a->unk10.x + b->unk30.z * a->unk20.x + a->unk30.x;
    out->unk0.y = b->unk0.x * a->unk0.y + b->unk0.y * a->unk10.y + b->unk0.z * a->unk20.y;
    out->unk10.y = b->unk10.x * a->unk0.y + b->unk10.y * a->unk10.y + b->unk10.z * a->unk20.y;
    out->unk20.y = b->unk20.x * a->unk0.y + b->unk20.y * a->unk10.y + b->unk20.z * a->unk20.y;
    out->unk30.y =
        b->unk30.x * a->unk0.y + b->unk30.y * a->unk10.y + b->unk30.z * a->unk20.y + a->unk30.y;
    out->unk0.z = b->unk0.x * a->unk0.z + b->unk0.y * a->unk10.z + b->unk0.z * a->unk20.z;
    out->unk10.z = b->unk10.x * a->unk0.z + b->unk10.y * a->unk10.z + b->unk10.z * a->unk20.z;
    out->unk20.z = b->unk20.x * a->unk0.z + b->unk20.y * a->unk10.z + b->unk20.z * a->unk20.z;
    out->unk30.z =
        b->unk30.x * a->unk0.z + b->unk30.y * a->unk10.z + b->unk30.z * a->unk20.z + a->unk30.z;
}

// A transform from its rows
static inline Struct_80007BC8 fn_rows(float m0, float m1, float m2, float m4, float m5, float m6,
                                      float m8, float m9, float m10, float m12, float m13,
                                      float m14) {
    Struct_80007BC8 m;
    m.unk0.x = m0;
    m.unk0.y = m1;
    m.unk0.z = m2;
    m.unkC = 0;
    m.unk10.x = m4;
    m.unk10.y = m5;
    m.unk10.z = m6;
    m.unk1C = 0;
    m.unk20.x = m8;
    m.unk20.y = m9;
    m.unk20.z = m10;
    m.unk2C = 0;
    m.unk30.x = m12;
    m.unk30.y = m13;
    m.unk30.z = m14;
    m.unk3C = 0;
    return m;
}

// NON-MATCHING: the static initialiser that builds these is 65 instructions shorter than the
// original's and loads its floats differently
Struct_80007BC8 lbl_804BFEA0 = fn_rows(1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f,
                                       0.0f, 0.0f, 0.0f);
Struct_80007BC8 lbl_804BFEE0 = fn_rows(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                       0.0f, 0.0f, 0.0f);
