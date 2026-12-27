// Goo-ladiators: The goo launcher: a part that stretches out of its object like a spring (towards a
// spot, at a speed), checks what it touches along the way and tells the object it hit, then pulls
// back. The file name and the names in it are made up.
#include "game/minigames/boatingschool/gooladiators/unk_8016B468.h"
#include "game/minigames/boatingschool/gooladiators/unk_8014AAD8.h"
#include "game/minigames/boatingschool/gooladiators/unk_8014DBDC.h"
#include "game/minigames/boatingschool/gooladiators/unk_801506B8.h"
#include "game/util/unk_8019B028.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_8001EBCC.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/files/unk_80097604.h"
#include "engine/world/unk_8005C3B0.h"
#include <math.h>
#include <new>

static void fn_8016CD04(void* data);
static void fn_8016CD64(void* data, Struct_8001C9D4* s, const char* event);

inline Struct_80007C74::Struct_80007C74() {}

static inline float fn_min(const float& a, const float& b) {
    return a < b ? a : b;
}

// Where o's frame is in the world (a copy)
static inline Struct_80007BC8 fn_ltm(Struct_80021F3C* o) {
    return *reinterpret_cast<Struct_80007BC8*>(RwFrameGetLTM(o->unk6C));
}

// Whether s has both its parts ready
static inline bool fn_isReady(const Struct_8001CAB8& s) {
    return s.unkCC && s.unkCD;
}

// Puts a at t of its length (if it has an animation)
static inline void fn_setPhase(Struct_8001C9D4& a, float t) {
    if (a.unk4 != 0) {
        a.unk4->fn_setPhase(t);
    }
}

// The numbers the push is clamped between
#pragma explicit_zero_data on
float lbl_804E5A28 = 0.0f;
float lbl_804E5A2C = 1.0f;
float lbl_804E5A30 = 1.0f;
float lbl_804E5A34 = 0.99f;
#pragma explicit_zero_data off

// 0x8016B468
// The launcher's part: it's idle, and nothing is set yet
Struct_8016B468::Struct_8016B468() {
    unk34.fn_8001CD68(&unk10C[2]);
    unk34.unk1C = fn_8016CD04;
    unk34.unk20 = fn_8016CD64;
    unk34.fn_8001CC84();
    unk1D8 = 1.0f;
    unk1DC = false;
    unk1E4 = 0.0f;
    unk1E8 = 0.0f;
    unk1EC = 1.0f;
    unk1F0 = 1.0f;
    unk1F4 = 0.0f;
    unk1F8 = 1.0f;
    unk1FC = 0.25f;
    unk200 = 0.25f;
    unk204 = 0.25f;
    unk20C.unk0 = 0;
    unk210.unk0 = 0;
    unk1D0 = 0;
    unk1D4 = -1;
    unk214 = 0.5f;
    unk218 = 0.25f;
    unk1A8.x = 0.0f;
    unk1A8.y = 0.0f;
    unk1A8.z = 0.0f;
    unk1B4.x = 0.0f;
    unk1B4.y = 0.0f;
    unk1B4.z = 0.0f;
    unk1C4 = 0.0f;
    unk1C8 = 0.0f;
    unk1CC = 0.0f;
    unk1A0 = 0.0f;
    unk1A4 = 0.0f;
    unk21C = 6.0f;
    unk220 = 0.4f;
    unk224 = 0.5f;
    unk228 = 8.0f;
    unk1E0 = 0.0f;
    unk208 = 0.0f;
    unk1C0 = 0;
    unk22C[0] = 0;
    unk22C[1] = 0;
}

// 0x8016B59C
Struct_8016B468::~Struct_8016B468() {
}

