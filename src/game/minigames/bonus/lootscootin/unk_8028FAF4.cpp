// Loot Scootin': The manager part: it throws chests into the sea and floats things on it, sinks and
// removes them, checks what the cannonballs hit, leans the ship's cargo as it rocks and sets the
// sea's height. The file name and the names in it are made up.
// NON-MATCHING: 10 functions
#include "game/system/unk_800CB2A0.h"
#include "game/minigames/bonus/lootscootin/unk_8028FAF4.h"
#include "game/minigames/bonus/lootscootin/unk_802695B0.h"
#include "game/minigames/bonus/lootscootin/unk_80263950.h"
#include "game/system/unk_800DA9D0.h"
#include "game/rendering/unk_800AB6D8.h"
#include "game/rendering/unk_8010BC20.h"
#include "game/util/unk_8019B028.h"
#include "game/util/unk_8019C608.h"
#include "game/util/unk_801B81FC.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/physics/unk_8001EBCC.h"
#include "engine/objects/parts/unk_8003CA18.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/world/unk_8006E550.h"
#include "engine/math/unk_80093884.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_8009D3A8.h"
#include <new>
#include <math.h>
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/input/unk_8006FB30.h"
#include "game/minigames/bonus/lootscootin/unk_8028BA9C.h"
#include "game/system/unk_800DA790.h"
#include "game/unk_ids.h"
#include "game/minigames/jail/breakinout/unk_802350B4.h"
#include "game/rendering/unk_80175B84.h"
#include "gmCallScript.h"

// Adds the manager's script functions, and calls an object's script function with an object (and
// whether to run it at once)
void fn_80292A48(gmMachine* a_machine);
void fn_802933A8(Struct_80021F3C* o, const char* name, Struct_80021F3C* other);
void fn_80293628(Struct_80021F3C* o, const char* name, bool* now, const Struct_80021F3C* other);
// (declared as unk_800BE874.cpp declares it)
extern "C" RwMatrix* RwMatrixOptimize(RwMatrix* m, const void* tolerance);

// How fast a chest sinks, the range of its fall's blend, the share of its curve it can cover and the
// longest it keeps rising
#pragma explicit_zero_data on
float lbl_804E6188 = 0.0f;
float lbl_804E618C = 0.0f;
#pragma explicit_zero_data reset
float lbl_804E6190 = 1.0f;
float lbl_804E6194 = 1.0f;
float lbl_804E6198 = 0.5f;
bool lbl_804E619C = true;

inline Struct_80007C74::Struct_80007C74() {}

// The object h is a handle to, as a T (0 if it's gone)
template <class T>
static inline T* fn_cast(Struct_80026CAC h)
{
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0) {
        return static_cast<T*>(o);
    }
    return 0;
}

// Puts o's frame at m
static inline void fn_setFrame(Struct_80021F3C* o, Struct_80031DC8_Matrix* m)
{
    RwMatrixOptimize(m, 0);
    m->unkC &= ~0x20000;
    RwFrameTransform(o->unk6C, m, 0);
}

// How far a is from b
static inline float fn_distance(const RwV3d& a, const Struct_80007C74& b)
{
    return sqrtf(Struct_80007C74(a.x - b.x, a.y - b.y, a.z - b.z).fn_lengthSq());
}

// v at length 1 (0 if it has none)
static inline Struct_80007C74 fn_normalized(const Struct_80007C74& v)
{
    float len = fn_length(v);
    float x, y, z;
    if (len == 0.0f) {
        x = y = z = 0.0f;
    } else {
        float s = 1.0f / len;
        x = v.x * s;
        y = v.y * s;
        z = v.z * s;
    }
    return Struct_80007C74(x, y, z);
}

extern int lbl_804E674C;
extern Struct_8006FB30* lbl_804E675C;

// 0x8028FAF4
// The crane level's manager object's type
unsigned int Struct_802938FC::fn_vt44()
{
    return 0x84;
}

