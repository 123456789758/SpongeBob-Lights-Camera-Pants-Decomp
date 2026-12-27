// The file name is made up (the original's isn't known).
// Quaternions (RenderWare's RtQuat): from a rotation matrix, the rotation taking one direction to
// another, from an angle about an axis, to Euler angles, and between two quaternions (slerp), and
// the identity and zero quaternions. The names are made up.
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
void fn_80093DFC(RwMatrixTag* m, const RtQuat* q);

// 0x80096AA4
void fn_80096AA4() {}

// 0x80096AA8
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

// m's element in a row and column (each row has a fourth word)
static inline float fn_element(const float* m, int row, int column) {
    return m[row * 4 + column];
}

// The axis after each (x, y, z)
static int lbl_80395DB0[] = {1, 2, 0};

extern "C" {

// 0x80096AAC
// q from the rotation in m (made unit length if unit is set)
void fn_80096AAC(RtQuat* q, const RwMatrixTag* m, bool unit) {
    // The matrix's rows (its words: each row has a fourth)
    const float* e = &m->right.x;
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
        if (e[10] > fn_element(e, i, i)) {
            i = 2;
        }
        int j = lbl_80395DB0[i];
        int k = lbl_80395DB0[j];
        float s = sqrtf(fn_element(e, i, i) - fn_element(e, j, j) - fn_element(e, k, k) + 1.0f);
        float r = 0.5f / s;
        v[i] = 0.5f * s;
        q->real = r * (fn_element(e, j, k) - fn_element(e, k, j));
        v[j] = r * (fn_element(e, i, j) + fn_element(e, j, i));
        v[k] = r * (fn_element(e, i, k) + fn_element(e, k, i));
    }
    if (unit) {
        fn_normalize(q);
    }
}

// 0x80096F48
// The rotation taking direction a to direction b
void fn_80096F48(RtQuat* q, const RwV3d* a, const RwV3d* b) {
    // Halfway between a and b
    RwV3d h;
    h.x = a->x;
    h.y = a->y;
    h.z = a->z;
    h.x += b->x;
    h.y += b->y;
    h.z += b->z;
    float len = sqrtf(h.x * h.x + h.y * h.y + h.z * h.z);
    if (len == 0.0f) {
        h.x = h.y = h.z = 0.0f;
    } else {
        float s = 1.0f / len;
        h.x *= s;
        h.y *= s;
        h.z *= s;
    }
    q->imag.x = a->y * h.z - a->z * h.y;
    q->imag.y = a->z * h.x - a->x * h.z;
    q->imag.z = a->x * h.y - a->y * h.x;
    q->real = a->x * h.x + a->y * h.y + a->z * h.z;
}

// 0x800970CC
// The rotation by angle (radians) about axis
void fn_800970CC(RtQuat* q, const RwV3d* axis, float angle, bool unit) {
    float s;
    float half = 0.5f * angle;
    s = sin(half);
    q->real = cos(half);
    q->imag.x = axis->x * s;
    q->imag.y = axis->y * s;
    q->imag.z = axis->z * s;
    if (unit) {
        fn_normalize(q);
    }
}

// How much of each of two quaternions makes the one at t between them, given the cosine of the
// angle between them (this name is made up too: the function was inlined everywhere, so the
// original has no copy of its own)
void fn_slerpWeights(float c, float t, float* sa, float* sb) {
    if (1.0f - c > 1e-6f) {
        float angle = acos(c);
        float r = 1.0f / (float)sin(angle);
        *sa = r * (float)sin((1.0f - t) * angle);
        *sb = r * (float)sin(t * angle);
    } else {
        *sa = 1.0f - t;
        *sb = t;
    }
}

// q's rotation as angles about x, y and z
// 0x800972DC
void fn_800972DC(const RtQuat* q, RwV3d* angles) {
    RwMatrixTag m __attribute__((aligned(16)));
    m.flags = 0;
    float x = q->imag.x;
    float y = q->imag.y;
    float z = q->imag.z;
    float w = q->real;
    // The length isn't used (all that's left of it is sqrtf's comparison with 0)
    float length = sqrtf(x * x + y * y + z * z + w * w);
    fn_80093DFC(&m, q);
    angles->y = asin(-m.right.z);
    if (fabsf(angles->y - 1.5707964f) < 1e-12) {
        angles->x = 0.0f;
        angles->y = 1.5707964f;
        angles->z = acos(m.up.y);
    } else {
        angles->x = atan2(m.up.z, m.at.z);
        angles->z = atan2(m.right.y, m.right.x);
    }
}

// 0x800973CC
// q between a and b at t (along the shorter way)
void fn_800973CC(RtQuat* q, const RtQuat* a, const RtQuat* b, float t) {
    float bw = b->real;
    bool same = a->real == bw && a->imag.x == b->imag.x && a->imag.y == b->imag.y &&
                a->imag.z == b->imag.z;
    if (same) {
        q->imag.x = a->imag.x;
        q->imag.y = a->imag.y;
        q->imag.z = a->imag.z;
        q->real = a->real;
        return;
    }
    float bx, by, bz;
    float c = a->imag.x * (bx = b->imag.x) + a->imag.y * (by = b->imag.y) +
              a->imag.z * (bz = b->imag.z) + a->real * bw;
    if (c < 0.0f) {
        c = -c;
        bx = -bx;
        by = -by;
        bz = -bz;
        bw = -bw;
    }
    float sb;
    float sa;
    fn_slerpWeights(c, t, &sa, &sb);
    q->imag.x = sa * a->imag.x + sb * bx;
    q->imag.y = sa * a->imag.y + sb * by;
    q->imag.z = sa * a->imag.z + sb * bz;
    q->real = sa * a->real + sb * bw;
}
}

// The identity, and zero
Struct_800975D0 lbl_804BFF20(0.0f, 0.0f, 0.0f, 1.0f);
Struct_800975D0 lbl_804BFF30(0.0f, 0.0f, 0.0f, 0.0f);
