// The file name is made up (the original's isn't known).
// Quaternions (RenderWare's RtQuat): from a rotation matrix, the rotation taking one direction to
// another, from an angle about an axis, to Euler angles, and between two quaternions (slerp), and
// the identity and zero quaternions. The names are made up.
// NON-MATCHING: 5 of 8 functions still differ (fn_800972DC is missing a compare whose result isn't
// used; the others only in float registers and the order two operations are scheduled in).
#include "engine/math/unk_80096AA4.h"
#include "engine/objects/unk_80021BB0.h"
#include <math.h>

// A quaternion set from its parts
struct Struct_800975D0 : public RtQuat {
    Struct_800975D0(float x, float y, float z, float w) {
        imag.x = x;
        imag.y = y;
        imag.z = z;
        real = w;
    }
};

extern "C" {
// m from a unit quaternion q
void fn_80093DFC(RwMatrix* m, const RtQuat* q);

void fn_80096AA4() {}

void fn_80096AA8() {}
}

// Makes q unit length (the identity if it's zero)
static inline void fn_normalize(RtQuat* q) {
    float len = sqrtf(q->imag.x * q->imag.x + q->imag.y * q->imag.y + q->imag.z * q->imag.z +
                      q->real * q->real);
    if (len == 0.0f) {
        q->imag.z = 0.0f;
        q->imag.y = 0.0f;
        q->imag.x = 0.0f;
        q->real = 1.0f;
    } else {
        float s = 1.0f / len;
        q->imag.x *= s;
        q->imag.y *= s;
        q->imag.z *= s;
        q->real *= s;
    }
}

// The axis after each (x, y, z)
static int lbl_80395DB0[] = {1, 2, 0};

extern "C" {

// q from the rotation in m (made unit length if unit is set)
void fn_80096AAC(RtQuat* q, const RwMatrix* m, bool unit) {
    // NON-MATCHING: register allocation (integer and float)
    // The matrix's rows (its words: each row has a fourth)
    const float* e = &m->unk0.x;
    int i = 0;
    float trace = e[0] + e[5] + e[10];
    if (trace >= 0.0f) {
        float s = sqrtf(trace + 1.0f);
        float r = 0.5f / s;
        q->real = 0.5f * s;
        q->imag.x = r * (e[6] - e[9]);
        q->imag.y = r * (e[8] - e[2]);
        q->imag.z = r * (e[1] - e[4]);
    } else {
        float* v = &q->imag.x;
        if (e[5] > e[0]) {
            i = 1;
        }
        if (e[10] > e[i * 4 + i]) {
            i = 2;
        }
        int j = lbl_80395DB0[i];
        int k = lbl_80395DB0[j];
        float s = sqrtf(e[i * 4 + i] - e[j * 4 + j] - e[k * 4 + k] + 1.0f);
        float r = 0.5f / s;
        v[i] = 0.5f * s;
        q->real = r * (e[j * 4 + k] - e[k * 4 + j]);
        v[j] = r * (e[i * 4 + j] + e[j * 4 + i]);
        v[k] = r * (e[i * 4 + k] + e[k * 4 + i]);
    }
    if (unit) {
        fn_normalize(q);
    }
}

// The rotation taking direction a to direction b
void fn_80096F48(RtQuat* q, const RwV3d* a, const RwV3d* b) {
    // NON-MATCHING: float register allocation
    float hy = a->y + b->y;
    float hx = a->x + b->x;
    float hz = a->z + b->z;
    float len = sqrtf(hx * hx + hy * hy + hz * hz);
    float x, y, z;
    if (len == 0.0f) {
        z = 0.0f;
        y = 0.0f;
        x = 0.0f;
    } else {
        float s = 1.0f / len;
        x = hx * s;
        y = hy * s;
        z = hz * s;
    }
    q->imag.x = a->y * z - a->z * y;
    q->imag.y = a->z * x - a->x * z;
    q->imag.z = a->x * y - a->y * x;
    q->real = a->x * x + a->y * y + a->z * z;
}

// The rotation by angle (radians) about axis
void fn_800970CC(RtQuat* q, const RwV3d* axis, float angle, int unit) {
    // NON-MATCHING: comparisons, integer arithmetic; float register allocation
    float half = 0.5f * angle;
    float s = sin(half);
    q->real = cos(half);
    q->imag.x = axis->x * s;
    q->imag.y = axis->y * s;
    q->imag.z = axis->z * s;
    if (unit) {
        fn_normalize(q);
    }
}

// q's rotation as angles about x, y and z
// NON-MATCHING: the original also squares q's four parts and compares the sum with 0.0f (the result
// isn't used, so nothing here keeps it)
void fn_800972DC(const RtQuat* q, RwV3d* angles) {
    // NON-MATCHING: multiply-adds fused differently, float loads and stores, comparisons, float arithmetic (10 fewer instructions than the original)
    RwMatrix m __attribute__((aligned(16)));
    m.unkC = 0;
    fn_80093DFC(&m, q);
    angles->y = asin(-m.unk0.z);
    if (fabsf(angles->y - 1.5707964f) < 1e-12) {
        angles->x = 0.0f;
        angles->y = 1.5707964f;
        angles->z = acos(m.unk10.y);
    } else {
        angles->x = atan2(m.unk10.z, m.unk20.z);
        angles->z = atan2(m.unk0.y, m.unk0.x);
    }
}

static inline bool operator==(const RtQuat& a, const RtQuat& b) {
    return a.real == b.real && a.imag.x == b.imag.x && a.imag.y == b.imag.y &&
           a.imag.z == b.imag.z;
}

// q between a and b at t (along the shorter way)
void fn_800973CC(RtQuat* q, const RtQuat* a, const RtQuat* b, float t) {
    // NON-MATCHING: register moves; register allocation (integer and float) (1 more instruction than the original)
    if (*a == *b) {
        q->imag.x = a->imag.x;
        q->imag.y = a->imag.y;
        q->imag.z = a->imag.z;
        q->real = a->real;
        return;
    }
    float bx = b->imag.x;
    float by = b->imag.y;
    float bz = b->imag.z;
    float bw = b->real;
    float c = a->imag.x * bx + a->imag.y * by + a->imag.z * bz + a->real * bw;
    if (c < 0.0f) {
        c = -c;
        bx = -bx;
        by = -by;
        bz = -bz;
        bw = -bw;
    }
    float sa;
    float sb;
    if (1.0f - c > 1e-6f) {
        float angle = acos(c);
        float r = 1.0f / (float)sin(angle);
        sa = r * (float)sin((1.0f - t) * angle);
        sb = r * (float)sin(t * angle);
    } else {
        sa = 1.0f - t;
        sb = t;
    }
    q->imag.x = sa * a->imag.x + sb * bx;
    q->imag.y = sa * a->imag.y + sb * by;
    q->imag.z = sa * a->imag.z + sb * bz;
    q->real = sa * a->real + sb * bw;
}
}

// The identity, and zero
Struct_800975D0 lbl_804BFF20(0.0f, 0.0f, 0.0f, 1.0f);
Struct_800975D0 lbl_804BFF30(0.0f, 0.0f, 0.0f, 0.0f);