// 0x8028FAFC
Struct_8028FAF4::~Struct_8028FAF4()
{
}

// 0x8028FBF0
// Makes o's manager part
Struct_8002CE84* fn_8028FBF0(Struct_80021F3C* o, Struct_8028FBF0_Data* data)
{
    Struct_8028FAF4* p = new (fn_800959F4(sizeof(Struct_8028FAF4), 0)) Struct_8028FAF4();
    p->fn_vt10(o);
    p->unk6C = data->unk78;
    fn_80292A48(lbl_804E6770);
    return p;
}

// 0x8028FD64
void Struct_8028FAF4::fn_vt0C()
{
    this->~Struct_8028FAF4();
    fn_80095A24(this);
}

// 0x8028FDA8
// Leans the cargo, sinks the chests and rolls the cannonballs
void Struct_8028FAF4::fn_vt2C(float dt)
{
    unk58 += dt;
    fn_80290D78(dt);
    fn_80291148(dt);
    fn_80291990(dt);
}

// 0x8028FE0C
// The way down the ship
Struct_80007C74 Struct_8028FAF4::fn_8028FE0C()
{
    const RwV3d& up = fn_8029246C()->unk6C->unk10.unk10;
    return Struct_80007C74(-up.x, -up.y, -up.z);
}

// 0x8028FE64
// Notes that o's stack is full, and once everyone's is, topples them all
void Struct_8028FAF4::fn_8028FE64(Struct_80021F3C* o)
{
    if (unk28.fn_find(o->unk58) == -1) {
        unk28.fn_80009A94(o->unk58);
    }
    if (unk28.unk4 >= unkC0) {
        for (unsigned int i = 0; i < unk28.unk4; i++) {
            fn_cast<Struct_802695B0>(unk28.unk0[i])->fn_80269728()->fn_80264048();
        }
        unk28.fn_resize(0);
    }
}

// 0x8028FFE4
// Floats the objects in handles from point, thrown by source
void Struct_8028FAF4::fn_8028FFE4(const Struct_80021F3C* source, const Struct_80007C74& pos,
                                  const Struct_80009A94<Struct_80026CAC>& handles)
{
    // NON-MATCHING: first draft
    unsigned int n = unk38.unk4;
    unk38.fn_resize(n + handles.unk4);
    unk38.fn_resize(n);
    for (unsigned int i = 0; i < handles.unk4; i++) {
        Struct_80021F3C* o = fn_getObject(handles.unk0[i]);
        fn_802924F4(o, true);
        float length = fn_distance(fn_position(o), pos);
        unk38.fn_80009A94(Struct_8028FAF4_Float(pos, length, handles.unk0[i], source->unk58));
    }
}

// 0x80290304
// Throws the objects in handles about from where they are
void Struct_8028FAF4::fn_80290304(const Struct_80021F3C* source, const Struct_80007C74& pos,
                                  const Struct_80009A94<Struct_80026CAC>& handles)
{
    unsigned int n = unk38.unk4;
    unk38.fn_resize(n + handles.unk4);
    unk38.fn_resize(n);
    for (unsigned int i = 0; i < handles.unk4; i++) {
        Struct_80021F3C* o = fn_getObject(handles.unk0[i]);
        fn_802924F4(o, true);
        Struct_80007C74 at(fn_position(o));
        Struct_8003D0B4* mover = static_cast<Struct_8003D0B4*>(o->unk28);
        Struct_80007C74 target(at.x + fn_randRange(-0.4f, 0.4f), at.y, at.z + fn_randRange(-0.4f, 0.4f));
        mover->fn_8003D610(fn_randRange(0.1f, 0.4f), &target);
        unk38.fn_80009A94(Struct_8028FAF4_Float(Struct_80007C74(0.0f, 0.0f, 0.0f), -1.0f, handles.unk0[i],
                                                source->unk58));
    }
}

