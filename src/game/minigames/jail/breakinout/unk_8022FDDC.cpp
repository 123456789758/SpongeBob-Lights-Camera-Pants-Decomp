// Breakin' Out: The mode part of the watch light: a light on the ground that wanders about the
// yard, bouncing off its walls, until it finds a player; it then follows them and charges up, and
// sends the police claw after them. It also places the light's shadows on the walls, its beam and
// its point light, and has its script functions. The file name and the names in it are made up.
// NON-MATCHING: 15 functions

#include "game/system/unk_800CB2A0.h"
#include "game/minigames/jail/breakinout/unk_8022FDDC.h"
#include "game/minigames/jail/breakinout/unk_802267DC.h"
#include "game/effects/unk_800A6FC4.h"
#include "game/system/unk_800DA790.h"
#include "game/util/unk_8019B028.h"
#include "game/util/unk_8019C608.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_801AB774.h"
#include "game/minigames/jail/breakinout/unk_802256E0.h"
#include "game/minigames/jail/breakinout/unk_80225C48.h"
#include "game/minigames/jail/breakinout/unk_802263E0.h"
#include "game/minigames/jail/breakinout/unk_80226574.h"
#include "game/minigames/jail/breakinout/unk_802350B4.h"
#include "game/minigames/jail/breakinout/unk_802384A8.h"
#include "game/minigames/jail/breakinout/unk_8024256C.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/objects/unk_80027490.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_8003CA18.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/objects/parts/unk_80042FC0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/world/unk_8006E550.h"
#include "engine/math/unk_80093884.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_8009D3A8.h"
#include "game/util/unk_8018CA60.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800FCFA0.h"
#include "gmVector3Lib.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"

extern "C" {
RwMatrix* RwMatrixOptimize(RwMatrix* m, const void* tolerance);
}

float fn_8022FDDC(const Struct_80026CAC* h, const RwMatrix* m);
bool fn_802307A4(Struct_80007C74* v, float a, float dt);
bool fn_80232858(const Struct_80007C74* pos, const Struct_80007C74* dir,
                 const Struct_8000DCDC* plane, Struct_80007C74* out0, Struct_80007C74* out1,
                 int mode, float angle);
bool fn_802341EC(const Struct_80026CAC* h, void* light);
bool fn_80234294(const Struct_80026CAC* h, void* light);
int fn_802343C0(gmThread* a_thread);
int fn_802345F4(gmThread* a_thread);
int fn_80234734(gmThread* a_thread);
template <class T>
Struct_80026CAC fn_80234A1C(const Struct_80009A94<T>& v, const RwMatrix* m,
                            float (*score)(const Struct_80026CAC*, const RwMatrix*),
                            bool (*better)(const float*, const float*),
                            bool (*filter)(const Struct_80026CAC*, void*), void* data, float* out);

inline Struct_80007C74::Struct_80007C74() {}

static float lbl_804E5F78 = 1.0f;
#pragma explicit_zero_data on
static float lbl_804E5F7C = 0.0f;
static float lbl_804E5F80 = 1.0f;
static float lbl_804E5F84 = 0.0f;
static float lbl_804E5F88 = 0.0f;
static float lbl_804E5F8C = 1.0f;
static float lbl_804E5F90 = 0.0f;
static float lbl_804E5F94 = 1.0f;
#pragma explicit_zero_data reset

// The same, by value
static inline float fn_minf(float a, float b) {
    // NON-MATCHING: first draft
    if (a < b) {
        return a;
    }
    return b;
}
static inline float fn_maxf(float a, float b) {
    // NON-MATCHING: first draft
    return a > b ? a : b;
}

static inline Struct_80007C74 fn_normalized(const Struct_80007C74& v) {
    // NON-MATCHING: first draft
    float len = fn_length(v);
    if (len == 0.0f) {
        return Struct_80007C74(0.0f, 0.0f, 0.0f);
    }
    return v * (1.0f / len);
}

static inline void fn_normalize(Struct_80007C74& v) {
    // NON-MATCHING: first draft
    float len = fn_length(v);
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v *= 1.0f / len;
    }
}

// Where o is
static inline Struct_80007C74 fn_positionOf(const Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    return Struct_80007C74(o->fn_matrix().unk30);
}

// How big o is drawn along each of its axes
static inline Struct_80007C74 fn_scaleOf(const Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    Struct_80007C74 scale;
    fn_80094F10(&o->fn_matrix(), &scale);
    return scale;
}

// The distance from a to b, leaving out the depth
static inline float fn_distanceXY(const Struct_80007C74& a, const Struct_80007C74& b) {
    // NON-MATCHING: first draft
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return sqrtf(Struct_80007C74(dx, dy, 0.0f).fn_lengthSq());
}

// 0x80234C2C
// Calls one of the functions of o's script with obj's script object
inline void fn_80234C2C(const Struct_80021F3C* o, const char* name, Struct_80021F3C* obj) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(obj->unk24)->fn_8004724C());
        gmCallScript::End();
    }
}

// Moves p along v by s
static inline void fn_addScaled(Struct_80007C74& p, const Struct_80007C74& v, float s) {
    // NON-MATCHING: first draft
    p.x += v.x * s;
    p.y += v.y * s;
    p.z += v.z * s;
}

// Which side of a plane p is: in front (1), behind (2) or within eps of it (0)
static inline int fn_side(const Struct_8000DCDC& plane, const Struct_80007C74& p,
                          float eps) {
    // NON-MATCHING: first draft
    float d = plane.fn_distance(p);
    return d > eps ? 1 : (d < -eps ? 2 : 0);
}

