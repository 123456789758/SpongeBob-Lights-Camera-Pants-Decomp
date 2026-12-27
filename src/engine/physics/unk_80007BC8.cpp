// The file name is made up (the original's isn't known).
// Oriented box tests: a box's extents through a rotation, box vs box by separating axes, and sphere vs
// box; and the out-of-line constructor of the vector type Struct_80007C74. The functions keep their
// address names.
#include <math.h>
#include "engine/unk_types.h"

// 0x80007BC8
// The half extents along the world axes of a box with these half extents (extent), rotated by m
void fn_80007BC8(const Struct_800059D4* extent, const float (*m)[4], Struct_800059D4* out) {
    out->x = extent->x * fabsf(m[0][0]) + extent->y * fabsf(m[1][0]) + extent->z * fabsf(m[2][0]);
    out->y = extent->x * fabsf(m[0][1]) + extent->y * fabsf(m[1][1]) + extent->z * fabsf(m[2][1]);
    out->z = extent->x * fabsf(m[0][2]) + extent->y * fabsf(m[1][2]) + extent->z * fabsf(m[2][2]);
}

// 0x80007C74
Struct_80007C74::Struct_80007C74() {}

// This function isn't in the game. The linker stripped whatever used 0.0f here: what it did is
// unknown, and the name and the body are a guess
static float dummy() {
    return 0.0f;
}