// 0x802905FC
// Throws the chests in handles, one after another
void Struct_8028FAF4::fn_802905FC(Struct_8002CE84* source,
                                  const Struct_80009A94<Struct_80026CAC>& handles)
{
    // NON-MATCHING: first draft
    unsigned int n = unk48.unk4;
    unk48.fn_resize(n + handles.unk4);
    unk48.fn_resize(n);
    for (unsigned int i = 0; i < handles.unk4; i++) {
        fn_802906EC(source, handles.unk0[i], (float)i / (float)handles.unk4);
    }
}

// 0x802906EC
// Throws the chest h, t of the way through the throw
void Struct_8028FAF4::fn_802906EC(Struct_8002CE84* source, Struct_80026CAC h, float t)
{
    Struct_80021F3C* o = fn_getObject(h);
    fn_802924F4(o, false);
    Struct_8003D0B4* mover = static_cast<Struct_8003D0B4*>(o->unk28);
    mover->fn_vt98(&lbl_804C0F60);
    mover->fn_vt90(0.0f, &lbl_804C0F60);
    const RwV3d& at = fn_position(o);
    Struct_8028FAF4_Fall f(h, source->Struct_80023F8C::unk4->unk58);
    f.unk10 = fn_lerp(1.0f, 1.8f, t);
    f.unk14.unk0 = 1.5f + (-15.8f + 2.0f * at.y);
    f.unk14.unk4 = 15.8f - 3.0f * at.y - 0.75f;
    f.unk14.unk8 = at.y;
    f.unk20 = unk58;
    f.unk24 = 0.0f;
    f.unk28 = Struct_80007C74(at);
    f.unk34 = false;
    unk48.fn_80009A94(f);
}

// 0x802908F0
// Counts the players and finds the cargo
bool Struct_8028FAF4::fn_vt14()
{
    // NON-MATCHING: first draft
    unkC0 = 0;
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    unsigned int i;
    for (i = 0; i < world->unk18C.unk4; i++) {
        if (world->unk18C.unk0[i].unk0 != 0) {
            unkC0++;
        }
    }
    Struct_80009A94<Struct_80021F3C*> list;
    fn_80238130(&list, unk6C.unk18, 1, 2, true);
    for (i = 0; i < list.unk4; i++) {
        fn_80290D00(list.unk0[i]);
    }
    return true;
}

// 0x802909DC
void Struct_8028FAF4::fn_vt18()
{
}

// 0x802909E0
// Once the room's loaded, finds the models that move with the ship and stops the sea
void Struct_8028FAF4::fn_802909E0()
{
    // NON-MATCHING: first draft
    if (unkBC) {
        return;
    }
    Struct_80021F3C* owner = Struct_80023F8C::unk4;
    if (owner->unk5C > 0 && owner->unk60[0]->fn_vt38()) {
        Struct_8006E550* room = Struct_80023F8C::unk4->unk60[0];
        for (unsigned int i = 0; i < room->unk34.unk4; i++) {
            Struct_80026CAC h(room->unk34.unk0[i]);
            Struct_80021F3C* o = fn_getObject(h);
            if (o != 0 && o->fn_vt44() == 3) {
                unk9C.fn_80009A94(o->unk58);
            }
        }
        fn_80176014()->unk10.fn_800AC560(unk6C.unk10, 0.0f);
        fn_80290D78(0.0f);
        unkBC = true;
    }
}

// 0x80290B34
// The first camera's near plane
static Struct_8000DCDC fn_80290B34()
{
    return fn_8010CF2C(lbl_804E6A20->fn_first());
}

// 0x80290B7C
// The water object (looked up by name once)
Struct_80021F3C* Struct_8028FAF4::fn_80290B7C()
{
    if (unkB4.unk0 == 0) {
        Struct_80021F3C* o = lbl_804E67C8->fn_8005E4E0(unk6C.unk1C);
        unkB4 = o->unk58;
        return o;
    }
    return fn_getObject(unkB4);
}