// 0x8016B604
// Makes the launcher's part for o from its data
Struct_8016B468* fn_8016B604(Struct_80021F3C* o, Struct_8016B604_Data* data) {
    Struct_8016B468* p = (Struct_8016B468*)fn_800959F4(sizeof(Struct_8016B468), 0);
    new (p) Struct_8016B468;
    p->fn_vt10(o);
    p->unk1D8 = data->unk80;
    p->unk1E4 = data->unkA0;
    p->unk1E8 = data->unkA4;
    p->unk1EC = data->unkA8;
    p->unk1F0 = data->unkAC;
    p->unk1F4 = data->unkB0;
    p->unk1F8 = data->unkB4;
    p->unk1FC = data->unkB8;
    p->unk200 = data->unkBC;
    p->unk204 = data->unkC0;
    p->unk214 = data->unk84;
    p->unk1D0 = data->unk8C;
    p->unk21C = data->unk90;
    p->unk220 = data->unk94;
    p->unk224 = data->unk98;
    p->unk228 = data->unk9C;
    p->unk218 = data->unk88;
    if (o->unk50->unk14 != 0) {
        for (int i = 0; i < 2; i++) {
            if (data->unkC4[i] != 0) {
                p->unk22C[i] = static_cast<Struct_8002A578*>(fn_80097834(data->unkC4[i]));
            }
        }
    }
    fn_80126E24(p, data);
    return p;
}

// 0x8016B73C
// Releases it
void Struct_8016B468::fn_vt0C() {
    this->~Struct_8016B468();
    fn_80095A24(this);
}

// 0x8016B780
// Whether it's out (extending or holding)
bool Struct_8016B468::fn_8016B780() {
    return unk1C0 == 1 || unk1C0 == 2;
}

// 0x8016B7A0
// Whether it's doing anything
bool Struct_8016B468::fn_8016B7A0() {
    return unk1C0 != 0;
}

// 0x8016B7B4
// Starts it extending to (x, y, z), and shows its object's render part
void Struct_8016B468::fn_8016B7B4(float x, float y, float z, int a, bool b) {
    fn_object()->unk38->unk2C_80 = true;
    unk1C4 = x;
    unk1C8 = y;
    unk1CC = z;
    unk1C0 = 1;
    unk34.fn_8001CE00(fn_object()->unk30);
    unk10C[0].unkC = 1.0f;
    unk34.fn_8001CE54();
    fn_setPhase(unk10C[0], 0.0f);
    fn_8016BFE8(&unk1A8);
    unk1A0 = 0.0f;
    unk210.unk0 = 0;
    unk1DC = b;
    unk208 = 0.0f;
}

// Starts its animations anew, a moment in
void Struct_8016B468::fn_restartAnims() {
    unk34.fn_8001CE00(fn_object()->unk30);
    unk34.fn_8001D09C(0.01f);
}

// What the object o collides with
static inline Struct_8001ED98* fn_worldOf(Struct_80021F3C* o) {
    return o->unk50->unk58;
}

// 0x8016B87C
// Looks for what it hits between where its bone was and where it is now: first among the
// pinballs it can hit, then in the collision world. If it hits one of the objects the rider part
// knows, that's told, and it either catches it (and starts pulling back) or only touches it.
void Struct_8016B468::fn_8016B87C(Struct_80026CAC* hit) {
    if (!fn_8016B780()) {
        return;
    }
    Struct_80021F3C* rider = fn_deref<Struct_80021F3C>(unk20C);
    if (rider == 0 || fn_8014DE5C(rider)->fn_80150D20() == 0) {
        return;
    }
    Struct_80009A94<Struct_80009DAC*> list;
    fn_8014DE5C(rider)->fn_80150D20()->fn_8014BDCC(&list, unk20C);
    Struct_800059D4 pos;
    if (!fn_8016BFE8(&pos)) {
        return;
    }
    unk1A0 = sqrtf((pos - unk1A8).fn_lengthSq());
    unk1A8 = pos;
    Struct_800059D4 from = fn_8016CC44();
    bool contact = false;
    float t = 0.0f;
    Struct_80021F3C* other = 0;
    Struct_8001ED98* world = fn_worldOf(fn_object());
    for (unsigned int i = 0; i < list.unk4; i++) {
        Struct_80009DAC* c = list.unk0[i];
        if (c != 0 && c->fn_8000A5A4(&from.x, 0, unk218)) {
            contact = true;
            t = 1.0f;
            if (list.unk0[i]->unkC != 0) {
                other = list.unk0[i]->unkC->unk4;
            }
        }
    }
    Struct_8000A870 info;
    if (!contact && world->fn_800159A8(unk218, (const Struct_80007C74*)&from,
                                       (const Struct_80007C74*)&pos, &info, &list)) {
        contact = true;
        t = info.unk18;
        if (info.unk24->unkC != 0) {
            other = info.unk24->unkC->unk4;
        }
    }
    if (contact && other != 0) {
        bool same = false;
        if (other->unk58 == unk210) {
            same = true;
        }
        *hit = other->unk58;
        if (other->fn_vt44() == 0x48) {
            Struct_8014DBDC* hitRider = static_cast<Struct_8014DBDC*>(other);
            Struct_800059D4 step = pos - from;
            if (fn_8016BCB0(&step, t) && !same) {
                fn_8014DE5C(hitRider)->fn_80156D20(this);
                fn_8016BCFC(t);
            } else {
                fn_8014DE5C(hitRider)->fn_80156920(this);
            }
        }
    }
}