// How far along dir the ray from pos meets the plane, put in t (false if it doesn't)
static inline bool fn_rayTime(const Struct_8000DCDC& plane, const Struct_80007C74& pos,
                              const Struct_80007C74& dir, float* t) {
    // NON-MATCHING: first draft
    float denom = fn_dot(plane.unk0, dir);
    if (fabsf(denom) < 0.000001f) {
        return false;
    }
    *t = -((fn_dot(plane.unk0, pos) - plane.unkC) / denom);
    return true;
}

// The same, and where it does, put in out
static inline bool fn_rayHit(const Struct_8000DCDC& plane, const Struct_80007C74& pos,
                             const Struct_80007C74& dir, float* t, Struct_80007C74* out) {
    // NON-MATCHING: first draft
    if (fn_rayTime(plane, pos, dir, t)) {
        out->x = dir.x * *t + pos.x;
        out->y = dir.y * *t + pos.y;
        out->z = dir.z * *t + pos.z;
        return true;
    }
    return false;
}

// Scales m's axes
static inline void fn_scaleMatrix(RwMatrix* m, float x, float y, float z) {
    // NON-MATCHING: first draft
    m->unk0.x *= x;
    m->unk0.y *= x;
    m->unk0.z *= x;
    m->unk10.x *= y;
    m->unk10.y *= y;
    m->unk10.z *= y;
    m->unk20.x *= z;
    m->unk20.y *= z;
    m->unk20.z *= z;
}

// Cleans m up and sets o's frame to it
static inline void fn_setMatrix(Struct_80021F3C* o, RwMatrix* m) {
    // NON-MATCHING: first draft
    RwMatrixOptimize(m, 0);
    m->unkC &= ~0x20000;
    RwFrameTransform(o->unk6C, m, 0);
}

// Whether (x, z) is within the light on the ground, its half sizes grown by r
static inline bool fn_overLight(const Struct_80026CAC& light, float x, float z, float r) {
    // NON-MATCHING: first draft
    const RwMatrix& m = fn_getObject(light)->fn_matrix();
    float lightX = m.unk30.x;
    float lightZ = m.unk30.z;
    Struct_80007C74 scale;
    fn_80094F10(&m, &scale);
    float dx = (x - lightX) / (scale.x + r);
    float dz = (z - lightZ) / (scale.z + r);
    return dx * dx + dz * dz <= 1.0f;
}

// Whether o is within it
static inline bool fn_isInLight(const Struct_80026CAC& light, const Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    const Struct_80009DAC* col = o->unk2C->unk14;
    float x = col->unk30.x;
    float z = col->unk30.z;
    float r = col->unk3C.x;
    return fn_overLight(light, x, z, r);
}

// Whether the light is over o, a player it can be over
static inline bool fn_isLit(Struct_8023009C* light, Struct_802263E0* o) {
    // NON-MATCHING: first draft
    bool lit = o->fn_80226554()->fn_80238C94(light);
    if (lit) {
        lit = fn_isInLight(light->unk40, o);
    }
    return lit;
}

// Whether the light can be over the player o
static inline bool fn_isOver(Struct_802263E0* o, Struct_8023009C* light) {
    // NON-MATCHING: first draft
    if (o != 0 && o->fn_80226554() != 0) {
        return o->fn_80226554()->fn_80238C94(light);
    }
    return false;
}

// Where h is in the light's list of lost players (-1 if it isn't)
static inline unsigned int fn_findTimer(const Struct_80009A94<Struct_8023009C_Timer>& v,
                                        const Struct_80026CAC& h) {
    // NON-MATCHING: first draft
    if (v.unk4 == 0) {
        return -1;
    }
    unsigned int i = v.unk4 - 1;
    do {
        if (v.unk0[i].unk0 == h) {
            return i;
        }
    } while (i-- != 0);
    return -1;
}

// Takes h out of the list (false if it isn't in it)
static inline bool fn_removeTimer(Struct_80009A94<Struct_8023009C_Timer>& v,
                                  const Struct_80026CAC& h) {
    // NON-MATCHING: first draft
    unsigned int i = fn_findTimer(v, h);
    if (i != -1) {
        v.fn_eraseOrdered(i);
        return true;
    }
    return false;
}

static inline const Struct_80026CAC& fn_handleOf(const Struct_80026CAC& h) {
    // NON-MATCHING: first draft
    return h;
}
static inline const Struct_80026CAC& fn_handleOf(const Struct_8023009C_Timer& t) {
    // NON-MATCHING: first draft
    return t.unk0;
}

// The arena, looked up by its name the first time (null if there's none)
static inline Struct_80225C48* fn_findArena(Struct_8023009C* light) {
    // NON-MATCHING: first draft
    if (light->unkB8.unk0 == 0) {
        Struct_80021F3C* o = lbl_804E67C8->fn_8005E4E0(light->unkBC.unk5C);
        if (o != 0) {
            light->unkB8 = o->unk58;
        } else {
            return 0;
        }
    }
    return fn_deref<Struct_80225C48>(light->unkB8);
}

// The light of the script thread's object (null if it isn't one)
static inline Struct_8023009C* fn_lightOf(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks());
    if (o != 0 && o->fn_vt44() == 0x74) {
        return static_cast<Struct_8023009C*>(o->unk34);
    }
    return 0;
}

// 0x8022FDDC
// How far h's object is from m's position, measured in m's scale (the square of it)
float fn_8022FDDC(const Struct_80026CAC* h, const RwMatrix* m) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_getObject(*h);
    if (o == 0) {
        return 3.4028235e38f;
    }
    Struct_80007C74 pos = fn_8019B3A8(o);
    Struct_80007C74 center = m->unk30;
    Struct_80007C74 scale;
    fn_80094F10(m, &scale);
    float x = (pos.x - center.x) / scale.x;
    float z = (pos.z - center.z) / scale.z;
    return x * x + z * z;
}

