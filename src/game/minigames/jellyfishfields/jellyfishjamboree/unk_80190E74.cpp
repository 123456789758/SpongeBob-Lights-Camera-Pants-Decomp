// Jellyfish Jamboree: The whirlpool: a part that grows, pulls the players and jellyfish near it in,
// spins them round and flings them out, and shrinks away when its time is up. The file name and the
// names in it are made up.
// NON-MATCHING: 8 functions
#include "game/system/unk_800CB2A0.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_80190E74.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017B4CC.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017F308.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_80187194.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8018507C.h"
#include "game/util/unk_8019B028.h"
#include "game/util/unk_8019C608.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_801935E8.h"
#include "game/system/unk_800DA9D0.h"
#include "game/system/unk_800DA790.h"
#include "game/objects/unk_800DC2D4.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800FCFA0.h"
#include "game/unk_ids.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017BA64.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/math/unk_80007C74.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/math/unk_80093884.h"
#include "engine/math/unk_80096AA4.h"
#include "engine/memory/unk_8009597C.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmUserObject.h"
#include <math.h>
#include <new>

extern "C" {
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrix* m, int op);
RwMatrix* RwMatrixOptimize(RwMatrix* m, const void* tolerance);
}

extern gmType GM_VECTOR3;

inline Struct_80007C74::Struct_80007C74() {}

#pragma explicit_zero_data on
float lbl_804E5C30 = 1.0f;
float lbl_804E5C2C = 0.2f;
float lbl_804E5C28 = 1.0f;
float lbl_804E5C24 = 0.0f;
float lbl_804E5C20 = 1.0f;  // exit block check radius
float lbl_804E5C1C = 2.5f;  // whirlpool time
float lbl_804E5C18 = 5.0f;  // jellyfish spin acceleration
float lbl_804E5C14 = 540.0f;  // jellyfish caught spin speed
float lbl_804E5C10 = 1.0f;  // origin y offset
float lbl_804E5C0C = 10.0f;  // lifetime
float lbl_804E5C08 = 12.0f;  // jellyfish exit deceleration
float lbl_804E5C04 = 7.0f;  // jellyfish exit speed min
float lbl_804E5C00 = 0.4f;  // jellyfish exit speed multiplier
float lbl_804E5BFC = 1.0f;  // jellyfish speed multiplier
float lbl_804E5BF8 = 7.0f;  // player exit speed min
float lbl_804E5BF4 = 0.6f;  // player exit speed multiplier
float lbl_804E5BF0 = 1.0f;  // player speed multiplier
float lbl_804E5BEC = 1.0f;  // pull force
float lbl_804E5BE8 = 1.0f;  // circle force
float lbl_804E5BE4 = 0.6f;  // spin radius max
float lbl_804E5BE0 = 0.3f;  // spin radius min
float lbl_804E5BDC = 1.5f;  // spin radius rate of change
float lbl_804E5BD8 = 0.2f;  // shrink rate
float lbl_804E5BD4 = 0.7f;  // threshold hysteresis
float lbl_804E5BD0 = 1.5f;  // entry radius
#pragma explicit_zero_data reset

// The object a whirlpool part belongs to
static inline Struct_801935E8* fn_whirlpoolOf(Struct_80021F3C* o)
{
    return static_cast<Struct_801935E8*>(o);
}

// Shows o, or hides it
static inline void fn_show(Struct_80021F3C* o, bool show)
{
    if (o->unk38 != 0) {
        o->unk38->fn_80023FD4(show);
    }
}

// Scales m's axes
static inline void fn_scaleMatrix(RwMatrix& m, float x, float y, float z)
{
    m.unk0.x *= x;
    m.unk0.y *= x;
    m.unk0.z *= x;
    m.unk10.x *= y;
    m.unk10.y *= y;
    m.unk10.z *= y;
    m.unk20.x *= z;
    m.unk20.y *= z;
    m.unk20.z *= z;
    RwMatrixOptimize(&m, 0);
}

// The smaller of a and b, and the bigger
static inline float fn_min(const float& a, const float& b)
{
    if (a < b) {
        return a;
    }
    return b;
}
static inline float fn_max(const float& a, const float& b)
{
    if (a > b) {
        return a;
    }
    return b;
}