// 0x8016BCB0
// Whether what's left of step after t of it has gone is still shorter than how far it has moved
// (and its reach)
bool Struct_8016B468::fn_8016BCB0(const Struct_800059D4* step, float t) {
    Struct_800059D4 left = *step * (1.0f - t);
    float reach = unk1A0 + unk214;
    return left.fn_lengthSq() < reach * reach;
}

// 0x8016BCFC
// Stops extending (having gone t of the way) and starts pulling back
void Struct_8016B468::fn_8016BCFC(float t) {
    float phase = unk10C[0].unk4 != 0 ? unk10C[0].unk4->fn_phase() : 0.0f;
    if (t < 1.0f) {
        phase = phase * t;
        fn_setPhase(unk10C[0], phase);
    }
    unk1C0 = 3;
    fn_restartAnims();
    unk10C[1].unkC = 1.0f;
    unk34.fn_8001CE54();
    fn_setPhase(unk10C[1], 1.0f - phase);
    Struct_80021F3C* rider = fn_deref<Struct_80021F3C>(unk20C);
    if (rider != 0) {
        fn_8014DE5C(rider)->fn_80159914("OnGooLaunchBeginRetraction", phase);
    }
}

// 0x8016BE50
// Gives where it is and where it's going to be, on the floor
void Struct_8016B468::fn_8016BE50(Struct_8016BE50_Pair* pos, Struct_8016BE50_Pair* step) {
    Struct_800059D4 p;
    Struct_800059D4 s;
    fn_8016BEB0(&p, &s);
    pos->unk0 = p.x;
    pos->unk4 = p.z;
    step->unk0 = s.x;
    step->unk4 = s.z;
}

// 0x8016BEB0
// Gives where it is (its object's place, in the world) and which way its bone is going
void Struct_8016B468::fn_8016BEB0(Struct_800059D4* pos, Struct_800059D4* step) {
    Struct_80007BC8 m = *reinterpret_cast<Struct_80007BC8*>(RwFrameGetLTM(fn_object()->unk6C));
    const RwV3d& at = fn_object()->unk6C->unk10.pos;
    pos->x = at.x;
    pos->y = at.y;
    pos->z = at.z;
    fn_place(pos, &m);
    Struct_800059D4 bone;
    if (fn_8016BFE8(&bone)) {
        *step = bone - *pos;
    }
}

// 0x8016BFE8
// Gives where its bone is (false if it has none, and it's its object's place instead)
bool Struct_8016B468::fn_8016BFE8(Struct_800059D4* pos) {
    Struct_80021F3C* o = fn_object();
    if (o != 0 && unk1D4 >= 0) {
        const Struct_80007C74& p = o->unk30->fn_8002B0CC(unk1D4, false);
        pos->x = p.x;
        pos->y = p.y;
        pos->z = p.z;
        return true;
    }
    const RwV3d& at = o->unk6C->unk10.pos;
    pos->x = at.x;
    pos->y = at.y;
    pos->z = at.z;
    return false;
}

