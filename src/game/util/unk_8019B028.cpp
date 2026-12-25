// The file name is made up (the original's isn't known).
// Small helpers the game code shares: stepping animations, playing sounds, random flips, range and
// angle tests, and moving or turning points and objects. The names are made up.
// NON-MATCHING: 7 functions
#include "game/util/unk_8019B028.h"
#include "game/util/unk_8019C608.h"
#include "game/players/unk_800BE874.h"
#include "engine/math/unk_80007C74.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_8000C478.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/sound/unk_80047788.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/math/unk_80093884.h"
#include <math.h>

inline Struct_80007C74::Struct_80007C74() {}

extern "C" {
RwMatrix* RwMatrixOptimize(RwMatrix* m, const void* tolerance);
double acos(double x);
}

#pragma explicit_zero_data on
static float lbl_804E5C88 = 0.0f;
static float lbl_804E5C8C = 1.0f;
#pragma explicit_zero_data reset

// How far through its animation a is (0 if it isn't playing one)
static inline float fn_getPhase(Struct_8001C9D4* a)
{
    return a->unk4 != 0 ? a->unk4->fn_phase() : 0.0f;
}

// 0x8019B028
// Steps the animation to its end; true once it's there
bool fn_8019B028(Struct_8001C9D4* a, bool* started, float* phase)
{
    if (*started) {
        if (a->unk4 == 0 || fn_getPhase(a) >= 0.999999f) {
            if (phase != 0) {
                *phase = 1.0f;
            }
            return true;
        }
        if (phase != 0) {
            *phase = fn_getPhase(a);
        }
        a->unkC = 1.0f;
    } else {
        if (phase != 0) {
            *phase = 0.0f;
        }
        a->unkC = 1.0f;
    }
    *started = true;
    return false;
}

// 0x8019B0E4
// v placed between outLo and outHi as it goes from lo to hi
float fn_8019B0E4(float v, float lo, float hi, float outLo, float outHi)
{
    // NON-MATCHING: first draft
    float range = hi - lo;
    if (hi < lo) {
        v = fn_clamp(v, hi, lo);
    } else {
        v = fn_clamp(v, lo, hi);
    }
    return (v - lo) / range * (outHi - outLo) + outLo;
}

// 0x8019B150
// The sound with the given name on o (stopping old if it's another one)
Struct_800477D4* fn_8019B150(Struct_80021F3C* o, Struct_800477D4* old, const char* name)
{
    if (name == 0) {
        return 0;
    }
    if (old != 0) {
        int diff = strcmp(fn_8019D0E4(old).unk0, name);
        if (diff != 0) {
            old->fn_whenDone(0, 0);
            old->fn_80047AB4(0.0f, false);
            old = 0;
        }
    }
    if (old == 0 && o != 0) {
        old = static_cast<Struct_80047DF8*>(o->fn_80022EF4())->fn_80047F68(Struct_8009A2A8(name), false, 0.0f);
    }
    return old;
}

// 0x8019B244
// Moves the animation a by step (to at most limit), and gives where it is then
float fn_8019B244(Struct_8001C9D4* a, float step, float limit)
{
    float phase = fn_getPhase(a);
    float duration = a->unk0 != 0 ? a->unk0->unk8 : 0.0f;
    float t = phase + step / duration;
    limit = limit < t ? limit : t;
    if (a->unk4 != 0) {
        a->unk4->unk20 = limit * a->unk4->unk8->unk8;
    }
    a->unk14 |= 0x200;
    if (a->unk4 != 0) {
        a->unk4->unk14 |= 0x200;
    }
    return limit;
}

// 0x8019B2DC
// Plays a on e at once, from phase on
void fn_8019B2DC(Struct_8001CAB8* c, Struct_8001C9D4* a, Struct_8001DA18* e, float phase)
{
    c->fn_8001CE00(e);
    c->fn_8001D09C(0.0f);
    if (phase > 0.0f) {
        a->unkC = 1.0f;
    }
    c->fn_8001CE54();
    if (phase != 0.0f) {
        if (a->unk4 != 0) {
            a->unk4->fn_setPhase(phase);
        }
        e->fn_vt2C(0.01f);
    }
}

// 0x8019B3A8
// Where o's frame is
Struct_80007C74 fn_8019B3A8(Struct_80021F3C* o)
{
    const RwV3d& p = RwFrameGetLTM(o->unk6C)->unk30;
    return Struct_80007C74(p.x, p.y, p.z);
}

// 0x8019B3F0
// Where the movement part aims at (from the object's place when flag 1 is set)
Struct_80007C74 fn_8019B3F0(Struct_80031DC8* m)
{
    if (m->fn_vt70(1)) {
        Struct_80007C74 pos(static_cast<Struct_80021F3C*>(m->Struct_80023F8C::unk4)->unk6C->unk10.unk30);
        return pos + *static_cast<Struct_800331EC*>(m)->fn_vt80();
    }
    return *static_cast<Struct_800331EC*>(m)->fn_vt80();
}

// 0x8019B4F0
// The squared distance from pos to h's object
float fn_8019B4F0(const Struct_80026CAC* h, const Struct_80007C74* pos)
{
    const RwV3d& p = fn_getObject(*h)->unk6C->unk10.unk30;
    return (reinterpret_cast<const Struct_80007C74&>(p) - *pos).fn_lengthSq();
}

// 0x8019B578
// The squared flat distance from pos to h's object
float fn_8019B578(const Struct_80026CAC* h, const Struct_80007C74* pos)
{
    // NON-MATCHING: first draft
    const RwV3d& p = fn_getObject(*h)->unk6C->unk10.unk30;
    float dx = p.x - pos->x;
    float dz = p.z - pos->z;
    return dx * dx + dz * dz;
}

