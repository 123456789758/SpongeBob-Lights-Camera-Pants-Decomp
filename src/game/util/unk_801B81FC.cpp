// The file name is made up (the original's isn't known).
// Rotation helpers: a spinner that turns a matrix about an axis, getting up to speed over a set
// time, and two functions that turn a matrix a step at a time towards a direction, in space or about
// the Y axis only. The names are made up.
#include "game/util/unk_801B81FC.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "engine/math/unk_80007C74.h"
#include "engine/math/unk_80096AA4.h"
#include <math.h>

// The smaller of the two
static inline float fn_min(const float& a, const float& b) {
    return b < a ? b : a;
}

// Turns v about the Y axis by the angle of sine s and cosine c
static inline void fn_turnY(RwV3d& v, float s, float c) {
    float x = v.x;
    v.x = v.x * c + v.z * s;
    v.z = x * -s + v.z * c;
}

// Turns m about the Y axis
static inline void fn_rotateY(RwMatrixTag* m, float angle) {
    float s = sinf(angle);
    float c = cosf(angle);
    fn_turnY(m->right, s, c);
    fn_turnY(m->up, s, c);
    fn_turnY(m->at, s, c);
    fn_turnY(m->pos, s, c);
}

// 0x801B81FC
Struct_801B81FC::Struct_801B81FC(const Struct_80007C74& axis, float rampTime, float speed)
    : unk0(axis) {
    unk10 = speed;
    unkC = 0.0f;
    unk14 = rampTime;
}

// 0x801B8228
void Struct_801B81FC::fn_801B8228() {
    unkC = 0.0f;
}

// 0x801B8234
void Struct_801B81FC::fn_801B8234(float dt, RwMatrixTag* m, const float* speed) {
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
bool fn_801B82DC(RwMatrixTag* m, Struct_80007C74* from, const Struct_80007C74* to,
                 const Struct_80007C74* axis, float step) {
    fn_normalize(const_cast<Struct_80007C74*>(to));
    fn_normalize(from);
    // Opposite ways: go round by way of the axis
    if (fn_dot(*from, *to) < -0.95f) {
        *const_cast<Struct_80007C74*>(to) = fn_cross(*from, *axis);
    }
    float angle = acosf(fn_clamp(fn_dot(*from, *to), -1.0f, 1.0f));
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
        Struct_80007C74 pos(m->pos);
        fn_800945B8(m, &q);
        m->pos.x = pos.x;
        m->pos.y = pos.y;
        m->pos.z = pos.z;
        return done;
    }
    return true;
}

// The angle about the Y axis from a to b; turn is a step of the given size that way
static inline float fn_angleTo(const Struct_80007C74& a, const Struct_80007C74& b, float step,
                               float& turn) {
    turn = step;
    float angle = fn_8018D2C8(a.x, a.z, b.x, b.z);
    if (angle < 0.0f) {
        turn = -turn;
    }
    return angle;
}

// 0x801B8720
bool fn_801B8720(RwMatrixTag* m, const Struct_80007C74* dir, float step) {
    float turn;
    float angle = fn_angleTo(m->at, *dir, fabsf(step), turn);
    bool done = false;
    if (turn < -fabsf(angle)) {
        turn = -fabsf(angle);
        done = true;
    } else if (turn > fabsf(angle)) {
        done = true;
        turn = fabsf(angle);
    }
    turn = -turn;
    Struct_80007C74 pos(m->pos);
    fn_rotateY(m, turn);
    m->pos.x = pos.x;
    m->pos.y = pos.y;
    m->pos.z = pos.z;
    return done;
}