// 0x8022FECC
Struct_8023009C::Struct_8023009C() : Struct_8002CE84(0, 4, 0) {
    unkA4 = false;
    unk90 = 0.0f;
    unk50 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk44 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unkA6 = false;
    unk7C = 1.0f;
    unk80 = 1.0f;
    unk78 = 0.0f;
    unk98 = -1.0f;
    unk88 = 0.0f;
    unk8C = 0.0f;
    unk94 = 0.0f;
    unk84 = 0.0f;
    unkA5 = false;
    unk68 = Struct_80007C74(0.0f, -1.0f, 0.0f);
    unk74 = 0.1f;
    unk5C = Struct_80007C74(1.0f, 1.0f, 1.0f);
    unk9C.unk0 = 0;
    unk11C.unk0 = 0;
    unk120.unk0 = 0;
    unk124.unk0 = 0;
}

// 0x80230000
Struct_8023009C::~Struct_8023009C() {
}

// 0x8023009C
Struct_8023009C* fn_8023009C(Struct_80021F3C* o, Struct_80230120_Data* data) {
    Struct_8023009C* light = (Struct_8023009C*)fn_800959F4(sizeof(Struct_8023009C), 0);
    new (light) Struct_8023009C;
    light->fn_vt10(o);
    light->fn_80230120(data);
    fn_80234824(lbl_804E6770);
    return light;
}

// 0x80230120
void Struct_8023009C::fn_80230120(Struct_80230120_Data* data) {
    unkBC = data->unk78;
}

// 0x802301E4
float fn_802301E4(Struct_80009DAC* c) {
    return c->unk3C.x;
}

// 0x802301EC
float Struct_8023009C::fn_802301EC() {
    Struct_80021F3C* o = fn_getObject(unk40);
    Struct_80007C74 scale;
    fn_80094F10(&o->unk6C->unk10, &scale);
    return 0.5f * (scale.x + scale.z);
}

// 0x80230260
void fn_80230260(Struct_80007C74* vel, const Struct_80007C74* pos, const Struct_80007C74* goal,
                 float a, float b, float c, float dt) {
    // NON-MATCHING: first draft
    Struct_80007C74 diff(goal->x - pos->x, 0.0f, goal->z - pos->z);
    if (!fn_isZero(diff)) {
        float len = fn_length(diff);
        float k = fn_minf(3.0f * len, lbl_804E5F78);
        Struct_80007C74 dir = fn_normalized(diff);
        *vel += dir * a * dt * k;
        if (fn_length(*vel) > c) {
            fn_normalize(*vel);
            *vel *= c;
        }
    }
    fn_802307A4(vel, b, dt);
}

// 0x802307A4
// Slows v down by a over dt (true once it has stopped)
bool fn_802307A4(Struct_80007C74* v, float a, float dt) {
    Struct_80007C74 back(-v->x, 0.0f, -v->z);
    if (fn_isZero(back)) {
        return true;
    }
    fn_normalize(back);
    back *= a * dt;
    float len = fn_length(back);
    if (len >= fn_length(*v)) {
        *v = Struct_80007C74(0.0f, 0.0f, 0.0f);
        return true;
    }
    *v += back;
    return false;
}

// 0x80230B44
void Struct_8023009C::fn_80230B44(float dt) {
    // NON-MATCHING: first draft
    if (lbl_804E67C8 == 0) {
        return;
    }
    Struct_80021F3C* light = fn_getObject(unk40);
    Struct_80026CAC h = fn_80234A1C(
        static_cast<Struct_800CB2A0*>(lbl_804E67C8)->unk18C, &light->unk6C->unk10,
        fn_8022FDDC, fn_801B2214, fn_80234294, this, 0);
    Struct_80021F3C* found = fn_getObject(h);
    if (found != 0) {
        Struct_80009DAC* col = found->unk2C->unk14;
        float r = col->unk3C.x * 0.3f;
        float x = col->unk30.x;
        float z = col->unk30.z;
        if (fn_overLight(unk40, x, z, r)) {
            if (unk9C.unk0 != 0) {
                unkA8.fn_80009A94(Struct_8023009C_Timer(unk9C, 0.0f));
            }
            fn_80232C9C(found);
        }
    }

    for (unsigned int i = 0; i < unkA8.unk4;) {
        Struct_8023009C_Timer& timer = unkA8[i];
        bool inside = false;
        Struct_802263E0* o = fn_deref<Struct_802263E0>(timer.unk0);
        if (o != 0) {
            if (fn_isLit(this, o)) {
                inside = true;
            }
        }
        bool keep = true;
        if (inside) {
            timer.unk4 = 0.0f;
        } else {
            timer.unk4 += dt;
            if (timer.unk4 > 0.5f) {
                keep = false;
            }
        }
        if (keep) {
            i++;
        } else {
            unkA8.fn_removeAt(i);
        }
    }

    unk90 += dt;
    if (unk9C.unk0 != 0 && unk90 > 0.2f) {
        unk90 = 0.0f;
        Struct_802263E0* o = fn_deref<Struct_802263E0>(unk9C);
        if (o->fn_80226554()->fn_8023970C()) {
            fn_80232E10(o);
        }
    }
}