// A vector from o's script (def if it hasn't one)
static inline Struct_80007C74 fn_scriptVector(Struct_80021F3C* o, const char* key,
                                              const Struct_80007C74& def)
{
    gmVariable v = static_cast<Struct_8004729C*>(o->unk24)->unk18.Get(lbl_804E6770, key);
    if (v.m_type == GM_VECTOR3) {
        gmUserObject* u = static_cast<gmUserObject*>(GM_OBJECT(v.m_value.m_ref));
        if (u->m_userType == GM_VECTOR3 && u->m_user != 0) {
            return *static_cast<Struct_80007C74*>(u->m_user);
        }
    }
    return def;
}

// How a player and a jellyfish are moving
static inline Struct_80007C74 fn_velocity(const Struct_80187194* p)
{
    return p->unk648;
}
static inline Struct_80007C74 fn_velocity(const Struct_8017F308* j)
{
    return j->unkE0;
}

// Whether it's o that has caught it
static inline bool fn_isCaughtBy(Struct_8019D108* caught, Struct_80021F3C* o)
{
    return caught->fn_8019D194() == o;
}

// 0x80190E74
Struct_80190E74::~Struct_80190E74()
{
}

// 0x80190EF8
// Makes a whirlpool part for o
Struct_80190E74* fn_80190EF8(Struct_80021F3C* o, Struct_80022270* data)
{
    // NON-MATCHING: first draft
    Struct_80190E74* p = new (fn_800959F4(sizeof(Struct_80190E74), 0)) Struct_80190E74;
    p->fn_vt10(o);
    fn_801932D4(lbl_804E6770);
    return p;
}

// 0x80191020
// Releases it
void Struct_80190E74::fn_vt0C()
{
    this->~Struct_80190E74();
    fn_80095A24(this);
}

// 0x80191064
void Struct_80190E74::fn_80191064()
{
    if (unk28 < unk7C) {
        unk28 = unk7C;
    }
}

// 0x8019107C
// Tells the manager there's a whirlpool, and reads its properties from the object's script
void Struct_80190E74::fn_vt40()
{
    if (fn_801931E8() != 0) {
        Struct_80026CAC h = Struct_80023F8C::unk4->fn_80061590();
        fn_8017BBA0(fn_801931E8())->fn_80185270(h, true);
    }
    unk40 = fn_scriptFloat(Struct_80023F8C::unk4, "m_entryRadius", lbl_804E5BD0);
    unk44 = fn_scriptFloat(Struct_80023F8C::unk4, "m_thresholdHysteresis", lbl_804E5BD4);
    unk48 = fn_scriptFloat(Struct_80023F8C::unk4, "m_shrinkRate", lbl_804E5BD8);
    unk4C = fn_scriptFloat(Struct_80023F8C::unk4, "m_spinRadiusRateOfChange", lbl_804E5BDC);
    unk50 = fn_scriptFloat(Struct_80023F8C::unk4, "m_spinRadiusMin", lbl_804E5BE0);
    unk54 = fn_scriptFloat(Struct_80023F8C::unk4, "m_spinRadiusMax", lbl_804E5BE4);
    unk58 = fn_scriptFloat(Struct_80023F8C::unk4, "m_circleForce", lbl_804E5BE8);
    unk5C = fn_scriptFloat(Struct_80023F8C::unk4, "m_pullForce", lbl_804E5BEC);
    unk60 = fn_scriptFloat(Struct_80023F8C::unk4, "m_playerSpeedMultiplier", lbl_804E5BF0);
    unk64 = fn_scriptFloat(Struct_80023F8C::unk4, "m_playerExitSpeedMultiplier", lbl_804E5BF4);
    unk68 = fn_scriptFloat(Struct_80023F8C::unk4, "m_playerExitSpeedMin", lbl_804E5BF8);
    unk6C = fn_scriptFloat(Struct_80023F8C::unk4, "m_jellyfishSpeedMultiplier", lbl_804E5BFC);
    unk70 = fn_scriptFloat(Struct_80023F8C::unk4, "m_jellyfishExitSpeedMultiplier", lbl_804E5C00);
    unk74 = fn_scriptFloat(Struct_80023F8C::unk4, "m_jellyfishExitSpeedMin", lbl_804E5C04);
    unk78 = fn_scriptFloat(Struct_80023F8C::unk4, "m_jellyfishExitDeceleration", lbl_804E5C08);
    unk7C = fn_scriptFloat(Struct_80023F8C::unk4, "m_whirlpoolLifetime", lbl_804E5C0C);
    unk80 = fn_scriptFloat(Struct_80023F8C::unk4, "m_originYOffset", lbl_804E5C10);
    unk84 = fn_scriptFloat(Struct_80023F8C::unk4, "m_jellyfishCaughtSpinSpeed", lbl_804E5C14);
    unk88 = fn_scriptFloat(Struct_80023F8C::unk4, "m_jellyfishSpinAcceleration", lbl_804E5C18);
    unk8C = fn_scriptVector(Struct_80023F8C::unk4, "m_jellyfishSpinAxis",
                            Struct_80007C74(0.0f, 1.0f, 0.0f));
    unk98 = fn_scriptFloat(Struct_80023F8C::unk4, "m_whirlpoolTime", lbl_804E5C1C);
    unk9C = fn_scriptFloat(Struct_80023F8C::unk4, "m_exitBlockCheckRadius", lbl_804E5C20);
}