// How far along dir from p the plane is (false if the line runs along it)
static inline bool fn_intersect(const Struct_8000DCDC& plane, const Struct_80007C74& p,
                                const Struct_80007C74& dir,
                                float& t)
{
    float d = fn_dot(plane.unk0, dir);
    if (fabsf(d) < 1e-6f) {
        return false;
    }
    t = -((fn_dot(plane.unk0, p) - plane.unkC) / d);
    return true;
}

// 0x80290BFC
// The point above p on the near plane (no more than 25 up)
Struct_80007C74 fn_80290BFC(const Struct_80007C74& p)
{
    Struct_8000DCDC plane = fn_80290B34();
    float up;
    if (!fn_intersect(plane, p, Struct_80007C74(0.0f, 1.0f, 0.0f), up)) {
        up = 25.0f;
    } else if (up >= 25.0f) {
        up = 25.0f;
    }
    return Struct_80007C74(p.x, p.y + up, p.z);
}

// 0x80290D00
// Widens the bounds of the cargo to take o in
void Struct_8028FAF4::fn_80290D00(Struct_80021F3C* o)
{
    const RwV3d& p = fn_position(o);
    unkC4 = unkC4 < p.x ? unkC4 : p.x;
    unkC8 = unkC8 > p.x ? unkC8 : p.x;
    unkCC = unkCC < p.z ? unkCC : p.z;
    unkD0 = unkD0 > p.z ? unkD0 : p.z;
}

// 0x80290D78
// Moves the models and cargo the other way to the ship's lean, and sets the sea's height to match. The argument is
// ignored.
void Struct_8028FAF4::fn_80290D78(float)
{
    RwMatrix lean = fn_8029246C()->unk6C->unk10;
    lean.unk30.x = lbl_804C0F60.x;
    lean.unk30.y = lbl_804C0F60.y;
    lean.unk30.z = lbl_804C0F60.z;
    RwMatrix m = lean;
    fn_80094840(&m);
    for (unsigned int i = 0; i < unk9C.unk4; i++) {
        fn_cast<Struct_80023FF8>(unk9C.unk0[i])->fn_80024A4C(&m, false);
    }
    for (unsigned int j = 0; j < unk8C.unk4; j++) {
        Struct_80021F3C* o = fn_getObject(unk8C.unk0[j].unk0);
        Struct_80031DC8_Matrix at = unk8C.unk0[j].unk10.unk0;
        fn_800951F8(&at, &m);
        fn_setFrame(o, &at);
    }
    Struct_80007C74 down(0.0f, -1.0f, 0.0f);
    fn_8019BD48(&lean, &down);
    Struct_8000DCDC ground;
    ground.unk0 = Struct_80007C74(0.0f, 1.0f, 0.0f);
    ground.unkC = 0.0f;
    Struct_80007C74 mast(0.0f, 8.0f, 0.0f);
    float t;
    if (fn_intersect(ground, mast, down, t)) {
        Struct_80007C74 at = mast + down * t;
        float half = 0.5f * fn_80292418();
        float sway = -at.x * unk6C.unkC;
        float middle = 0.5f * half;
        fn_80176014()->unk10.fn_800AC610(unk6C.unk10, fn_clamp(sway + middle, lbl_804E6188, half));
    }
}