// 0x80230FDC
void Struct_8023009C::fn_80230FDC(float dt) {
    // NON-MATCHING: first draft
    if (unk9C.unk0 == 0) {
        return;
    }
    Struct_802263E0* target = fn_deref<Struct_802263E0>(unk9C);
    if (!fn_isLit(this, target)) {
        if (unkA8.unk4 != 0) {
            Struct_80021F3C* light = unk40.fn_get();
            Struct_80026CAC h = fn_80234A1C(unkA8, &light->unk6C->unk10, fn_8022FDDC, fn_801B2214,
                                            fn_802341EC, this, 0);
            if (h.unk0 != 0) {
                if (fn_removeTimer(unkA8, h)) {
                    fn_80232C9C(h.fn_get());
                    return;
                }
            }
        }
        unk84 += dt;
        if (unk84 > 0.5f) {
            fn_80232C9C(0);
        }
    } else {
        unk84 = 0.0f;
        unk8C += dt * (target->fn_80226554()->fn_80239BF0() * 0.4f + 0.8f);
        float accel = unkBC.unk34;
        float speed = accel + fn_80232C58();
        Struct_80007C74 goal = target->unk6C->unk10.unk30;
        Struct_80007C74 pos = fn_802341C8();
        fn_80230260(&unk44, &pos, &goal, speed, accel, unkBC.unk3C, dt);
    }

    Struct_802256E0* claw = fn_deref<Struct_802256E0>(unkA0);
    if (claw != 0) {
        bool lost = unk9C.unk0 == 0 || unk84 > 0.0f;
        static_cast<Struct_802267DC*>(claw->fn_8022584C())->unk80 = lost;
    }
}

// 0x80231424
void Struct_8023009C::fn_80231424(float dt) {
    if (unk9C.unk0 != 0) {
        return;
    }
    if (unkA6) {
        if (fn_80232C34(unkBC.unk34, dt)) {
            unk88 = 0.3f;
            unkA6 = false;
        }
    } else if (unk88 <= 0.0f) {
        unk44 += unk50 * unkBC.unk34 * dt;
        if (fn_length(unk44) > unkBC.unk38) {
            fn_normalize(unk44);
            unk44 *= unkBC.unk38;
        }
    }
}

// 0x80231760
void Struct_8023009C::fn_80231760(float dt) {
    Struct_80021F3C* o = fn_deref<Struct_80021F3C>(unk11C);
    float r = 2.0f * unk80;
    Struct_80043244* effect = static_cast<Struct_80043244*>(o->unk38);
    Struct_80007C74 from = fn_positionOf(o);
    Struct_80007C74 pos = fn_802341C8();
    float len = fn_distanceXY(from, pos);
    float width = 40.0f;
    float w = 1.1f * (r * len / from.y);
    if (w < width) {
        width = w;
    }
    effect->fn_80043FD0(width, 0.001f);
}

// 0x80231958
void Struct_8023009C::fn_80231958(float dt) {
    // NON-MATCHING: first draft
    Struct_8003D0B4* mover = static_cast<Struct_8003D0B4*>(fn_owner()->unk28);
    if (!fn_isZero(unk44)) {
        Struct_80007C74 pos = fn_802341C8();
        Struct_80007C74 scale = fn_scaleOf(fn_getObject(unk40));
        float r = 0.2f * (scale.x + scale.z);
        for (unsigned int i = 0; i < unk28.unk4; i++) {
            const Struct_8023009C_Wall& w = unk28.unk0[i];
            if (fn_side(w.unk18, pos, r) != 1) {
                float f = fn_dot(w.unk18.unk0, unk44);
                if (f < 0.0f) {
                    unk44 -= w.unk18.unk0 * (f - 0.000001f);
                    if (unk9C.unk0 == 0) {
                        fn_80233D60();
                    }
                }
            }
        }
        mover->fn_vt90(0.0f, &unk44);
        mover->fn_vt54(1);
    } else {
        mover->fn_vt90(0.0f, &lbl_804C0F60);
    }
}

// 0x80231BD8
void Struct_8023009C::fn_80231BD8(float dt) {
    // NON-MATCHING: first draft
    float charge;
    if (unk8C > 0.0f) {
        charge = fn_minf(unk98 + dt, unkBC.unk24);
    } else {
        charge = fn_maxf(unk98 - dt, lbl_804E5F84);
    }
    if (unk9C.unk0 != 0) {
        Struct_802263E0* o = fn_deref<Struct_802263E0>(unk9C);
        if (o->fn_80226554()->fn_80239CF8() > unkBC.unk24) {
            charge = 0.01f + unkBC.unk24;
        }
    }
    if (charge == unk98) {
        return;
    }
    unk98 = charge;
    if (unk98 > unkBC.unk24) {
        RwRGBA color = fn_8019C75C(&unkBC.unk18, 0xff);
        fn_80231DB0(true, &color);
    } else {
        float t = fn_clamp(unk98 / unkBC.unk24, lbl_804E5F88, lbl_804E5F8C);
        Struct_80007C74 c = unkBC.unk0 + (unkBC.unkC - unkBC.unk0) * t;
        RwRGBA color = fn_8019C75C(&c, 0xff);
        fn_80231DB0(true, &color);
    }
}

// 0x80231DB0
void Struct_8023009C::fn_80231DB0(bool on, const RwRGBA* color) {
    Struct_80021F3C* o = fn_deref<Struct_80021F3C>(unk11C);
    Struct_800A76D8* beam =
        static_cast<Struct_800A76D8*>(static_cast<Struct_80043244*>(o->unk38)->unk40);
    beam->fn_800A7730(color, color, &beam->unk88);
    Struct_80021F3C* light = fn_getObject(unk40);
    RwRGBA rgba = *color;
    light->unk38->fn_vt4C(on, reinterpret_cast<const unsigned char*>(&rgba));
    for (unsigned int i = 0; i < 2; i++) {
        fn_getObject(unk38[i])->unk38->fn_vt4C(on, reinterpret_cast<const unsigned char*>(&rgba));
    }
}

