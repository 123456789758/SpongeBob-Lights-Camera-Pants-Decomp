// The file name is made up (the original's isn't known).
// Plane maths: moving a plane by a matrix, which side of a plane points are, clipping a polygon by
// a plane, and where two planes meet. The names are made up.
// NON-MATCHING: 4 of 4 functions still differ slightly (float registers numbered differently, a
// constant loaded one instruction apart, and where one flag is first set).
#include "engine/physics/unk_8000C478.h"
#include "engine/camera/unk_80023FF8.h"
#include <math.h>

// Moves the plane by m
void fn_8009674C(Struct_80025034* plane, const RwMatrix* m) {
    // NON-MATCHING: float register allocation
    float x = plane->unk0.x;
    float y = plane->unk0.y;
    float z = plane->unk0.z;
    plane->unk0.x = x * m->unk0.x + y * m->unk10.x + z * m->unk20.x;
    plane->unk0.y = x * m->unk0.y + y * m->unk10.y + z * m->unk20.y;
    plane->unk0.z = x * m->unk0.z + y * m->unk10.z + z * m->unk20.z;
    plane->unkC += plane->unk0.x * m->unk30.x + plane->unk0.y * m->unk30.y +
                   plane->unk0.z * m->unk30.z;
}

int Struct_8000DCDC::fn_800967E0(const Struct_80007C74* p, int count, float eps) const {
    // NON-MATCHING: instruction order
    int sides = 0;
    for (int i = 0; i < count; i++) {
        float d = fn_distance(*p);
        if (d > eps) {
            sides |= 1;
        } else if (d < -eps) {
            sides |= 2;
        }
        p++;
    }
    if (sides == 0) {
        return 0;
    }
    if (sides == 1) {
        return 1;
    }
    return sides == 2 ? 2 : 3;
}

int Struct_8000DCDC::fn_8009687C(const Struct_80007C74* in, int count,
                                 Struct_80007C74* out) const {
    // NON-MATCHING: register allocation
    Struct_80007C74* start = out;
    const Struct_80007C74* prev = in + count - 1;
    float prevD = fn_distance(*prev);
    bool prevIn = prevD > 0.0f;
    for (int i = 0; i < count; i++) {
        const Struct_80007C74* cur = in;
        if (prevIn) {
            *out++ = *prev;
        }
        float d = fn_distance(*cur);
        bool curIn = d > 0.0f;
        if (prevIn != curIn) {
            float t = -prevD / (d - prevD);
            *out++ = *prev + (*cur - *prev) * t;
        }
        in++;
        prev = cur;
        prevD = d;
        prevIn = curIn;
    }
    return out - start;
}

// Where planes a and b meet: a point on the line and its direction (false if they're nearer
// parallel than eps)
bool fn_800969D4(const Struct_8000DCDC* a, const Struct_8000DCDC* b, Struct_80007C74* point,
                 Struct_80007C74* dir, float eps) {
    // NON-MATCHING: float register allocation
    float d = fn_dot(a->unk0, b->unk0);
    float det = 1.0f - d * d;
    if (fabsf(det) < eps) {
        return false;
    }
    float inv = 1.0f / det;
    float ca = inv * (a->unkC - d * b->unkC);
    float cb = inv * (b->unkC - d * a->unkC);
    *dir = fn_cross(a->unk0, b->unk0);
    *point = a->unk0 * ca + b->unk0 * cb;
    return true;
}
