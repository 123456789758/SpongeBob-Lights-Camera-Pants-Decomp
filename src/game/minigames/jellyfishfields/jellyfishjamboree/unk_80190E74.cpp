// Jellyfish Jamboree: The whirlpool: a part that grows, pulls the players and jellyfish near it in,
// spins them round and flings them out, and shrinks away when its time is up. The file name and the
// names in it are made up.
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
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag* m, int op);
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* m, const void* tolerance);
}

extern gmType GM_VECTOR3;

inline Struct_80007C74::Struct_80007C74() {}

#pragma explicit_zero_data on
float lbl_804E5BD0 = 1.5f;  // entry radius
float lbl_804E5BD4 = 0.7f;  // threshold hysteresis
float lbl_804E5BD8 = 0.2f;  // shrink rate
float lbl_804E5BDC = 1.5f;  // spin radius rate of change
float lbl_804E5BE0 = 0.3f;  // spin radius min
float lbl_804E5BE4 = 0.6f;  // spin radius max
float lbl_804E5BE8 = 1.0f;  // circle force
float lbl_804E5BEC = 1.0f;  // pull force
float lbl_804E5BF0 = 1.0f;  // player speed multiplier
float lbl_804E5BF4 = 0.6f;  // player exit speed multiplier
float lbl_804E5BF8 = 7.0f;  // player exit speed min
float lbl_804E5BFC = 1.0f;  // jellyfish speed multiplier
float lbl_804E5C00 = 0.4f;  // jellyfish exit speed multiplier
float lbl_804E5C04 = 7.0f;  // jellyfish exit speed min
float lbl_804E5C08 = 12.0f;  // jellyfish exit deceleration
float lbl_804E5C0C = 10.0f;  // lifetime
float lbl_804E5C10 = 1.0f;  // origin y offset
float lbl_804E5C14 = 540.0f;  // jellyfish caught spin speed
float lbl_804E5C18 = 5.0f;  // jellyfish spin acceleration
float lbl_804E5C1C = 2.5f;  // whirlpool time
float lbl_804E5C20 = 1.0f;  // exit block check radius
float lbl_804E5C24 = 0.0f;
float lbl_804E5C28 = 1.0f;
float lbl_804E5C2C = 0.2f;
float lbl_804E5C30 = 1.0f;
#pragma explicit_zero_data reset