// 0x80291148
// Sinks the chests thrown in (removing those at the bottom), then moves what floats
void Struct_8028FAF4::fn_80291148(float dt)
{
    // NON-MATCHING: first draft
    RwFrame* water = fn_80290B7C()->unk6C;
    float gravity = 22.0f * dt;
    Struct_80007C74 center(water->unk10.unk30);
    unsigned int i;
    for (i = 0; i < unk48.unk4;) {
        Struct_8028FAF4_Fall& f = unk48.unk0[i];
        Struct_80021F3C* o = fn_getObject(f.unk0);
        float blend = fn_clamp((unk58 - f.unk20) * unk6C.unk0, lbl_804E618C, lbl_804E6190);
        if (fn_position(o).y < 0.0f && blend >= 1.0f) {
            fn_800DA790(o, "OnChestBottomCollide");
            // Have the world free it (once)
            Struct_8005DF84* world = lbl_804E67C8;
            Struct_80026CAC h(o);
            if (world->unk100.fn_find(h) == -1) {
                world->unk100.fn_80009A94(h);
            }
            unk48.fn_removeAt(i);
            continue;
        }
        float t = fn_lerp(0.0f, f.unk10, blend);
        t = t < lbl_804E6194 ? t : lbl_804E6194;
        float peak = -f.unk14.unk4 / (2.0f * f.unk14.unk0);
        float ease;
        if (t < peak) {
            ease = fn_lerp(0.0f, 0.5f, (float)pow(t / peak, 4.0));
        } else {
            ease = 1.0f - fn_lerp(0.0f, 0.5f, (float)pow((1.0f - t) / (1.0f - peak), 4.0));
        }
        float y = f.unk14.unk8 + (f.unk14.unk0 * (ease * ease) + f.unk14.unk4 * ease);
        y += 3.0f * (lbl_804E6198 < blend ? lbl_804E6198 : blend);
        float dx = f.unk28.x - center.x;
        float dz = f.unk28.z - center.z;
        float dist = sqrtf(dx * dx + dz * dz);
        Struct_80007C74 out(center.x - f.unk28.x, 0.0f, center.z - f.unk28.z);
        out = fn_normalized(out) * dist;
        Struct_80007C74 p = f.unk28 + out * ease;
        if (ease >= 0.92f) {
            f.unk24 -= gravity;
            p.y = f.unk24 * dt + fn_position(o).y;
        } else {
            p.y = center.y + y;
            f.unk24 = f.unk10 * (1.5f * (2.0f * ease * f.unk14.unk0 + f.unk14.unk4));
        }
        Struct_80031DC8_Matrix m = o->unk6C->unk10;
        m.unk30.x = p.x;
        m.unk30.y = p.y;
        m.unk30.z = p.z;
        lbl_804E67C8->fn_8005F8B8(o, o->unk60[0], &m);
        if (!f.unk34 && p.y < center.y + 0.75f) {
            fn_802933A8(o, "OnEnterChest", f.unk4.fn_get());
            f.unk34 = true;
        }
        i++;
    }
    for (i = 0; i < unk38.unk4;) {
        if (!fn_80291E04(unk38.unk0[i], dt)) {
            unk38.fn_removeAt(i);
        } else {
            i++;
        }
    }
}

// 0x80291990
// Has each moving cannonball knock the players it runs into (once each while they touch)
void Struct_8028FAF4::fn_80291990(float dt)
{
    // NON-MATCHING: first draft
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    for (unsigned int i = 0; i < unk5C.unk4; i++) {
        Struct_8028FAF4_Ball& ball = unk5C.unk0[i];
        Struct_80021F3C* o = fn_getObject(ball.unk0);
        Struct_80007C74 last = ball.unk4;
        float moved = fn_distance(fn_position(o), last);
        if (moved < 1e-6f) {
            continue;
        }
        const RwV3d& at = fn_position(o);
        ball.unk4.x = at.x;
        ball.unk4.y = at.y;
        ball.unk4.z = at.z;
        float radius = o->unk2C->unk14->fn_extent()->x;
        for (unsigned int j = 0; j < world->unk18C.unk4; j++) {
            Struct_80021F3C* player = fn_cast<Struct_80021F3C>(world->unk18C.unk0[j]);
            Struct_8000A870 hit;
            if (player->unk2C->unk14->fn_8000A5C4(
                    &last, reinterpret_cast<const Struct_80007C74*>(&fn_position(o)), &hit, radius)) {
                unsigned int k = ball.unk10.fn_find(player->unk58);
                if (k == -1) {
                    ball.unk10.fn_push(Struct_8028FAF4_Hit(player->unk58, 0.2f));
                    static_cast<Struct_802695B0*>(player)->fn_80269728()->fn_80268178(
                        reinterpret_cast<const Struct_80007C74*>(&fn_position(o)), "OnCannonballCollide");
                } else {
                    ball.unk10.unk0[k].unk4 = 0.2f;
                }
            } else {
                unsigned int k = ball.unk10.fn_find(player->unk58);
                if (k != -1) {
                    Struct_8028FAF4_Hit& h = ball.unk10.unk0[k];
                    h.unk4 -= dt;
                    if (h.unk4 <= 0.0f) {
                        ball.unk10.fn_removeAt(k);
                    }
                }
            }
        }
    }
}