// 0x80231F18
void Struct_8023009C::fn_80231F18(const Struct_80007C74* pos, const Struct_80007C74* scale) {
    // NON-MATCHING: first draft
    float r = fn_maxf(scale->x, scale->z);
    float range = (0.1f + r) * (0.1f + r);
    Struct_8023009C_Wall* nearest[2] = {0, 0};
    Struct_80021F3C* light = fn_getObject(unk40);
    Struct_80007C74 p = light->unk6C->unk10.unk30;
    Struct_80007C74 d = p - *pos;
    for (unsigned int i = 0; i < unk28.unk4; i++) {
        Struct_8023009C_Wall* w = &unk28[i];
        w->unk28 = fn_80232B9C(w, &p);
        if (w->unk28 > range || fn_dot(w->unk18.unk0, d) > 0.0f) {
            continue;
        }
        Struct_8023009C_Wall* next = w;
        if (nearest[0] == 0 || w->unk28 < nearest[0]->unk28) {
            Struct_8023009C_Wall* old = nearest[0];
            nearest[0] = next;
            next = old;
        }
        if (next != 0 && (nearest[1] == 0 || next->unk28 < nearest[1]->unk28)) {
            nearest[1] = next;
        }
    }

    for (unsigned int i = 0; i < 2; i++) {
        Struct_80021F3C* shadow = fn_getObject(unk38[i]);
        Struct_8023009C_Wall* w = nearest[i];
        if (w == 0) {
            shadow->unk38->fn_80023FD4(false);
        } else {
            Struct_80031DC8_Matrix m = shadow->unk6C->unk10;
            const Struct_80007C74& target = lbl_804C0F60 + Struct_80007C74(0.0f, -1.0f, 0.0f);
            fn_800941A4(reinterpret_cast<Struct_80007BC8*>(&m), &lbl_804C0F60, &target,
                        &w->unk18.unk0);
            fn_setMatrix(shadow, &m);
            if (!fn_802322A4(shadow, &w->unk18, pos)) {
                shadow->unk38->fn_80023FD4(false);
            } else {
                shadow->unk38->fn_80023FD4(true);
            }
        }
    }
}

// 0x802322A4
// Stretches the shadow o over the part of a wall that the light falls on (false if none does)
bool Struct_8023009C::fn_802322A4(Struct_80021F3C* o, const Struct_8000DCDC* plane,
                                  const Struct_80007C74* pos) {
    // NON-MATCHING: first draft
    Struct_80021F3C* light = fn_getObject(unk40);
    Struct_80007C74 lightPos = light->unk6C->unk10.unk30;
    Struct_80007C74 scale;
    fn_80094F10(&light->unk6C->unk10, &scale);
    bool flat = false;
    float angle = unk80 * unk74;
    Struct_80007C74 from = *pos;
    Struct_80007C74 dir = unk68;
    float width = 1.0f;
    float depth = 1.0f;
    Struct_80031DC8_Matrix m = o->unk6C->unk10;
    Struct_80007C74 c(m.unk30);
    if (fabsf(plane->unk0.x) > 0.5f) {
        dir.z = 0.0f;
        width = scale.z;
        from.z = lightPos.z;
        fn_addScaled(c, plane->unk0, -(fn_dot(plane->unk0, c) - plane->unkC));
        c.z = lightPos.z;
    } else if (fabsf(plane->unk0.z) > 0.5f) {
        dir.x = 0.0f;
        width = scale.x;
        from.x = lightPos.x;
        fn_addScaled(c, plane->unk0, -(fn_dot(plane->unk0, c) - plane->unkC));
        c.x = lightPos.x;
    } else {
        flat = true;
        fn_addScaled(c, plane->unk0, -(fn_dot(plane->unk0, c) - plane->unkC));
    }

    Struct_80007C74 h0;
    Struct_80007C74 h1;
    if (!fn_80232858(&from, &dir, plane, &h0, &h1, 1, angle)) {
        return false;
    }
    if (flat) {
        width = 20.0f;
        width = fn_minf(width, 0.5f * fabsf(h0.x - h1.x));
        c.x = 0.5f * (h0.x + h1.x);
    } else if (fabsf(plane->unk0.x) > 0.5f) {
        float h = fn_maxf(h0.y, h1.y);
        float d = 0.5f * (2.0f * scale.x) - fn_dot(plane->unk0, lightPos - c);
        if (d < 0.0f || h < 0.0f) {
            return false;
        }
        depth = scale.x * h / d;
        c.y = h - depth;
    }

    if (!fn_80232858(&from, &dir, plane, &h0, &h1, 0, angle)) {
        return false;
    }
    if (flat) {
        depth = 20.0f;
        depth = fn_minf(depth, 0.5f * fabsf(h0.z - h1.z));
        c.z = 0.5f * (h0.z + h1.z);
    } else if (fabsf(plane->unk0.x) < 0.5f) {
        float h = fn_maxf(h0.y, h1.y);
        float d = 0.5f * (2.0f * scale.z) - fn_dot(plane->unk0, lightPos - c);
        if (d < 0.0f || h < 0.0f) {
            return false;
        }
        depth = scale.z * h / d;
        c.y = h - depth;
    }

    m.unk30.x = c.x;
    m.unk30.y = c.y;
    m.unk30.z = c.z;
    fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&m), 0);
    fn_scaleMatrix(&m, width, 1.0f, depth);
    fn_setMatrix(o, &m);
    return true;
}