// 0x8019B5D4
// The radius of o (from its collision object)
float fn_8019B5D4(Struct_80021F3C* o)
{
    return fn_8019B5FC(o->unk2C->unk14);
}

// 0x8019B5FC
// The radius of the collision object c
float fn_8019B5FC(Struct_80009DAC* c)
{
    switch (c->unk48) {
    case 1:
        return sqrtf(2.0f * (c->unk3C.x * c->unk3C.x));
    case 0:
        return c->unk3C.x;
    }
    return 0.0f;
}

// 0x8019B71C
// Whether the random flip of fn_8019B770 happened
bool fn_8019B71C(float x, float y)
{
    return !fn_8019B770(true, x, y);
}

// 0x8019B74C
// A random flip of true
bool fn_8019B74C(float x, float y)
{
    return fn_8019B770(true, x, y);
}

// 0x8019B770
// Flips b if a random number from 0 to 1 is over the larger of x and y
bool fn_8019B770(bool b, float x, float y)
{
    if (b) {
        float r = fn_randRange(0.0f, 1.0f);
        if (r > (y > x ? y : x)) {
            return !b;
        }
    }
    return b;
}

// 0x8019B82C
// Whether p is ahead of pos along dir, within range and no further than width to the side
bool fn_8019B82C(const Struct_80007C74* pos, const Struct_80007C74* dir, const Struct_80007C74* p,
                 float range, float width)
{
    // NON-MATCHING: first draft
    Struct_80007C74 d = *p - *pos;
    if (fn_dot(d, *dir) >= 0.0f) {
        if (sqrtf(d.fn_lengthSq()) <= range) {
            Struct_80007C74 side(-dir->z, 0.0f, dir->x);
            fn_normalize(side);
            Struct_8000DCDC plane(side, *pos);
            if (fabsf(plane.fn_distance(*p)) <= width) {
                return true;
            }
        }
    }
    return false;
}

// 0x8019BAF8
// The angle between a and b
float fn_8019BAF8(const Struct_80007C74* a, const Struct_80007C74* b)
{
    // NON-MATCHING: first draft
    float c = fn_dot(*a, *b);
    float la = sqrtf(a->fn_lengthSq());
    c = c / la / sqrtf(b->fn_lengthSq());
    return acos(fn_clamp(c, lbl_804E5C88, lbl_804E5C8C));
}

// p placed by m
static inline Struct_80007C74 fn_transformPoint(const RwMatrix* m, const Struct_80007C74& p)
{
    float x = m->unk0.x * p.x + m->unk10.x * p.y + m->unk20.x * p.z + m->unk30.x;
    float y = m->unk0.y * p.x + m->unk10.y * p.y + m->unk20.y * p.z + m->unk30.y;
    float z = m->unk0.z * p.x + m->unk10.z * p.y + m->unk20.z * p.z + m->unk30.z;
    return Struct_80007C74(x, y, z);
}

// 0x8019BD48
// Turns v by m
void fn_8019BD48(const RwMatrix* m, Struct_80007C74* v)
{
    // NON-MATCHING: first draft
    *v = fn_transformPoint(m, *v);
    *v -= fn_transformPoint(m, Struct_80007C74(0.0f, 0.0f, 0.0f));
}

// Whether a and b differ
static inline bool fn_differ(const Struct_80007C74& a, const Struct_80007C74& b)
{
    return a.x != b.x || a.y != b.y || a.z != b.z;
}

// 0x8019BE64
// Moves pos towards target, by at most step
void fn_8019BE64(Struct_80007C74* pos, const Struct_80007C74* target, float step)
{
    // NON-MATCHING: first draft
    if (fn_differ(*pos, *target)) {
        Struct_80007C74 d = *target - *pos;
        if (sqrtf(d.fn_lengthSq()) <= step) {
            *pos = *target;
        } else {
            fn_normalize(d);
            *pos += d * step;
        }
    }
}

// 0x8019C114
// Makes o look along at, with up as its up
void fn_8019C114(Struct_80021F3C* o, Struct_80007C74 at, Struct_80007C74 up)
{
    Struct_80031DC8_Matrix m = *(const Struct_80031DC8_Matrix*)&o->unk6C->unk10;
    fn_8019C238((Struct_80007BC8*)&m, at, up);
    RwMatrixOptimize(&m, 0);
    m.unkC &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
}

// 0x8019C238
// Turns m to look along at, with up as its up, keeping its place and scale
void fn_8019C238(Struct_80007BC8* m, Struct_80007C74 at, Struct_80007C74 up)
{
    // NON-MATCHING: first draft
    fn_normalize(at);
    fn_normalize(up);
    Struct_80007C74 pos(m->unk30.x, m->unk30.y, m->unk30.z);
    Struct_80007C74 scale;
    fn_80094F10((const RwMatrix*)m, &scale);
    Struct_80007C74 target = pos + at;
    fn_800941A4(m, &pos, &target, &up);
    m->unk0.x *= scale.x;
    m->unk0.y *= scale.x;
    m->unk0.z *= scale.x;
    m->unk10.x *= scale.y;
    m->unk10.y *= scale.y;
    m->unk10.z *= scale.y;
    m->unk20.x *= scale.z;
    m->unk20.y *= scale.z;
    m->unk20.z *= scale.z;
    m->unk30.x = pos.x;
    m->unk30.y = pos.y;
    m->unk30.z = pos.z;
}