// v placed by m
static inline Struct_80007C74 fn_placed(Struct_80007C74 v, const Struct_80007BC8* m) {
    fn_place(&v, m);
    return v;
}

// 0x8016C078
// Works out how fast its object is moving (how far it went, over dt)
void Struct_8016B468::fn_8016C078(float dt) {
    RwMatrixTag* ltm = RwFrameGetLTM(fn_object()->unk6C);
    RwMatrixTag& local = fn_object()->unk6C->unk10;
    Struct_80007C74 p = fn_placed(Struct_80007C74(local.pos.x, local.pos.y, local.pos.z),
                                  (const Struct_80007BC8*)ltm);
    if (dt > 0.0f) {
        unk1A4 = sqrtf(Struct_800059D4(unk1B4.x - p.x, unk1B4.y - p.y, unk1B4.z - p.z)
                           .fn_lengthSq()) /
                 dt;
    } else {
        unk1A4 = 0.0f;
    }
    unk1B4.x = p.x;
    unk1B4.y = p.y;
    unk1B4.z = p.z;
}

// 0x8016C268
// Steps it on (nothing to do here)
void Struct_8016B468::fn_vt2C(float dt) {
}

// Tells the rider h is for that its goo has finished
static inline void fn_gooFinished(const Struct_80026CAC& h) {
    Struct_80021F3C* rider = fn_deref<Struct_80021F3C>(h);
    if (rider != 0) {
        fn_8014DE5C(rider)->fn_80152844();
    }
}

// 0x8016C26C
// Steps it on by dt: extends, holds, or pulls back
void Struct_8016B468::fn_8016C26C(float dt) {
    if (unk1E0 <= 0.0f) {
        if (fn_isReady(unk34)) {
            fn_8016C9B0();
        } else {
            unk34.fn_8001CE00(fn_object()->unk30);
            unk34.fn_8001CE54();
        }
    }
    fn_8016C078(dt);
    Struct_80026CAC hit;
    hit.unk0 = 0;
    switch (unk1C0) {
    case 1: {
        Struct_80021F3C* o = fn_object();
        if (o != 0 && o->unk30 != 0) {
            unk34.fn_8001CE00(o->unk30);
            unk10C[0].unkC = 1.0f;
            unk34.fn_8001CE54();
            float step = unk1D8 * dt;
            if (unk1DC) {
                step = unk1C4;
            }
            if (fn_8016C620(0, step, unk1C4) >= unk1C4) {
                unk1C0 = 2;
            }
            fn_object()->unk30->fn_vt2C(1.0f);
            fn_8016B87C(&hit);
        }
        break;
    }
    case 2:
        unk208 += dt;
        if (unk208 >= 0.08f) {
            fn_8016BCFC(1.0f);
        }
        break;
    case 3: {
        unk1C0 = 0;
        if (fn_object()->unk38 != 0) {
            fn_restartAnims();
            unk34.fn_8001CE54();
            fn_object()->unk38->unk2C_80 = false;
        }
        fn_gooFinished(unk20C);
        break;
    }
    }
    unk210 = hit;
    Struct_80021F3C* rider = fn_deref<Struct_80021F3C>(unk20C);
    if (rider != 0) {
        fn_8014DE5C(rider)->fn_80150D20()->fn_8014B4F0();
    }
}

// 0x8016C5F8
// How long its animation is
float Struct_8016B468::fn_8016C5F8() {
    if (unk10C[0].unk0 != 0) {
        return unk10C[0].unk0 != 0 ? unk10C[0].unk0->unk8 : 0.0f;
    }
    return 0.0f;
}

// 0x8016C620
// Moves its i'th animation by step (to at most limit)
float Struct_8016B468::fn_8016C620(int i, float step, float limit) {
    return fn_8019B244(&unk10C[i], step, limit);
}

// 0x8016C650
// How far it goes in a time of t
float Struct_8016B468::fn_8016C650(float t) {
    return unk1E0 * t;
}

