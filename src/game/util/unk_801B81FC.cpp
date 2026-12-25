// The file name is made up (the original's isn't known).
// Rotation helpers: a spinner that turns a matrix about an axis, getting up to speed over a set
// time, and two functions that turn a matrix a step at a time towards a direction, in space or about
// the Y axis only. The names are made up.
// NON-MATCHING: 3 functions
#include "game/util/unk_801B81FC.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "engine/math/unk_80007C74.h"
#include "engine/math/unk_80096AA4.h"
#include <math.h>

extern "C" {
double acos(double x);
double sin(double x);
double cos(double x);
}

// The smaller of the two
static inline float fn_min(const float& a, const float& b) {
    // NON-MATCHING: first draft
    return b < a ? b : a;
}

// Turns v about the Y axis by the angle of sine s and cosine c
static inline void fn_rotateY(RwV3d* v, float s, float c) {
    // NON-MATCHING: first draft
    float x = v->x;
    v->x = x * c + v->z * s;
    v->z = x * -s + v->z * c;
}

// 0x801B81FC
Struct_801B81FC::Struct_801B81FC(const Struct_80007C74& axis, float rampTime, float speed)
    : unk0(axis), unkC(0.0f), unk10(speed), unk14(rampTime) {
    // NON-MATCHING: first draft
}

// 0x801B8228
void Struct_801B81FC::fn_801B8228() {
    unkC = 0.0f;
}

// 0x801B8234
void Struct_801B81FC::fn_801B8234(float dt, RwMatrix* m, const float* speed) {
    unkC += dt;
    float scale = 1.0f;
    if (unk14 > 0.0f && unkC < unk14) {
        scale = fn_min(unkC / unk14, 1.0f);
    }
    if (speed != 0) {
        unk10 = *speed;
    }
    RtQuat q;
    fn_800970CC(&q, reinterpret_cast<const RwV3d*>(&unk0), scale * (dt * unk10), 1);
    fn_800946A0(m, &q);
}

// 0x801B82DC
bool fn_801B82DC(RwMatrix* m, Struct_80007C74* from, Struct_80007C74* to, Struct_80007C74* axis,
                 float step) {
    // NON-MATCHING: first draft
    fn_normalize(to);
    fn_normalize(from);
    // Opposite ways: go round by way of the axis
    if (fn_dot(*from, *to) < -0.95f) {
        *to = fn_cross(*from, *axis);
    }
    float angle = acos(fn_clamp(fn_dot(*from, *to), -1.0f, 1.0f));
    if (angle > 0.000001f) {
        bool done = false;
        RtQuat q;
        fn_80096F48(&q, reinterpret_cast<const RwV3d*>(from), reinterpret_cast<const RwV3d*>(to));
        float t = step / angle;
        if (t >= 1.0f || t < 0.0f) {
            t = 1.0f;
            done = true;
        }
        RtQuat identity;
        identity.imag.x = identity.imag.y = identity.imag.z = 0.0f;
        identity.real = 1.0f;
        fn_800973CC(&q, &identity, &q, t);
        Struct_80007C74 pos(m->unk30);
        fn_800945B8(m, &q);
        m->unk30.x = pos.x;
        m->unk30.y = pos.y;
        m->unk30.z = pos.z;
        return done;
    }
    return true;
}

// 0x801B8720
bool fn_801B8720(RwMatrix* m, const Struct_80007C74* dir, float step) {
    // NON-MATCHING: first draft
    float max = fabsf(step);
    float turn = max;
    float angle = fn_8018D2C8(m->unk20.x, m->unk20.z, dir->x, dir->z);
    if (angle < 0.0f) {
        turn = -max;
    }
    bool done = false;
    float limit = fabsf(angle);
    if (turn < -limit) {
        turn = -limit;
        done = true;
    } else if (turn > limit) {
        done = true;
        turn = limit;
    }
    turn = -turn;
    Struct_80007C74 pos(m->unk30);
    float s = sin(turn);
    float c = cos(turn);
    fn_rotateY(&m->unk0, s, c);
    fn_rotateY(&m->unk10, s, c);
    fn_rotateY(&m->unk20, s, c);
    fn_rotateY(&m->unk30, s, c);
    m->unk30.y = pos.y;
    m->unk30.z = pos.z;
    m->unk30.x = pos.x;
    return done;
}