// 0x80232858
// Where the two rays at angle either side of dir meet the plane (turning about one of two axes,
// by mode); false if neither does
bool fn_80232858(const Struct_80007C74* pos, const Struct_80007C74* dir,
                 const Struct_8000DCDC* plane, Struct_80007C74* out0, Struct_80007C74* out1,
                 int mode, float angle) {
    // NON-MATCHING: first draft
    Struct_80007C74 ray0;
    Struct_80007C74 ray1;
    switch (mode) {
    case 0: {
        Struct_80007C74 a;
        fn_8018D39C(&a, dir, angle);
        ray0 = a;
        Struct_80007C74 b;
        fn_8018D39C(&b, dir, -angle);
        ray1 = b;
        break;
    }
    case 1: {
        Struct_80007C74 a;
        fn_8018D4C4(&a, dir, angle);
        ray0 = a;
        Struct_80007C74 b;
        fn_8018D4C4(&b, dir, -angle);
        ray1 = b;
        break;
    }
    }

    float t;
    if (!fn_rayHit(*plane, *pos, ray0, &t, out0) || t < 0.0f) {
        *out0 = Struct_80007C74(0.0f, -3.4028235e38f, 0.0f);
    }
    if (!fn_rayHit(*plane, *pos, ray1, &t, out1) || t < 0.0f) {
        *out1 = Struct_80007C74(0.0f, -3.4028235e38f, 0.0f);
    }

    if (out0->y == -3.4028235e38f && out1->y == -3.4028235e38f) {
        return false;
    }
    if (out0->y == -3.4028235e38f) {
        *out0 = *out1;
        out0->y = -10.0f;
    } else if (out1->y == -3.4028235e38f) {
        *out1 = *out0;
        out1->y = -10.0f;
    }
    out0->y = fn_maxf(-10.0f, out0->y);
    out1->y = fn_maxf(-10.0f, out1->y);
    return true;
}

// 0x80232B9C
float Struct_8023009C::fn_80232B9C(const Struct_8023009C_Wall* w, const Struct_80007C74* p) {
    if (fn_side(w->unk18, *p, 0.000001f) == 2) {
        return 0.0f;
    }
    return fn_8018CB80(w->unk0.x, w->unk0.z, w->unkC.x, w->unkC.z, p->x, p->z);
}

// 0x80232C34
bool Struct_8023009C::fn_80232C34(float a, float dt) {
    return fn_802307A4(&unk44, a, dt);
}

// 0x80232C58
float Struct_8023009C::fn_80232C58() {
    float t = fn_clamp(unk8C / unkBC.unk30, lbl_804E5F90, lbl_804E5F94);
    return t * (unkBC.unk2C - unkBC.unk28) + unkBC.unk28;
}

// 0x80232C9C
void Struct_8023009C::fn_80232C9C(Struct_80021F3C* o) {
    if (o != 0 && unk9C == o) {
        return;
    }
    if (unk9C.unk0 != 0) {
        fn_deref<Struct_802263E0>(unk9C)->fn_80226554()->fn_80239864(this, false);
    }
    if (o != 0) {
        unk84 = 0.0f;
        unk9C = o->unk58;
        static_cast<Struct_802263E0*>(o)->fn_80226554()->fn_80239864(this, true);
        fn_80232E10(o);
        fn_80234C2C(fn_owner(), "OnTargetAcquired", o);
    } else {
        unk8C = 0.0f;
        Struct_802256E0* claw = fn_deref<Struct_802256E0>(unkA0);
        if (claw != 0) {
            static_cast<Struct_802267DC*>(claw->fn_8022584C())->fn_802273DC();
        }
        unk9C.unk0 = 0;
        fn_800DA790(fn_owner(), "OnTargetLost");
    }
}

// 0x80232E10
void Struct_8023009C::fn_80232E10(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    Struct_802256E0* claw = fn_deref<Struct_802256E0>(unkA0);
    if (claw != 0) {
        static_cast<Struct_802267DC*>(claw->fn_8022584C())->fn_802271BC(unk9C);
    } else if (static_cast<Struct_802263E0*>(o)->fn_80226554()->fn_8023970C()) {
        Struct_80026CAC h = unk9C;
        fn_80232EC0(h);
    }
}

// 0x80232EC0
bool Struct_8023009C::fn_80232EC0(const Struct_80026CAC& h) {
    if (unkBC.unk58 == 0) {
        return false;
    }
    Struct_80021F3C* claw = fn_owner()->unk50->fn_vt48(unkBC.unk58, 0,
                                                      fn_owner()->unk60[0]->unk2C->unk8, true);
    if (claw == 0) {
        return false;
    }
    Struct_802267DC* part = static_cast<Struct_802267DC*>(claw->unk34);
    for (unsigned int i = 0; i < unk28.unk4; i++) {
        part->unk98.fn_80009A94(unk28.unk0[i].unk18);
    }
    part->fn_802271BC(h);
    unkA0 = claw->unk58;
    return true;
}

// 0x80232FDC
Struct_80225C48* Struct_8023009C::fn_80232FDC() {
    return fn_findArena(this);
}

// 0x80233080
void Struct_8023009C::fn_vt0C() {
    Struct_80225C48* arena = fn_findArena(this);
    if (arena != 0) {
        arena->fn_80225E34(Struct_80026CAC(fn_owner()), false);
    }
    this->~Struct_8023009C();
    fn_80095A24(this);
}