// 0x801913F0
// Grows, catches and moves what's near it, and shrinks away when its time is up
void Struct_80190E74::fn_vt2C(float dt)
{
    // NON-MATCHING: first draft
    if (fn_8017BBA0(fn_801931E8())->unk30) {
        return;
    }
    bool growing;
    if (unk3D) {
        growing = false;
    } else if (unk28 > unk7C) {
        growing = false;
    } else {
        growing = unk38 < 1.0f;
    }
    if (growing) {
        Struct_80007C74 scale = fn_whirlpoolOf(Struct_80023F8C::unk4)->unk70;
        unk38 = unk48 * dt + unk38;
        if (unk38 >= 1.0f) {
            unk38 = 1.0f;
            unk3D = true;
        }
        Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->unk6C->unk10;
        fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&m), 0);
        fn_scaleMatrix(m, scale.x * unk38, scale.y * unk38, scale.z * unk38);
        m.unkC &= ~0x20000;
        RwFrameTransform(Struct_80023F8C::unk4->unk6C, &m, 0);
        fn_show(Struct_80023F8C::unk4, true);
        if (unk38 <= 0.5f) {
            return;
        }
    }
    bool wasOver = unk28 > unk7C;
    if (unk30 >= 3 && unk28 < unk7C) {
        unk28 = unk7C;
    }
    unk28 += dt;
    if (unk28 > unk7C && !wasOver) {
        unk34 = true;
        Struct_80026CAC h = Struct_80023F8C::unk4->fn_80061590();
        fn_8017BBA0(fn_801931E8())->fn_80185270(h, false);
    } else {
        unk34 = false;
    }
    if (unk28 > unk7C) {
        Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->unk6C->unk10;
        unk38 = -(unk48 * dt - unk38);
        if (unk38 < 0.0f) {
            fn_800DA790(Struct_80023F8C::unk4, "OnDestroy");
            Struct_8005DF84* world = Struct_80023F8C::unk4->unk50;
            Struct_80026CAC h(Struct_80023F8C::unk4);
            if (world->unk100.fn_find(h) == -1) {
                world->unk100.fn_80009A94(h);
            }
            return;
        }
        fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&m), 0);
        const Struct_80007C74& scale = fn_whirlpoolOf(Struct_80023F8C::unk4)->unk70;
        fn_scaleMatrix(m, scale.x * unk38, scale.y * unk38, scale.z * unk38);
        m.unkC &= ~0x20000;
        RwFrameTransform(Struct_80023F8C::unk4->unk6C, &m, 0);
    }
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(Struct_80023F8C::unk4->unk50);
    if (world != 0) {
        float x = Struct_80023F8C::unk4->unk6C->unk10.unk30.x;
        float z = Struct_80023F8C::unk4->unk6C->unk10.unk30.z;
        for (unsigned int i = 0; i < world->unk18C.unk4; i++) {
            if (fn_item(world->unk18C, i).unk0 != 0) {
                Struct_80021F3C* o = fn_lookUp(fn_item(world->unk18C, i));
                if (o != 0) {
                    float dx = x - o->unk6C->unk10.unk30.x;
                    float dz = z - o->unk6C->unk10.unk30.z;
                    fn_80193470(o, dx * dx + dz * dz, dt);
                    if (fn_8017BFB4(o)->unk610.fn_8019D27C() && fn_8017BFB4(o)->unk610.unkE) {
                        if (fn_8017BFB4(o)->fn_80188E20(0)) {
                            fn_8017BFB4(o)->fn_80188B08();
                        }
                        fn_800DA790(o, "OnWhirlpoolFlung");
                    }
                }
            }
        }
        for (unsigned int j = 0; j < world->unk19C.unk4; j++) {
            Struct_80021F3C* o = fn_lookUp(fn_item(world->unk19C, j));
            if (o != 0) {
                float dx = x - o->unk6C->unk10.unk30.x;
                float dz = z - o->unk6C->unk10.unk30.z;
                fn_801932F8(o, dx * dx + dz * dz, dt);
                if (fn_8017BA3C(o)->unk88.fn_8019D27C() && fn_8017BA3C(o)->unk54 == 2) {
                    fn_8019C114(o, fn_8017BA3C(o)->unkE0, Struct_80007C74(0.0f, 1.0f, 0.0f));
                }
            }
        }
    }
}