// 0x80291E04
// Moves something floating, false once it's hit the floor
bool Struct_8028FAF4::fn_80291E04(Struct_8028FAF4_Float& f, float dt)
{
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_getObject(f.unk14);
    if (f.unkC > 1e-6f) {
        const RwMatrix& frame = o->unk6C->unk10;
        Struct_80007C74 d(frame.unk30.x - f.unk0.x, frame.unk30.y - f.unk0.y, frame.unk30.z - f.unk0.z);
        Struct_80031DC8_Matrix m = frame;
        Struct_80007C74 up(m.unk10);
        float low = 0.17f * -sqrtf(d.x * d.x + d.z * d.z);
        d.y = d.y > low ? d.y : low;
        Struct_80007C74 dir = fn_normalized(d);
        Struct_80007C74 pos(m.unk30);
        m.unk30.x = lbl_804C0F60.x;
        m.unk30.y = lbl_804C0F60.y;
        m.unk30.z = lbl_804C0F60.z;
        Struct_80007C74 axis(0.0f, 0.0f, 1.0f);
        fn_801B82DC(&m, &up, &dir, &axis, 6.2831855f * dt);
        if (dir.y < 0.0f) {
            m.unk30.x = pos.x;
            m.unk30.y = pos.y;
            m.unk30.z = pos.z;
        } else {
            Struct_80007C74 at = f.unk0 + dir * f.unkC;
            m.unk30.x = at.x;
            m.unk30.y = at.y;
            m.unk30.z = at.z;
        }
        fn_setFrame(o, &m);
    }
    Struct_800146B8* collisions = lbl_804E67C8->unk58;
    Struct_80007C74 center(fn_position(o));
    Struct_80030D80* body = o->unk2C;
    center += body->unk8;
    Struct_80007C74 extent = *body->unk14->fn_extent();
    if (center.y < 0.0f || collisions->fn_80014DC8(&center, &extent, 0x100, 0)) {
        fn_80293628(o, "OnFloorCollide", &lbl_804E619C, f.unk18.fn_get());
        // Have the world free it (once)
        Struct_8005DF84* world = lbl_804E67C8;
        Struct_80026CAC h(o);
        if (world->unk100.fn_find(h) == -1) {
            world->unk100.fn_80009A94(h);
        }
        return false;
    }
    return true;
}

// 0x80292418
// The length of the sea's animation
float Struct_8028FAF4::fn_80292418()
{
    if (unkB8 <= 0.0f) {
        unkB8 = fn_80176014()->unk10.fn_800AC69C(unk6C.unk10);
    }
    return unkB8;
}

// 0x8029246C
// The ship (looked up by name once)
Struct_80021F3C* Struct_8028FAF4::fn_8029246C()
{
    if (unkB0.unk0 == 0) {
        Struct_80021F3C* o = lbl_804E67C8->fn_8005E4E0(unk6C.unk14);
        if (o != 0) {
            unkB0 = o->unk58;
            return o;
        }
    }
    return fn_getObject(unkB0);
}

// 0x802924F4
// Takes o out of the object it's on and puts it in the room where it is
void Struct_8028FAF4::fn_802924F4(Struct_80021F3C* o, bool floating)
{
    o->fn_80022E30()->fn_8002D3D4();
    Struct_8005DF84* world = lbl_804E67C8;
    Struct_80031DC8_Matrix m = *RwFrameGetLTM(o->unk6C);
    world->fn_8005F8B8(o, o->unk60[0], &m);
    fn_8019CFE0(o->unk28, true);
}