// 0x80233170
void Struct_8023009C::fn_vt2C(float dt) {
    // NON-MATCHING: first draft
    if (!unkA4) {
        return;
    }
    if (unkA5) {
        static_cast<Struct_8003D0B4*>(fn_owner()->unk28)->fn_vt90(0.0f, &lbl_804C0F60);
        return;
    }
    if (unk88 > 0.0f) {
        unk88 -= dt;
    }
    const Struct_80007C74* from = fn_80234188();
    unk68 = fn_802341C8() - *from;
    fn_80233BE8(dt);
    fn_80230B44(dt);

    Struct_80225C48* arena = fn_findArena(this);
    if (arena != 0) {
        for (unsigned int i = 0; i < arena->unk80.unk4; i++) {
            Struct_80226574* o = fn_deref<Struct_80226574>(arena->unk80.unk0[i]);
            if (o != 0) {
                o->fn_802267B4()->fn_80243ADC(this);
            }
        }
    }

    fn_80230FDC(dt);
    fn_80231424(dt);
    float t = fn_clamp(unk8C / unkBC.unk30, lbl_804E5F7C, lbl_804E5F80);
    unk7C = t * (unkBC.unk40 - unkBC.unk44) + unkBC.unk44;
    fn_800FCFA0(&unk80, unk7C, unkBC.unk48 * dt);
    fn_80231BD8(dt);

    Struct_80007C74 top = *fn_80234188();
    Struct_80021F3C* light = fn_getObject(unk40);
    Struct_8000DCDC floor;
    floor.unk0 = Struct_80007C74(0.0f, 1.0f, 0.0f);
    floor.unkC = 0.05f;
    fn_802322A4(light, &floor, &top);
    Struct_80007C74 scale;
    fn_80094F10(&light->unk6C->unk10, &scale);
    Struct_80027490* lamp = fn_deref<Struct_80027490>(unk124);
    if (lamp != 0) {
        float size = fn_minf(scale.x / unk5C.x, scale.z / unk5C.z);
        lamp->fn_80027780(size * (unk78 * unk80));
    }
    fn_80231F18(&top, &scale);
    fn_80231760(dt);
    fn_80231958(dt);
}

// 0x80233530
inline bool Struct_8023009C::fn_vt14() {
    return true;
}

// 0x80233538
void Struct_8023009C::fn_80233538(const Struct_8009A2A8& name) {
    // NON-MATCHING: first draft
    unkA4 = true;
    Struct_8005DF84* world = lbl_804E67C8;
    Struct_80021F3C* o = world->fn_8005E4E0(name.fn_80069074());
    if (o != 0) {
        unk11C = o->unk58;
        static_cast<Struct_80043244*>(o->unk38)->fn_8004409C(
            unkBC.unk54, fn_owner()->unk48.fn_80069074(),
            reinterpret_cast<const RwV3d*>(&lbl_804C0F60),
            reinterpret_cast<const RwV3d*>(&lbl_804C0F60));
    }
    o = world->fn_8005E4E0(unkBC.unk54);
    if (o != 0) {
        unk120 = o->unk58;
    }
    Struct_8002CF54* child = fn_owner()->fn_80022E30()->fn_80023FC0();
    for (; child != 0; child = child->fn_80023FAC()) {
        if (child->fn_80023F9C() != 0 && child->fn_80023F9C()->fn_vt44() == 5u) {
            Struct_80027490* lamp = static_cast<Struct_80027490*>(child->fn_80023F9C());
            unk78 = lamp->unk70;
            unk124 = lamp->unk58;
            break;
        }
    }
    for (unsigned int i = 0; i < 2; i++) {
        Struct_80021F3C* shadow = fn_8019C7C4(fn_owner(), unkBC.unk4C, false);
        unk38[i] = shadow->unk58;
        shadow->unk38->fn_80023FD4(false);
    }
    Struct_80021F3C* light = fn_8019C7C4(fn_owner(), unkBC.unk4C, false);
    unk40 = light->unk58;
    const Struct_80007C74* from = fn_80234188();
    unk74 = atan(unk80 / from->y);
    unk5C = Struct_80007C74(1.0f, 1.0f, 1.0f);
    unk80 = unkBC.unk44;
    Struct_80031DC8_Matrix m = fn_owner()->fn_matrix();
    m.unkC &= ~0x20000;
    Struct_80007C74 pos = m.unk30;
    pos.y = 0.05f;
    m.unk30.x = pos.x;
    m.unk30.y = pos.y;
    m.unk30.z = pos.z;
    RwFrameTransform(fn_owner()->unk6C, &m, 0);
    Struct_80225C48* arena = fn_findArena(this);
    if (arena != 0) {
        arena->fn_80225E34(Struct_80026CAC(fn_owner()), true);
    }
}

// 0x80233850
void Struct_8023009C::fn_80233850() {
    if (unk28.unk4 != 0) {
        return;
    }
    Struct_80225C48* arena = fn_findArena(this);
    unk28.fn_80009A94(Struct_8023009C_Wall(
        Struct_80007C74(arena->fn_80225E2C()->unkE0, 0.0f, arena->fn_80225E2C()->unkEC),
        Struct_80007C74(arena->fn_80225E2C()->unkE0, 0.0f, arena->fn_80225E2C()->unkE8)));
    unk28.fn_80009A94(Struct_8023009C_Wall(
        Struct_80007C74(arena->fn_80225E2C()->unkE0, 0.0f, arena->fn_80225E2C()->unkE8),
        Struct_80007C74(arena->fn_80225E2C()->unkE4, 0.0f, arena->fn_80225E2C()->unkE8)));
    unk28.fn_80009A94(Struct_8023009C_Wall(
        Struct_80007C74(arena->fn_80225E2C()->unkE4, 0.0f, arena->fn_80225E2C()->unkE8),
        Struct_80007C74(arena->fn_80225E2C()->unkE4, 0.0f, arena->fn_80225E2C()->unkEC)));
}