// 0x80191B70
float Struct_80190E74::fn_80191B70() const
{
    return unk40;
}

// 0x80191B78
float Struct_80190E74::fn_80191B78(Struct_80021F3C* o) const
{
    if (o->fn_vt44() == 0x52u) {
        return fn_80191BE4(fn_8017BFB4(o));
    }
    return unk40;
}

// 0x80191BE4
float Struct_80190E74::fn_80191BE4(Struct_80187194* p) const
{
    return fn_80191C1C(p->fn_8018AAF0());
}

// 0x80191C1C
float Struct_80190E74::fn_80191C1C(float t) const
{
    return fn_lerp(0.8f * unk40, 1.2f * unk40, t);
}

// 0x80191C3C
// Pulls a caught o round it, and in towards it
void Struct_80190E74::fn_80191C3C(Struct_80021F3C* o, Struct_8019D108* caught, float dt)
{
    // NON-MATCHING: first draft
    if (dt == 0.0f) {
        return;
    }
    Struct_80007C74 centre = fn_posOf(Struct_80023F8C::unk4);
    Struct_80007C74 pos = fn_posOf(o);
    Struct_80007C74 d(centre.x - pos.x, 0.0f, centre.z - pos.z);
    float lenSq = d.fn_lengthSq();
    float len = sqrtf(lenSq);
    float closeness = len / fn_80191B78(o) * -1.0f + 1.0f;
    if (closeness <= 0.01f) {
        caught->fn_8019D304();
        return;
    }
    float inner = closeness;
    float change = dt * fn_randRange(-unk4C, unk4C);
    unk2C = fn_clamp(unk2C + change, unk50, unk54);
    caught->unkF = len <= 1.5f * unk2C;
    if (len <= 2.0f * unk2C) {
        inner = fn_clamp(len / unk2C - 1.0f, lbl_804E5C24, lbl_804E5C28);
    }
    Struct_80007C74 side(d.z, 0.0f, -d.x);
    fn_normalize(d);
    float circle = closeness * unk58;
    float pull = inner * unk5C;
    Struct_80007C74 vel = side * circle + d * pull;
    Struct_80007C74 way = o->fn_vt44() == 0x54u ? side : -d;
    if (!caught->unkE) {
        caught->fn_wayOut() = way;
    }
    bool out = fn_80192D70(o, &pos, caught, &way);
    if (o->fn_vt44() == 0x54u) {
        fn_8019259C(o, caught, vel, out, dt, closeness);
    } else if (o->fn_vt44() == 0x52u) {
        fn_80192220(o, caught, vel, out, dt, closeness);
    }
}

