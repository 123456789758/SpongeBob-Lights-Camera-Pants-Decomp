// The file name is made up (the original's isn't known).
// Plane maths: moving a plane by a matrix, which side of a plane points are, clipping a polygon by
// a plane, and where two planes meet. The names are made up.
#include "engine/physics/unk_8000C478.h"
#include "engine/camera/unk_80023FF8.h"
#include <math.h>

// 0x8009674C
// Moves the plane by m
void fn_8009674C(Struct_80025034* plane, const RwMatrixTag* m) {
    Struct_80007C74 pos(m->pos);
    float x = plane->unk0.x;
    float y = plane->unk0.y;
    float z = plane->unk0.z;
    float nx = x * m->right.x + y * m->up.x + z * m->at.x;
    float ny = x * m->right.y + y * m->up.y + z * m->at.y;
    float nz = x * m->right.z + y * m->up.z + z * m->at.z;
    plane->unk0.x = nx;
    plane->unk0.y = ny;
    plane->unk0.z = nz;
    plane->unkC += fn_dot(pos, plane->unk0);
}

// 0x800967E0
int Struct_8000DCDC::fn_800967E0(const Struct_80007C74* p, int count, float eps) const {
    int sides = 0;
    for (int i = 0; i < count; i++) {
        float d = fn_distance(p[i]);
        if (d > eps) {
            sides |= 1;
        } else if (d < -eps) {
            sides |= 2;
        }
    }
    if (sides == 0) {
        return 0;
    }
    if (sides == 1) {
        return 1;
    }
    return sides == 2 ? 2 : 3;
}

// 0x8009687C
int Struct_8000DCDC::fn_8009687C(const Struct_80007C74* in, int count,
                                 Struct_80007C74* out) const {
    bool prevIn;
    const Struct_80007C74* prev = in + count - 1;
    Struct_80007C74* dst = out;
    float prevD = fn_distance(*prev);
    prevIn = prevD > 0.0f;
    for (int i = 0; i < count; i++) {
        const Struct_80007C74* cur = in;
        if (prevIn) {
            *dst++ = *prev;
        }
        float d = fn_distance(*cur);
        bool curIn = d > 0.0f;
        if (prevIn != curIn) {
            float t = -prevD / (d - prevD);
            *dst++ = *prev + (*cur - *prev) * t;
        }
        in++;
        prev = cur;
        prevD = d;
        prevIn = curIn;
    }
    return dst - out;
}

// 0x800969D4
// Where planes a and b meet: a point on the line and its direction (false if they're nearer
// parallel than eps)
bool fn_800969D4(const Struct_8000DCDC* a, const Struct_8000DCDC* b, Struct_80007C74* point,
                 Struct_80007C74* dir, float eps) {
    float d = fn_dot(a->unk0, b->unk0);
    float det = 1.0f - d * d;
    if (fabsf(det) < eps) {
        return false;
    }
    float inv = 1.0f / det;
    float ca = inv * (a->unkC - d * b->unkC);
    float cb = inv * (b->unkC - d * a->unkC);
    dir->x = a->unk0.y * b->unk0.z - a->unk0.z * b->unk0.y;
    dir->y = a->unk0.z * b->unk0.x - a->unk0.x * b->unk0.z;
    dir->z = a->unk0.x * b->unk0.y - a->unk0.y * b->unk0.x;
    *point = a->unk0 * ca + b->unk0 * cb;
    return true;
}