// 0x80233BE8
void Struct_8023009C::fn_80233BE8(float dt) {
    // NON-MATCHING: first draft
    unk94 += dt;
    if (unk94 < 0.3f) {
        return;
    }
    unk94 = 0.0f;
    Struct_80021F3C* floor = fn_getObject(fn_findArena(this)->fn_80225E2C()->fn_80235EAC());
    Struct_80009DAC* col = floor->unk2C->unk14;
    Struct_80007C74 pos = fn_802341C8();
    if (pos.x > col->unk30.x + col->unk3C.x || pos.x < col->unk30.x - col->unk3C.x ||
        pos.z > col->unk30.z + col->unk3C.z || pos.z < col->unk30.z - col->unk3C.z) {
        fn_80233D60();
    }
}

// 0x80233D60
void Struct_8023009C::fn_80233D60() {
    // NON-MATCHING: first draft
    Struct_80021F3C* floor = fn_getObject(fn_findArena(this)->fn_80225E2C()->fn_80235EAC());
    Struct_80009DAC* col = floor->unk2C->unk14;
    Struct_80007C74 pos = fn_802341C8();
    Struct_80007C74 v = col->unk30 - pos;
    v.y = 0.0f;
    float angle = fn_randRange(-0.5235988f, 0.5235988f);
    if (fabsf(fn_8018D2C8(unk50.x, unk50.z, v.x, v.z)) > 0.5735988f) {
        Struct_80007C74 n;
        fn_8018D430(&n, &v, angle);
        unk50 = fn_normalized(n);
        fn_normalize(unk50);
        unkA6 = true;
    }
}

// 0x80234188
const Struct_80007C74* Struct_8023009C::fn_80234188() {
    return reinterpret_cast<const Struct_80007C74*>(
        &fn_getObject(unk120)->unk6C->unk10.unk30);
}

// 0x802341C8
Struct_80007C74 Struct_8023009C::fn_802341C8() {
    return fn_owner()->unk6C->unk10.unk30;
}

// 0x802341EC
// Whether the light can be over h's player
bool fn_802341EC(const Struct_80026CAC* h, void* light) {
    Struct_802263E0* o = fn_deref<Struct_802263E0>(*h);
    return fn_isOver(o, static_cast<Struct_8023009C*>(light));
}

// 0x80234294
// The same, but not the player it's after or one just lost
bool fn_80234294(const Struct_80026CAC* h, void* light) {
    Struct_8023009C* self = static_cast<Struct_8023009C*>(light);
    bool known;
    if (fn_findTimer(self->unkA8, *h) != -1) {
        known = true;
    } else {
        known = self->unk9C == *h;
    }
    if (known) {
        return false;
    }
    Struct_802263E0* o = fn_deref<Struct_802263E0>(*h);
    return fn_isOver(o, self);
}

// 0x802343C0
// Scripts: sets the direction it wanders in
int fn_802343C0(gmThread* a_thread) {
    Struct_8023009C* light = fn_lightOf(a_thread);
    if (light == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, dir, 0);
    light->unk50 = *dir;
    fn_normalize(light->unk50);
    light->unkA6 = true;
    return GM_OK;
}

// 0x802345F4
// Scripts: stops it, or lets it go on
int fn_802345F4(gmThread* a_thread) {
    Struct_8023009C* light = fn_lightOf(a_thread);
    if (light == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    light->unkA5 = on != 0;
    Struct_802256E0* claw = fn_deref<Struct_802256E0>(light->unkA0);
    if (claw != 0) {
        static_cast<Struct_802267DC*>(claw->fn_8022584C())->fn_8022734C(on != 0);
    }
    return GM_OK;
}

// 0x80234734
// Scripts: sets it up, given the name of its beam
int fn_80234734(gmThread* a_thread) {
    Struct_8023009C* light = fn_lightOf(a_thread);
    if (light == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(str, 0);
    Struct_8009A2A8 name(str);
    light->fn_80233538(name);
    return GM_OK;
}

gmFunctionEntry lbl_803A0120[] = {
    {"BOSetWanderingDirection", fn_802343C0},
    {"BOLightSetScriptedState", fn_802345F4},
    {"BOInitialise", fn_80234734},
};

// 0x80234824
void fn_80234824(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_803A0120, 3);
}

// 0x80234A1C
// The handle in v that the filter takes and that scores best (none if it takes none)
template <class T>
Struct_80026CAC fn_80234A1C(const Struct_80009A94<T>& v, const RwMatrix* m,
                            float (*score)(const Struct_80026CAC*, const RwMatrix*),
                            bool (*better)(const float*, const float*),
                            bool (*filter)(const Struct_80026CAC*, void*), void* data,
                            float* out) {
    Struct_80026CAC best;
    float bestScore;
    for (unsigned int i = 0; i < v.unk4; i++) {
        Struct_80026CAC h = fn_handleOf(v[i]);
        if (filter == 0 || filter(&h, data)) {
            float s = score(&h, m);
            if (best.unk0 == 0 || better(&s, &bestScore)) {
                best = h;
                bestScore = s;
            }
        }
    }
    if (best.unk0 != 0 && out != 0) {
        *out = bestScore;
    }
    return best;
}

// 0x80234EAC
Struct_8023009C_Wall::Struct_8023009C_Wall(const Struct_80007C74& p0, const Struct_80007C74& p1)
{
    // NON-MATCHING: first draft
    unk0 = p0;
    Struct_80007C74 top = p0 + Struct_80007C74(0.0f, 1.0f, 0.0f);
    Struct_80007C74 edge = p1 - p0;
    unkC = p1;
    Struct_80007C74 up = top - p0;
    unk18.unk0 = fn_cross(edge, up);
    fn_normalize(unk18.unk0);
    unk18.unkC = fn_dot(unk18.unk0, p0);
}