// 0x8016C65C
// How hard it pushes (along the floor, the way its object faces) when t of its stretch has gone
Struct_8016BE50_Pair Struct_8016B468::fn_8016C65C(float t) {
    if (!fn_8016B780()) {
        return Struct_8016BE50_Pair(0.0f, 0.0f);
    }
    t = fn_clamp(t, lbl_804E5A28, lbl_804E5A2C);
    float phase = unk10C[0].unk4 != 0 ? unk10C[0].unk4->fn_phase() : 0.0f;
    float s = fn_min(lbl_804E5A30, phase);
    s *= t;
    const Struct_800059D4& at = fn_ltm(fn_object()).unk20;
    Struct_80007C74 d(at.x, 0.0f, at.z);
    float len = sqrtf(d.fn_lengthSq());
    if (len == 0.0f) {
        d.x = d.z = 0.0f;
    } else {
        d *= 1.0f / len;
    }
    s = fn_min(lbl_804E5A34, s);
    Struct_8016BE50_Pair push = Struct_8016BE50_Pair(d.x, d.z) * (unk21C * fn_8016CD68(0, false, s));
    return push * unk1CC;
}

// 0x8016C94C
// Switches it on: gets its controller going and finds its bone
bool Struct_8016B468::fn_vt14() {
    bool on = Struct_80126BF0::fn_vt14();
    unk34.fn_8001D71C(0.0f);
    if (fn_object() != 0) {
        unk1D4 = fn_object()->fn_80022E30()->fn_8002D820(unk1D0);
    }
    return on;
}

// 0x8016C9B0
// Puts it out to its full length at once, and works out how long it is
void Struct_8016B468::fn_8016C9B0() {
    Struct_800059D4 target = fn_8016CC44();
    unk34.fn_8001CE00(fn_object()->unk30);
    unk10C[0].unkC = 1.0f;
    unk34.fn_8001CE54();
    fn_setPhase(unk10C[0], 1.0f);
    fn_object()->unk30->fn_vt2C(1.0f);
    Struct_800059D4 base;
    fn_8016BFE8(&base);
    fn_restartAnims();
    unk10C[0].unkC = 1.0f;
    unk34.fn_8001CE54();
    fn_setPhase(unk10C[0], 0.0f);
    fn_object()->unk30->fn_vt2C(1.0f);
    unk1E0 = sqrtf(
        Struct_800059D4(target.x - base.x, 0.0f, target.z - base.z).fn_lengthSq());
}

// 0x8016CC44
// Gives where its object is, in the world
Struct_800059D4 Struct_8016B468::fn_8016CC44() {
    RwMatrixTag* ltm = RwFrameGetLTM(fn_object()->unk6C);
    RwMatrixTag& local = fn_object()->unk6C->unk10;
    Struct_800059D4 p(local.pos.x, local.pos.y, local.pos.z);
    fn_place(&p, (const Struct_80007BC8*)ltm);
    return p;
}

// 0x8016CD04
// Names its two animations (called by the controller)
static void fn_8016CD04(void* data) {
    Struct_8016B468* p = static_cast<Struct_8016B468*>(data);
    p->unk10C[0].unk14 = 8;
    p->unk10C[0].unk28 = "Extend";
    p->unk10C[1].unk14 = 8;
    p->unk10C[1].unk28 = "Retract";
}

// 0x8016CD64
// Called by the controller with the events the animations pass (there's nothing to do)
static void fn_8016CD64(void* data, Struct_8001C9D4* s, const char* event) {
}

// 0x8016CD68
// What its curve i gives at t (or half of that, moved up so it's from 0 to 1)
float Struct_8016B468::fn_8016CD68(int i, bool half, float t) {
    if (i < 0 || i > 4) {
        return 0.0f;
    }
    float v = 0.0f;
    if (unk22C[i] != 0) {
        v = unk22C[i]->fn_8002A578(t);
    }
    if (half) {
        return 0.5f * (1.0f + v);
    }
    return v;
}