// 0x80192220
// Moves a caught player, or flings it out
void Struct_80190E74::fn_80192220(Struct_80021F3C* o, Struct_8019D108* caught, Struct_80007C74 vel,
                                  bool out, float dt, float closeness)
{
    // NON-MATCHING: first draft
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    vel *= unk60;
    if (mover == 0) {
        return;
    }
    float speed = sqrtf(fn_velocity(fn_8017BFB4(o)).fn_lengthSq());
    if (out) {
        float s = fn_min(speed / dt, 12.0f);
        float push = fn_max(unk68, s * unk64);
        if (!caught->unkE || speed <= 0.000001f) {
            float exit = push;
            if (caught->unkE) {
                float c = 1.0f - closeness;
                unk30++;
                if (c <= 0.4f) {
                    c = 0.0f;
                }
                exit *= fn_clamp(1.0f - c, lbl_804E5C2C, lbl_804E5C30);
            }
            mover->fn_vtB0(0.0f);
            Struct_80007C74 impulse(caught->unk14 * exit, 0.7f * exit, caught->unk1C * exit);
            mover->fn_vt128(&impulse);
        }
        caught->unkE = true;
        return;
    }
    mover->fn_vt54(2);
    mover->fn_vt64(1);
    Struct_80007C74 face(vel.z, 0.0f, -vel.x);
    mover->fn_vt8C(&face);
    mover->fn_vt2C(5.0f * dt * closeness);
    Struct_80007C74 d = vel * dt;
    mover->fn_vt118(&d, false);
}

// 0x8019259C
// Moves a caught jellyfish, or flings it out
void Struct_80190E74::fn_8019259C(Struct_80021F3C* o, Struct_8019D108* caught, Struct_80007C74 vel,
                                  bool out, float dt, float closeness)
{
    // NON-MATCHING: first draft
    Struct_800DC534* mover = static_cast<Struct_800DC534*>(o->unk28);
    Struct_80007C74 pos(o->unk6C->unk10.unk30);
    if (mover == 0) {
        return;
    }
    float speed = sqrtf(fn_velocity(fn_8017BA3C(o)).fn_lengthSq());
    vel *= unk6C;
    if (out) {
        float s = fn_min(speed / dt, 12.0f);
        float exit = fn_max(unk74, s * unk70);
        if (!caught->unkE || speed == 0.0f) {
            float decel = unk78;
            mover->fn_vt94(0.0f);
            mover->fn_vt9C(0.0f);
            Struct_80007C74 dir = caught->fn_wayOut();
            dir.y = 0.0f;
            Struct_80007C74 up(0.0f, 1.0f, 0.0f);
            Struct_80007C74 face(dir.x, 0.0f, dir.z);
            fn_8019C114(o, face, up);
            fn_8017BA3C(o)->fn_801828C4(&dir, exit, decel);
        }
        caught->unkE = true;
        return;
    }
    float spin = 0.0f;
    if (!caught->fn_8019D22C()) {
        spin = fn_8017BA3C(o)->unk174;
    }
    fn_800FCFA0(&spin, unk84, dt * unk88);
    fn_8017BA3C(o)->unk174 = spin;
    Struct_80007C74 axis = unk8C;
    Struct_80031DC8_Matrix m = o->unk6C->unk10;
    RtQuat q;
    fn_800970CC(&q, reinterpret_cast<const RwV3d*>(&axis),
                closeness * (dt * (0.017453292f * spin)), 1);
    fn_800945B8(&m, &q);
    m.unk30.x = pos.x;
    m.unk30.y = pos.y;
    m.unk30.z = pos.z;
    m.unkC &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
    mover->unk114 = true;
    mover->unk108 += vel * dt;
    if (fn_8017BA3C(o)->unk54 == 2) {
        if (caught->fn_8019D448(0.2f)) {
            mover->fn_vtA4(0.0f);
            mover->fn_vt54(0);
            return;
        }
        Struct_80007C74 heading = fn_velocity(fn_8017BA3C(o));
        heading.y = 0.0f;
        fn_normalize(heading);
        const Struct_80007C74* target = mover->fn_vt80();
        float mag = sqrtf(target->x * target->x + target->y * target->y + target->z * target->z);
        heading *= mag;
        if (mover->fn_vt60() & 1) {
            mover->fn_vt84(&heading);
            return;
        }
        Struct_80007C74 t = pos + heading;
        mover->fn_vt84(&t);
    }
}

// 0x80192D70
// Whether to fling o out now
bool Struct_80190E74::fn_80192D70(Struct_80021F3C* o, const Struct_80007C74* pos,
                                  Struct_8019D108* caught, Struct_80007C74* dir)
{
    // NON-MATCHING: first draft
    float time = unk98;
    if (o->fn_vt44() == 0x52u) {
        time *= 0.4f * fn_8017BFB4(o)->fn_8018AAF0() + 0.8f;
    }
    bool out = false;
    if (o->fn_vt44() == 0x52u) {
        out = caught->unk4 >= time;
    }
    if (unk34 && caught->unk4 > 0.4f) {
        out = true;
    } else if (out && o->fn_vt44() == 0x52 && !caught->unk10) {
        float len = sqrtf(dir->fn_lengthSq());
        if (len == 0.0f) {
            dir->x = dir->y = dir->z = 0.0f;
        } else {
            *dir = *dir * (1.0f / len);
        }
        if (!fn_80192FF0(pos, dir)) {
            out = false;
        } else {
            caught->unk10 = true;
            unk30 = 0;
        }
    }
    return out;
}