// The most that the speed of a caught one over the step counts for when it's flung out
static const float lbl_804E9528 = 12.0f;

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
static inline void fn_scaleMatrix(RwMatrixTag& m, float x, float y, float z)
{
    m.right.x *= x;
    m.right.y *= x;
    m.right.z *= x;
    m.up.x *= y;
    m.up.y *= y;
    m.up.z *= y;
    m.at.x *= z;
    m.at.y *= z;
    m.at.z *= z;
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

// x kept between lo and hi
static inline float fn_limit(const float& x, const float& lo, const float& hi)
{
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

// A vector from o's script (def if it hasn't one)
static inline Struct_80007C74 fn_scriptVector(Struct_80021F3C* o, const char* key,
                                              const Struct_80007C74& def)
{
    gmVariable v = o->unk24->unk18.Get(lbl_804E6770, key);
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

// 0x80190E74
Struct_80190E74::~Struct_80190E74()
{
}

// 0x80190EF8
// Makes a whirlpool part for o
Struct_80190E74* fn_80190EF8(Struct_80021F3C* o, Struct_80022270* data)
{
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

// Clears m's flags of what it is and gives it to o's frame
static inline void fn_transform(Struct_80021F3C* o, Struct_80031DC8_Matrix& m)
{
    m.flags &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
}

// Grows it, to its full size at most, and shows it
inline void Struct_80190E74::fn_grow(float dt)
{
    Struct_80007C74 scale = fn_whirlpoolOf(Struct_80023F8C::unk4)->unk70;
    unk38 = unk48 * dt + unk38;
    if (unk38 >= 1.0f) {
        unk38 = 1.0f;
        unk3D = true;
    }
    Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->unk6C->unk10;
    fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&m), 0);
    fn_scaleMatrix(m, scale.x * unk38, scale.y * unk38, scale.z * unk38);
    fn_transform(Struct_80023F8C::unk4, m);
    fn_show(Struct_80023F8C::unk4, true);
}

// Adds o's handle to the list, if it isn't in it yet
static inline void fn_addOnce(Struct_80009A94<Struct_80026CAC>& list, Struct_80021F3C* o)
{
    Struct_80026CAC h(o);
    if (list.fn_find(h) == -1) {
        list.fn_80009A94(h);
    }
}

// Has world free o
static inline void fn_destroyObject(Struct_8005DF84* world, Struct_80021F3C* o)
{
    fn_addOnce(world->unk100, o);
}

// 0x801913F0
// Grows, catches and moves what's near it, and shrinks away when its time is up
void Struct_80190E74::fn_vt2C(float dt)
{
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
        fn_grow(dt);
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
            Struct_8005DF84* game = Struct_80023F8C::unk4->unk50;
            fn_destroyObject(game, Struct_80023F8C::unk4);
            return;
        }
        fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&m), 0);
        const Struct_80007C74& scale = fn_whirlpoolOf(Struct_80023F8C::unk4)->unk70;
        fn_scaleMatrix(m, scale.x * unk38, scale.y * unk38, scale.z * unk38);
        fn_transform(Struct_80023F8C::unk4, m);
    }
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(Struct_80023F8C::unk4->unk50);
    if (world != 0) {
        float x = Struct_80023F8C::unk4->unk6C->unk10.pos.x;
        float z = Struct_80023F8C::unk4->unk6C->unk10.pos.z;
        for (unsigned int i = 0; i < world->unk18C.unk4; i++) {
            if (fn_item(world->unk18C, i).unk0 != 0) {
                Struct_80021F3C* o = fn_lookUp(fn_item(world->unk18C, i));
                if (o != 0) {
                    float dx = x - o->unk6C->unk10.pos.x;
                    float dz = z - o->unk6C->unk10.pos.z;
                    fn_801932F8<Struct_80187194>(o, dx * dx + dz * dz, dt);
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
                float dx = x - o->unk6C->unk10.pos.x;
                float dz = z - o->unk6C->unk10.pos.z;
                fn_801932F8<Struct_8017F308>(o, dx * dx + dz * dz, dt);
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
    if (o->fn_vt44() == 0x52) {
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

// How much the spinning radius changes a second: up to its rate either way (its only call is
// inlined, so it isn't in the game on its own; the name is ours)
float Struct_80190E74::fn_randomChange() const
{
    return fn_randRange(-unk4C, unk4C);
}

// Sets out to (x, y, z)
static inline void fn_set(Struct_80007C74& out, float x, float y, float z)
{
    out.x = x;
    out.y = y;
    out.z = z;
}

// Sets out to v
static inline void fn_copy(Struct_80007C74& out, Struct_80007C74 v)
{
    out.x = v.x;
    out.y = v.y;
    out.z = v.z;
}

// Sets out to the way from b to a, seen from above
static inline void fn_setFlat(Struct_80007C74& out, const Struct_80007C74& a, const Struct_80007C74& b)
{
    fn_set(out, a.x - b.x, 0.0f, a.z - b.z);
}

// How far in it is: 1 in the middle, 0 at reach
static inline float fn_closeness(float len, float reach)
{
    return fn_lerp(1.0f, 0.0f, len / reach);
}

// 0x80191C3C
// Pulls a caught o round it, and in towards it
void Struct_80190E74::fn_80191C3C(Struct_80021F3C* o, Struct_8019D108* caught, float dt)
{
    if (dt == 0.0f) {
        return;
    }
    Struct_80007C74 centre = fn_posOf(Struct_80023F8C::unk4);
    Struct_80007C74 pos = fn_posOf(o);
    Struct_80007C74 d;
    fn_setFlat(d, centre, pos);
    float lenSq = d.fn_lengthSq();
    float len = sqrtf(lenSq);
    float closeness = fn_closeness(len, fn_80191B78(o));
    if (closeness <= 0.01f) {
        caught->fn_8019D304();
        return;
    }
    float inner = closeness;
    float change = dt * fn_randomChange();
    unk2C = fn_limit(unk2C + change, unk50, unk54);
    float radius = unk2C;
    caught->unkF = len <= 1.5f * radius;
    if (len <= 2.0f * radius) {
        inner = fn_limit(len / radius - 1.0f, lbl_804E5C24, lbl_804E5C28);
    }
    Struct_80007C74 side(d.z, 0.0f, -d.x);
    fn_normalize(d);
    float circle = closeness * unk58;
    inner *= unk5C;
    Struct_80007C74 vel;
    fn_copy(vel, side * circle + d * inner);
    Struct_80007C74 way = o->fn_vt44() == 0x54 ? side : -d;
    if (!caught->unkE) {
        caught->fn_wayOut() = way;
    }
    bool out = fn_80192D70(o, &pos, caught, way);
    if (o->fn_vt44() == 0x54) {
        fn_8019259C(o, caught, vel, out, dt, closeness);
    } else if (o->fn_vt44() == 0x52) {
        fn_80192220(o, caught, vel, out, dt, closeness);
    }
}

// What moves o
static inline Struct_800331EC* fn_moverOf(Struct_80021F3C* o)
{
    return static_cast<Struct_800331EC*>(o->unk28);
}

// 0x80192220
// Moves a caught player, or flings it out
void Struct_80190E74::fn_80192220(Struct_80021F3C* o, Struct_8019D108* caught, Struct_80007C74 vel,
                                  bool out, float dt, float closeness)
{
    Struct_800331EC* mover = fn_moverOf(o);
    vel *= unk60;
    if (mover == 0) {
        return;
    }
    float speed = sqrtf(fn_velocity(fn_8017BFB4(o)).fn_lengthSq());
    if (out) {
        float s = fn_min(speed / dt, lbl_804E9528);
        float push = fn_max(unk68, s * unk64);
        if (!caught->unkE || speed <= 0.000001f) {
            float exit = push;
            if (caught->unkE) {
                float c = 1.0f - closeness;
                unk30++;
                if (c <= 0.4f) {
                    c = 0.0f;
                }
                exit *= fn_limit(1.0f - c, lbl_804E5C2C, lbl_804E5C30);
            }
            mover->fn_vtB0(0.0f);
            Struct_80007C74 up;
            fn_copy(up, caught->fn_wayOut());
            up.y = 0.7f;
            mover->fn_vt128(&(up * exit));
        }
        caught->unkE = true;
        return;
    }
    mover->fn_vt54(2);
    mover->fn_vt64(1);
    mover->fn_vt8C(&Struct_80007C74(vel.z, 0.0f, -vel.x));
    mover->fn_vt2C(5.0f * dt * closeness);
    mover->fn_vt118(&(vel * dt), false);
}

// 0x8019259C
// Moves a caught jellyfish, or flings it out
void Struct_80190E74::fn_8019259C(Struct_80021F3C* o, Struct_8019D108* caught, Struct_80007C74 vel,
                                  bool out, float dt, float closeness)
{
    Struct_800DC534* mover = static_cast<Struct_800DC534*>(o->unk28);
    Struct_80007C74 pos(o->unk6C->unk10.pos);
    if (mover == 0) {
        return;
    }
    float speed = sqrtf(fn_velocity(fn_8017BA3C(o)).fn_lengthSq());
    vel *= unk6C;
    if (out) {
        float s = fn_min(speed / dt, lbl_804E9528);
        float exit = fn_max(unk74, s * unk70);
        if (!caught->unkE || speed == 0.0f) {
            float decel = unk78;
            mover->fn_vt94(0.0f);
            mover->fn_vt9C(0.0f);
            Struct_80007C74& way = caught->fn_wayOut();
            float x = way.x, y = way.y, z = way.z;
            Struct_80007C74 dir(x, y, z);
            dir.y = 0.0f;
            fn_8019C114(o, Struct_80007C74(dir.x, 0.0f, dir.z), Struct_80007C74(0.0f, 1.0f, 0.0f));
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
    m.pos.x = pos.x;
    m.pos.y = pos.y;
    m.pos.z = pos.z;
    m.flags &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
    Struct_80007C74 d = vel * dt;
    mover->unk114 = true;
    mover->unk108 += d;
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
        float mag = fn_length(*target);
        heading *= mag;
        if (mover->fn_vt60() & 1) {
            mover->fn_vt84(&heading);
            return;
        }
        mover->fn_vt84(&(pos + heading));
    }
}

// 0x80192D70
// Whether to fling o out now
bool Struct_80190E74::fn_80192D70(Struct_80021F3C* o, const Struct_80007C74* pos,
                                  Struct_8019D108* caught, Struct_80007C74 dir)
{
    float time = unk98;
    if (o->fn_vt44() == 0x52) {
        time *= fn_lerp(0.8f, 1.2f, fn_8017BFB4(o)->fn_8018AAF0());
    }
    bool out = false;
    if (o->fn_vt44() == 0x52) {
        out = caught->unk4 >= time;
    }
    if (unk34 && caught->unk4 > 0.4f) {
        out = true;
    } else if (out && o->fn_vt44() == 0x52 && !caught->unk10) {
        fn_normalize(&dir);
        if (!fn_80192FF0(pos, &dir)) {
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
        Struct_8004729C* script = Struct_80023F8C::unk4->unk24;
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