// 0x80007C78
// Box a vs box b, by separating axes: each box's three axes, then (unless two axes are nearly
// parallel, when those tests are unreliable and the boxes count as touching) the nine crosses
bool fn_80007C78(const Struct_80007C78* a, const Struct_80007C78* b) {
    float c[3][3];
    float absC[3][3];
    float ad0;
    float ad1;
    float ad2;
    float r;
    float r0;
    float r1;
    float r01;
    int i;
    const float cutoff = 0.999999f;
    bool parallel = false;
    Struct_800059D4 d = b->unk30 - a->unk30;

    for (i = 0; i < 3; i++) {
        c[0][i] = fn_dot(a->unk0[0], b->unk0[i]);
        absC[0][i] = fabsf(c[0][i]);
        if (absC[0][i] > cutoff) {
            parallel = true;
        }
    }
    ad0 = fn_dot(a->unk0[0], d);
    r = fabsf(ad0);
    r1 = b->unk24.x * absC[0][0] + b->unk24.y * absC[0][1] + b->unk24.z * absC[0][2];
    r01 = a->unk24.x + r1;
    if (r > r01) {
        return false;
    }

    for (i = 0; i < 3; i++) {
        c[1][i] = fn_dot(a->unk0[1], b->unk0[i]);
        absC[1][i] = fabsf(c[1][i]);
        if (absC[1][i] > cutoff) {
            parallel = true;
        }
    }
    ad1 = fn_dot(a->unk0[1], d);
    r = fabsf(ad1);
    r1 = b->unk24.x * absC[1][0] + b->unk24.y * absC[1][1] + b->unk24.z * absC[1][2];
    r01 = a->unk24.y + r1;
    if (r > r01) {
        return false;
    }

    for (i = 0; i < 3; i++) {
        c[2][i] = fn_dot(a->unk0[2], b->unk0[i]);
        absC[2][i] = fabsf(c[2][i]);
        if (absC[2][i] > cutoff) {
            parallel = true;
        }
    }
    ad2 = fn_dot(a->unk0[2], d);
    r = fabsf(ad2);
    r1 = b->unk24.x * absC[2][0] + b->unk24.y * absC[2][1] + b->unk24.z * absC[2][2];
    r01 = a->unk24.z + r1;
    if (r > r01) {
        return false;
    }

    r = fabsf(fn_dot(b->unk0[0], d));
    r0 = a->unk24.x * absC[0][0] + a->unk24.y * absC[1][0] + a->unk24.z * absC[2][0];
    r01 = r0 + b->unk24.x;
    if (r > r01) {
        return false;
    }

    r = fabsf(fn_dot(b->unk0[1], d));
    r0 = a->unk24.x * absC[0][1] + a->unk24.y * absC[1][1] + a->unk24.z * absC[2][1];
    r01 = r0 + b->unk24.y;
    if (r > r01) {
        return false;
    }

    r = fabsf(fn_dot(b->unk0[2], d));
    r0 = a->unk24.x * absC[0][2] + a->unk24.y * absC[1][2] + a->unk24.z * absC[2][2];
    r01 = r0 + b->unk24.z;
    if (r > r01) {
        return false;
    }

    if (parallel) {
        return true;
    }

    r = fabsf(ad2 * c[1][0] - ad1 * c[2][0]);
    r0 = a->unk24.y * absC[2][0] + a->unk24.z * absC[1][0];
    r1 = b->unk24.y * absC[0][2] + b->unk24.z * absC[0][1];
    r01 = r0 + r1;
    if (r > r01) {
        return false;
    }

    r = fabsf(ad2 * c[1][1] - ad1 * c[2][1]);
    r0 = a->unk24.y * absC[2][1] + a->unk24.z * absC[1][1];
    r1 = b->unk24.x * absC[0][2] + b->unk24.z * absC[0][0];
    r01 = r0 + r1;
    if (r > r01) {
        return false;
    }

    r = fabsf(ad2 * c[1][2] - ad1 * c[2][2]);
    r0 = a->unk24.y * absC[2][2] + a->unk24.z * absC[1][2];
    r1 = b->unk24.x * absC[0][1] + b->unk24.y * absC[0][0];
    r01 = r0 + r1;
    if (r > r01) {
        return false;
    }

    r = fabsf(ad0 * c[2][0] - ad2 * c[0][0]);
    r0 = a->unk24.x * absC[2][0] + a->unk24.z * absC[0][0];
    r1 = b->unk24.y * absC[1][2] + b->unk24.z * absC[1][1];
    r01 = r0 + r1;
    if (r > r01) {
        return false;
    }

    r = fabsf(ad0 * c[2][1] - ad2 * c[0][1]);
    r0 = a->unk24.x * absC[2][1] + a->unk24.z * absC[0][1];
    r1 = b->unk24.x * absC[1][2] + b->unk24.z * absC[1][0];
    r01 = r0 + r1;
    if (r > r01) {
        return false;
    }

    r = fabsf(ad0 * c[2][2] - ad2 * c[0][2]);
    r0 = a->unk24.x * absC[2][2] + a->unk24.z * absC[0][2];
    r1 = b->unk24.x * absC[1][1] + b->unk24.y * absC[1][0];
    r01 = r0 + r1;
    if (r > r01) {
        return false;
    }

    r = fabsf(ad1 * c[0][0] - ad0 * c[1][0]);
    r0 = a->unk24.x * absC[1][0] + a->unk24.y * absC[0][0];
    r1 = b->unk24.y * absC[2][2] + b->unk24.z * absC[2][1];
    r01 = r0 + r1;
    if (r > r01) {
        return false;
    }

    r = fabsf(ad1 * c[0][1] - ad0 * c[1][1]);
    r0 = a->unk24.x * absC[1][1] + a->unk24.y * absC[0][1];
    r1 = b->unk24.x * absC[2][2] + b->unk24.z * absC[2][0];
    r01 = r0 + r1;
    if (r > r01) {
        return false;
    }

    r = fabsf(ad1 * c[0][2] - ad0 * c[1][2]);
    r0 = a->unk24.x * absC[1][2] + a->unk24.y * absC[0][2];
    r1 = b->unk24.x * absC[2][1] + b->unk24.y * absC[2][0];
    r01 = r0 + r1;
    if (r > r01) {
        return false;
    }

    return true;
}

// 0x800083E4
// Sphere (center p, radius) vs box: true when the box's nearest point is within the radius
bool fn_800083E4(float radius, const Struct_800059D4* p, const Struct_80007C78* box) {
    Struct_800059D4 l;
    l.x = p->x * box->unk0[0].x + p->y * box->unk0[1].x + p->z * box->unk0[2].x;
    l.y = p->x * box->unk0[0].y + p->y * box->unk0[1].y + p->z * box->unk0[2].y;
    l.z = p->x * box->unk0[0].z + p->y * box->unk0[1].z + p->z * box->unk0[2].z;
    float dist = 0.0f;
    for (int i = 0; i < 3; i++) {
        float lo = box->unk30[i] - box->unk24[i];
        if (l[i] < lo) {
            float s = l[i] - lo;
            dist += s * s;
        } else {
            float hi = box->unk30[i] + box->unk24[i];
            if (l[i] > hi) {
                float s = l[i] - hi;
                dist += s * s;
            }
        }
    }
    return dist <= radius * radius;
}