// The crane level manager of the object a script's function was called on (0 if it isn't one)
static inline Struct_8028FAF4* fn_managerOf(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return 0;
    }
    if ((unsigned int)o->fn_vt44() != 0x83) {
        return 0;
    }
    return static_cast<Struct_8028FAF4*>(o->unk34);
}

// 0x802925EC
// LSRegisterStationaryObject(o): carries o along with the ship, where it is
int fn_802925EC(gmThread* a_thread) {
    Struct_8028FAF4* manager = fn_managerOf(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    if (a_thread->ParamType(0) != lbl_804E6800) {
        return GM_EXCEPTION;
    }
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ParamUser_NoCheckTypeOrParam(0);
    if (o != 0) {
        Struct_8028FAF4_Carried& c = manager->unk8C.fn_add();
        c.unk0 = o->unk58;
        c.unk10 = fn_matrix(o);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8029279C
// LSActivateDutchman: sets the Dutchman going if he's gone
int fn_8029279C(gmThread* a_thread) {
    Struct_8028FAF4* manager = fn_managerOf(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    Struct_80021F3C* o = fn_cast<Struct_80021F3C>(manager->unkAC);
    if (fn_80293A30(o)->unk2C == 0) {
        fn_80293A30(o)->fn_8028C49C();
    }
    return GM_OK;
}

// 0x80292890
// LSRegisterCannonball(o)
int fn_80292890(gmThread* a_thread) {
    Struct_8028FAF4* manager = fn_managerOf(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    if (a_thread->ParamType(0) != lbl_804E6800) {
        return GM_EXCEPTION;
    }
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ParamUser_NoCheckTypeOrParam(0);
    if (o != 0) {
        manager->unk5C.fn_push(
            Struct_8028FAF4_Ball(o->unk58, o->unk6C->unk10.unk30));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// The scripts' functions for the crane level's manager
gmFunctionEntry lbl_803A16F8[] = {
    {"LSRegisterStationaryObject", fn_802925EC},
    {"LSActivateDutchman", fn_8029279C},
    {"LSRegisterCannonball", fn_80292890},
};

// 0x80292A48
void fn_80292A48(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_803A16F8, 3);
}

// Starts a call of o's script function
static inline bool fn_beginObject(Struct_80021F3C* o, const char* name) {
    // NON-MATCHING: first draft
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), false)) {
            gmCallScript::Thread()->m_user = (int)o;
            return true;
        }
    }
    return false;
}

// 0x802933A8
void fn_802933A8(Struct_80021F3C* o, const char* name, Struct_80021F3C* other) {
    // NON-MATCHING: first draft
    if (fn_beginObject(o, name)) {
        gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(other->unk24)->fn_8004724C());
        gmCallScript::End();
    }
}

// 0x80293628
void fn_80293628(Struct_80021F3C* o, const char* name, bool* now, const Struct_80021F3C* other) {
    // NON-MATCHING: first draft
    if (fn_beginObject(o, name)) {
        gmCallScript::AddParamInt(*now ? 1 : 0);
        gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(other->unk24)->fn_8004724C());
        gmCallScript::End();
    }
}

// 0x802938FC
Struct_802938FC::Struct_802938FC(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x80293944
Struct_802938FC::~Struct_802938FC() {
}

// 0x802939AC
// Sets it up, and makes its mode part
bool Struct_802938FC::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_8028BD00(this, static_cast<Struct_8028BD00_Data*>(data));
    return true;
}

// 0x802939F8
void Struct_802938FC::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
    fn_80293A30(this)->fn_8028C838();
}

// 0x80293A30
// o's Dutchman part
Struct_8028BA9C* fn_80293A30(Struct_80021F3C* o) {
    return static_cast<Struct_8028BA9C*>(o->unk34);
}