// 0x80192FF0
// Whether the way out from pos towards dir is clear
bool Struct_80190E74::fn_80192FF0(const Struct_80007C74* pos, const Struct_80007C74* dir)
{
    Struct_800146B8* collision = lbl_804E67C8->unk58;
    float radius = 0.2f + fn_80191C1C(1.0f);
    Struct_80007C74 from = *pos;
    from.y += unk9C;
    Struct_80007C74 n = *dir;
    fn_normalize(n);
    Struct_80007C74 to = from + n * radius;
    Struct_8000A870 hit;
    if (collision->fn_80015144(unk9C, &from, &to, &hit, 0x100,
                                         reinterpret_cast<unsigned int>(
                                             Struct_80023F8C::unk4->unk60[0]))) {
        return false;
    }
    return true;
}

// 0x801931E8
// The manager object (found by name the first time)
Struct_80021F3C* Struct_80190E74::fn_801931E8()
{
    if (unkB0.unk0 == 0) {
        Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
        const char* name = "OBJ_manager";
        name = script->fn_800476D4("m_managerObjectName", name);
        if (name != 0) {
            Struct_80021F3C* o = Struct_80023F8C::unk4->unk50->fn_8005E4E0(name);
            unkB0 = o->fn_80061590();
            return o;
        }
        return 0;
    }
    return fn_lookUp(unkB0);
}

// 0x801932A8
// Shows the object again
bool Struct_80190E74::fn_vt14()
{
    Struct_80042090* render = Struct_80023F8C::unk4->unk38;
    if (render != 0) {
        render->fn_80023FD4(false);
    }
    return true;
}

// 0x801932D0
void Struct_80190E74::fn_vt18()
{
}

// 0x801932D4
void fn_801932D4(gmMachine* a_machine)
{
}

// 0x801932F8
// Catches and moves a jellyfish
void Struct_80190E74::fn_801932F8(Struct_80021F3C* o, float distSq, float dt)
{
    // NON-MATCHING: first draft
    float radius;
    if (o->fn_vt44() == 0x52u) {
        radius = fn_80191BE4(fn_8017BFB4(o));
    } else {
        radius = unk40;
    }
    float hysteresis = unk44;
    Struct_80021F3C* self = Struct_80023F8C::unk4;
    Struct_8019D108* caught = &fn_8017BA3C(o)->unk88;
    float outer = radius + hysteresis;
    if (distSq >= outer * outer || (unk28 > unk7C && !unk34)) {
        fn_8017BA3C(o)->fn_801839FC(self, false, dt);
        return;
    }
    if (distSq <= radius * radius || fn_isCaughtBy(caught, Struct_80023F8C::unk4)) {
        if (fn_8017BA3C(o)->fn_801839FC(self, true, dt)) {
            fn_80191C3C(o, caught, dt);
        }
    }
}

// 0x80193470
// Catches and moves a player
void Struct_80190E74::fn_80193470(Struct_80021F3C* o, float distSq, float dt)
{
    // NON-MATCHING: first draft
    float radius;
    if (o->fn_vt44() == 0x52u) {
        radius = fn_80191BE4(fn_8017BFB4(o));
    } else {
        radius = unk40;
    }
    float hysteresis = unk44;
    Struct_80021F3C* self = Struct_80023F8C::unk4;
    Struct_8019D108* caught = &fn_8017BFB4(o)->unk610;
    float outer = radius + hysteresis;
    if (distSq >= outer * outer || (unk28 > unk7C && !unk34)) {
        fn_8017BFB4(o)->fn_80188D4C(self, false, dt);
        return;
    }
    if (distSq <= radius * radius || fn_isCaughtBy(caught, Struct_80023F8C::unk4)) {
        if (fn_8017BFB4(o)->fn_80188D4C(self, true, dt)) {
            fn_80191C3C(o, caught, dt);
        }
    }
}
