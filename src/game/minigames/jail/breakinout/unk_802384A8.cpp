// Breakin' Out: The mode part of a player: it pushes a laundry trolley about (by pad or by a
// computer player), winds up and dashes, docks at the sheet ropes to collect inmates in the
// trolley, lets them go at a springpad, bumps into the other players and inmates, and has its
// script functions and events. The file name and the names in it are made up.

#include "game/minigames/jail/breakinout/unk_802384A8.h"
#include "game/minigames/jail/breakinout/unk_8024256C.h"
#include "game/minigames/jail/breakinout/unk_8022586C.h"
#include "game/minigames/jail/breakinout/unk_80225C48.h"
#include "game/minigames/jail/breakinout/unk_802263E0.h"
#include "game/minigames/jail/breakinout/unk_80226574.h"
#include "game/minigames/jail/breakinout/unk_8022A220.h"
#include "game/minigames/jail/breakinout/unk_8022FDDC.h"
#include "game/system/unk_800CB2A0.h"
#include "game/system/unk_800DA790.h"
#include "game/system/unk_800DA9D0.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "game/util/unk_8019B028.h"
#include "game/util/unk_8019C608.h"
#include "game/minigames/jail/breakinout/unk_80241484.h"
#include "game/unk_ids.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/animation/unk_8001BDBC.h"
#include "engine/system/unk_8002096C.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/sound/unk_80047788.h"
#include "engine/world/unk_8005C3B0.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/math/unk_80093884.h"
#include "engine/memory/unk_8009597C.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "gmVector3Lib.h"
#include <math.h>
#include <new>
#include <string.h>

inline Struct_80007C74::Struct_80007C74() {}

bool fn_800FCFA0(float* v, float target, float step);

float lbl_804E5FB0 = 1.0f;
float lbl_804E5FB4 = 1.0f;
float lbl_804E5FB8 = 4.0f;

extern gmFunctionEntry lbl_803A01EC[];

// Scales v to length 1 (leaving it zero if it has no length)
static inline void fn_normalize(Struct_80007C74& v) {
    float len = fn_length(v);
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v *= 1.0f / len;
    }
}

// A RenderWare vector as the engine's own type
static inline const Struct_80007C74& fn_vector(const RwV3d& v) {
    return *reinterpret_cast<const Struct_80007C74*>(&v);
}

// The distance between a and b along the ground
static inline float fn_flatDistance(const Struct_80007C74& a, const Struct_80007C74& b) {
    float x = a.x - b.x;
    float z = a.z - b.z;
    return sqrtf(x * x + z * z);
}

static inline void fn_setIdentity(RwMatrixTag& m) {
    m.right.x = 1.0f;
    m.up.x = 0.0f;
    m.at.x = 0.0f;
    m.pos.x = 0.0f;
    m.right.y = 0.0f;
    m.up.y = 1.0f;
    m.at.y = 0.0f;
    m.pos.y = 0.0f;
    m.right.z = 0.0f;
    m.up.z = 0.0f;
    m.at.z = 1.0f;
    m.pos.z = 0.0f;
    m.flags = 0;
    m.pad1 = 0;
    m.pad2 = 0;
    m.pad3 = 0;
}

// The point v of the object with the frame matrix m, in the world
static inline Struct_80007C74 fn_toWorld(const RwMatrixTag& m, const Struct_80007C74& v) {
    Struct_80007C74 r;
    r.x = v.x * m.right.x + v.y * m.up.x + v.z * m.at.x + m.pos.x;
    r.y = v.x * m.right.y + v.y * m.up.y + v.z * m.at.y + m.pos.y;
    r.z = v.x * m.right.z + v.y * m.up.z + v.z * m.at.z + m.pos.z;
    return r;
}

static inline Struct_8022A220* fn_inmate(Struct_80021F3C* o) {
    return static_cast<Struct_8022586C*>(o)->fn_80225A74();
}

static inline unsigned int fn_buttonBit(const Struct_80029550* pad, int button) {
    int i = pad->unkC != 0 ? pad->unkC[button] : button;
    return 1 << i;
}

static inline bool fn_held(const Struct_80029550* pad, int button) {
    return (pad->unk18 & fn_buttonBit(pad, button)) != 0;
}

static inline bool fn_heldEither(const Struct_80029550* pad, int a, int b) {
    bool held = fn_held(pad, a);
    if (!held) {
        held = fn_held(pad, b);
    }
    return held;
}

// Whether the animations are there
static inline bool fn_isLoaded(const Struct_8001CAB8& anims) {
    return anims.unkCC && anims.unkCD;
}

// Sets the speed of a's animation so that it plays as the player moves at speed
static inline void fn_setStride(Struct_8001C9D4& a, const float& speed) {
    float len = a.unk0 != 0 ? a.unk0->unk8 : 0.0f;
    float rate = 2.0f * speed / len;
    if (a.unk0 != 0) {
        a.unk0->unk14 = rate;
    }
}

// The player part of o (0 if it isn't a player)
static inline Struct_802384A8* fn_playerOf(Struct_80021F3C* o) {
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x71) {
        return 0;
    }
    return static_cast<Struct_802384A8*>(o->unk34);
}

// The player part of the object the script function is called on (0 if it isn't a player)
static inline Struct_802384A8* fn_scriptPlayer(gmThread* a_thread) {
    return fn_playerOf((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
}

inline Struct_800331EC* Struct_802384A8::fn_mover() const {
    return static_cast<Struct_800331EC*>(fn_object()->unk28);
}

// 0x802384A8
Struct_802384A8::Struct_802384A8() : unk424(false), unk488(false), unk548(false), unk554(false) {
    unk5D4 = -1;
    unk3BC = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk8C8 = false;
    unk428 = false;
    unk554 = false;
    unk558 = false;
    unk494 = 10.0f;
    unk490 = 0.0f;
    unk54C = false;
    unk43C = false;
    unk440 = 0.0f;
    unk3D4 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk4A0 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk3E0 = Struct_80007C74(0.0f, 0.7f, 0.5f);
    fn_setIdentity(unk4B0.unk0);
    fn_setIdentity(unk4F0.unk0);
    unk530 = 0;
    unk534 = 0;
    unk54D = false;
    unk54E = true;
    unk498 = 0.0f;
    unk49C = 0.0f;
    unk8B4 = 0;
    unk560 = 0.0f;
    unk564 = -100.0f;
    unk3B0 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk39C = 1;
    unk3A0 = 0;
    unk3A4 = 0.0f;
    unk3A8 = 0.0f;
    unk48C = false;
    unk3AC = false;
    unk568 = 0.0f;
    unk56C = 3.4028235e38f;
    unk8B0 = 0;
}

// 0x80238778
Struct_802384A8::~Struct_802384A8() {
    if (unk8B0 != 0) {
        unk8B0->~Struct_8021F870();
        fn_80095A24(unk8B0);
        unk8B0 = 0;
    }
}

// 0x802388D4
Struct_802384A8* fn_802388D4(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_802384A8* p = (Struct_802384A8*)fn_800959F4(sizeof(Struct_802384A8), 0);
    new (p) Struct_802384A8;
    Struct_802384A8_Data* d = reinterpret_cast<Struct_802384A8_Data*>(data);
    p->fn_vt10(o);
    p->fn_800BEBE8(d, true);
    memset(&p->unk8A8, 0, sizeof(p->unk8A8));
    p->unk8A8.unk0 = true;
    p->unk8A8.unk4 = 0.0f;
    p->unk574 = d->unkC4;
    p->unk578 = d->unkC8;
    p->unk57C = d->unkCC;
    p->unk580 = d->unkD0;
    p->unk584 = d->unkD4;
    p->unk588 = d->unkD8;
    p->unk58C = d->unkDC;
    p->unk590 = d->unkE0;
    p->unk594 = d->unkE4;
    p->unk598 = d->unkE8;
    p->unk59C = d->unkEC;
    p->unk5A0 = d->unkF0;
    p->unk5A4 = d->unkF4;
    p->unk5A8 = d->unkF8;
    p->unk5AC = d->unkFC;
    p->unk5B0 = d->unk100;
    p->unk5B4 = d->unk104;
    p->unk5B8 = d->unk108;
    p->unk5BC = d->unk10C;
    p->unk5C0 = d->unk110;
    p->unk5C4 = d->unk114;
    p->unk5C8 = d->unk118;
    p->unk5CC = d->unk11C;
    p->unk5D0 = d->unk120;
    if (o->unk28 != 0 && o->unk28->fn_vt4C() == 3) {
        o->unk28->fn_vt64(0x409);
    }
    fn_8024135C(lbl_804E6770);
    return p;
}

// 0x80238A78
// Releases it
void Struct_802384A8::fn_vt0C() {
    this->~Struct_802384A8();
    fn_80095A24(this);
}

// 0x80238ABC
// Switches it on: finds the trolley, lays out the places in it, and makes a computer player if
// no pad plays it
bool Struct_802384A8::fn_vt14() {
    bool result = Struct_800BE874::fn_vt14();
    fn_8023A440(unk39C, true);
    Struct_80009DAC* c = fn_object()->unk2C->unk14;
    unk530 = c->unk58;
    unk534 = c->unk5C;
    unk5D4 = fn_object()->fn_80022E30()->fn_8002D820(unk5B4);
    if (unk5D4 >= 0) {
        unk3E0 = fn_object()->unk30->fn_8002B0CC(unk5D4, true);
        unk3E0.x += unk5A8;
        unk3E0.y += unk5AC;
        unk3E0.z += unk5B0;
        unk3E0.y = 0.5f;
    }
    fn_802401E4(2.0943952f, 0.5235988f);
    fn_802401E4(0.0f, 0.0f);
    fn_802401E4(-2.0943952f, -0.5235988f);
    if (!fn_vt48()) {
        unk8B0 = static_cast<Struct_8021F870*>(fn_800959F4(sizeof(Struct_8021F870), 0));
        new (unk8B0) Struct_8021F870;
        Struct_80026CAC owner = fn_object()->unk58;
        unk8B0->fn_80225024(&owner);
        unk8B0->fn_8021F9D4();
    }
    if (unk40.fn_size() > 0) {
        unk55C = unk40 + "run";
    }
    return result;
}

// 0x80238C74
void Struct_802384A8::fn_vt18() {
    Struct_800BE874::fn_vt18();
}

// 0x80238C94
bool Struct_802384A8::fn_80238C94(Struct_8023009C* light) {
    if (fn_8023A418()) {
        return false;
    }
    if (unk39C == 4) {
        return false;
    }
    if (unk42C.unk4 != 0 && unk42C.fn_find(light->fn_owner()->unk58) == -1) {
        return false;
    }
    return true;
}

// 0x80238D5C
// Names its animations
void Struct_802384A8::fn_vt58() {
    unk5D8[0].unk14 = 2;
    unk5D8[0].unk28 = "Idle";
    unk5D8[1].unk14 = 2;
    unk5D8[1].unk28 = "Walk";
    unk5D8[2].unk14 = 2;
    unk5D8[2].unk28 = "Run";
    unk5D8[3].unk14 = 2;
    unk5D8[3].unk28 = "Turn";
    unk5D8[4].unk14 = 8;
    unk5D8[4].unk28 = "PullSheetLeft";
    unk5D8[4].unk18 = 0.15f;
    unk5D8[4].unk1C = 0.15f;
    unk5D8[5].unk14 = 8;
    unk5D8[5].unk28 = "PullSheetRight";
    unk5D8[5].unk18 = 0.15f;
    unk5D8[5].unk1C = 0.15f;
    unk5D8[6].unk14 = 8;
    unk5D8[6].unk28 = "WindupDashLeadin";
    unk5D8[6].unk18 = 0.15f;
    unk5D8[6].unk1C = 0.15f;
    unk5D8[7].unk14 = 2;
    unk5D8[7].unk28 = "WindupDashIdle";
    unk5D8[8].unk14 = 2;
    unk5D8[8].unk28 = "WindupDashRun";
    unk5D8[9].unk14 = 8;
    unk5D8[9].unk28 = "WindupDashBumped";
    unk5D8[9].unk18 = 0.1f;
    unk5D8[9].unk1C = 0.15f;
    unk5D8[10].unk14 = 8;
    unk5D8[10].unk28 = "InmateRelease";
    unk5D8[10].unk18 = 0.15f;
    unk5D8[10].unk1C = 0.15f;
    unk5D8[11].unk14 = 8;
    unk5D8[11].unk28 = "CaptureIntro";
    unk5D8[11].unk18 = 0.15f;
    unk5D8[11].unk1C = 0.15f;
    unk5D8[12].unk14 = 2;
    unk5D8[12].unk28 = "CaptureIdle";
    unk5D8[13].unk14 = 8;
    unk5D8[13].unk28 = "ConfinementLand";
    unk5D8[13].unk18 = 0.15f;
    unk5D8[13].unk1C = 0.15f;
    unk5D8[14].unk14 = 2;
    unk5D8[14].unk28 = "ConfinementIdle";
}

// 0x80238F80
void Struct_802384A8::fn_vt2C(float dt) {
    unk3A4 += dt;
    unk560 += dt;
    fn_8023BE34(dt);
    if (unk39C != 1 && unk39C != 0) {
        fn_mover()->fn_vt54(0);
    }
    switch (unk39C) {
    case 1: {
        // Not used (something here compiles to nothing in the original; that it's this is a guess)
        float bump = fabsf(unk490);
    }
    case 2:
    case 5:
    default:
        if (unk43C) {
            unk440 += dt;
            float slowing = fn_length(fn_8023D860()) < fn_length(unk3D4) &&
                            fn_length(fn_8023D860()) < 4.0f;
            if (unk440 > 0.5f || slowing) {
                fn_8023C818(false);
            }
        }
        fn_8023A64C(dt);
        fn_8023D660(dt);
        if (unk454.unk4 != 0 && fn_80239A50()) {
            fn_8023A0DC(1);
        }
        break;
    case 0:
        fn_8023BB78(dt);
        break;
    case 3:
        if (unk454.unk4 != 0) {
            fn_8023A0DC(1);
        }
        fn_8023BB7C(dt);
        break;
    case 6:
        if (!unk554) {
            fn_8023A440(1, false);
        }
        break;
    case 4:
        break;
    }
    fn_8023C054(dt);
}

// 0x8023944C
void Struct_802384A8::fn_8023944C(const Struct_80026CAC* h, float speed) {
    Struct_800331EC* mover = fn_mover();
    if (h != 0) {
        fn_800DA790(fn_object(), "OnPlayerGrabbed");
        fn_8023A440(3, false);
        unk40C = *h;
    } else {
        fn_8023A440(4, false);
        unk40C.unk0 = 0;
        if (mover != 0) {
            Struct_80007C74 v(0.0f, -speed, 0.0f);
            mover->fn_vt128(&v);
        }
    }
    if (mover != 0) {
        mover->fn_vt114(unk40C.unk0 == 0);
    }
}

// 0x80239548
Struct_80007C74 Struct_802384A8::fn_80239548() {
    Struct_80007C74 p = fn_802396E8();
    RwMatrixTag& m = fn_object()->unk6C->unk10;
    p.y += 0.2f;
    Struct_80007C74 forward(m.at);
    fn_normalize(forward);
    p -= forward * 0.7f;
    return p;
}

// 0x802396E8
Struct_80007C74 Struct_802384A8::fn_802396E8() {
    Struct_80007C74 pos(fn_object()->unk6C->unk10.pos);
    return pos;
}

// 0x8023970C
bool Struct_802384A8::fn_8023970C() {
    if (unk428 || fn_8023A418() || unk39C == 4) {
        return false;
    }
    return true;
}

// 0x80239764
Struct_80007C74 Struct_802384A8::fn_80239764() {
    fn_80239810();
    Struct_80007C74 p(fn_object()->unk6C->unk10.pos);
    const Struct_802350B4_Mark& mark = fn_802403B4()->fn_80225E2C()->fn_80235904(&p);
    Struct_80007C74 pos(mark.unk0);
    unk538 = Struct_802350B4_Mark(mark.unk0, mark.unkC);
    unk548 = true;
    return pos;
}

// 0x80239810
void Struct_802384A8::fn_80239810() {
    if (unk548) {
        fn_802403B4()->fn_80225E2C()->fn_80235940(unk538);
        unk548 = false;
    }
    unk54C = false;
}

// 0x80239864
void Struct_802384A8::fn_80239864(Struct_8023009C* light, bool add) {
    bool had = unk42C.unk4 != 0;
    if (add) {
        if (unk42C.unk4 == 0) {
            unk564 = unk560;
        }
        if (unk42C.fn_find(light->fn_owner()->unk58) == -1) {
            unk42C.fn_80009A94(light->fn_owner()->unk58);
        }
    } else {
        unsigned int i = unk42C.fn_find(light->fn_owner()->unk58);
        if (i != -1) {
            unk42C.fn_eraseOrdered(i);
        }
    }
    if (unk8B0 != 0) {
        if (!had && unk42C.unk4 != 0) {
            unk8B0->fn_80221ABC(true);
        } else if (had && unk42C.unk4 != 0) {
            unk8B0->fn_80221ABC(false);
        }
    }
    if (fn_80239A50()) {
        fn_8023A0DC(1);
    }
}

// 0x80239A50
bool Struct_802384A8::fn_80239A50() {
    return unk42C.unk4 != 0 ? fn_80239CF8() > unk5A0 : false;
}

// 0x80239AA0
Struct_80007C74 Struct_802384A8::fn_80239AA0() {
    return unk3E0;
}

// 0x80239ABC
Struct_80007C74 Struct_802384A8::fn_80239ABC() {
    Struct_80007C74 trolley = fn_80239AA0();
    return fn_toWorld(fn_object()->unk6C->unk10, trolley);
}

// 0x80239B40
bool Struct_802384A8::fn_80239B40() {
    return unk464.unk4 != 0;
}

// 0x80239B54
bool Struct_802384A8::fn_80239B54() {
    return unk488;
}

// 0x80239B5C
void Struct_802384A8::fn_80239B5C(bool on) {
    Struct_80009DAC* c = fn_object()->unk2C->unk14;
    if (on) {
        if (!fn_8019CF28(fn_object(), unk530, unk534, 0)) {
            unk54E = false;
            unk54D = true;
        } else {
            unk54E = true;
            unk54D = false;
        }
    } else {
        unk54E = false;
        unk54D = false;
        c->unk58 = 0x100;
        c->unk5C = 0;
    }
}

// 0x80239BF0
float Struct_802384A8::fn_80239BF0() {
    return fn_800BF968(0, true, unk150);
}

// 0x80239C1C
void Struct_802384A8::fn_80239C1C() {
    if (unk8C8) {
        return;
    }
    if (fn_isLoaded(unk68)) {
        fn_setStride(unk5D8[1], unk598);
        fn_setStride(unk5D8[2], unk59C);
        fn_setStride(unk5D8[8], unk59C);
        unk8C8 = true;
    }
}

// 0x80239CF8
float Struct_802384A8::fn_80239CF8() {
    return unk560 - unk564;
}

// 0x80239D08
bool Struct_802384A8::fn_80239D08() {
    if (unk454.unk4 != 0 || unk464.unk4 != 0) {
        return false;
    }
    if (unk42C.unk4 != 0 && unk560 - unk564 < unk5A0) {
        return false;
    }
    if (fn_8023A3C0()) {
        return false;
    }
    return !(sqrtf(fn_mover()->fn_vt100()->fn_lengthSq()) > 1.5f);
}

// 0x80239EBC
Struct_80031DC8_Matrix Struct_802384A8::fn_80239EBC(bool keepLocal) {
    if (unk5D4 >= 0) {
        RpHAnimHierarchy* h = fn_object()->unk30->Struct_8001BF64::unk4;
        Struct_80104D88_Matrix m(reinterpret_cast<RwMatrixTag*>(fn_8032C22C(h))[unk5D4]);
        if (!keepLocal) {
            fn_800953D0(&m.unk0, &fn_object()->unk6C->unk10);
        }
        return m.unk0;
    }
    return fn_object()->unk6C->unk10;
}

// 0x8023A0DC
void Struct_802384A8::fn_8023A0DC(int how) {
    if ((unk454.unk4 == 0 && unk464.unk4 == 0) || how >= 2 || how < 0) {
        return;
    }
    for (unsigned int i = 0; i < unk464.unk4; i++) {
        Struct_802384A8_Slot& s = unk464[i];
        Struct_80021F3C* j = fn_deref<Struct_80021F3C>(s.unk18);
        s.unk18.unk0 = 0;
        fn_inmate(j)->fn_8022B6B4();
        Struct_8022A220* part = fn_inmate(j);
        part->fn_8022AF44(fn_object(), how == 1, false);
        unk444.fn_80009A94(s);
    }
    unk464.fn_resize(0);
    for (unsigned int i = 0; i < unk454.unk4; i++) {
        Struct_802384A8_Slot& s = unk454[i];
        Struct_80021F3C* j = fn_deref<Struct_80021F3C>(s.unk18);
        s.unk18.unk0 = 0;
        Struct_8022A220* part = fn_inmate(j);
        part->fn_8022AF44(fn_object(), how == 1, true);
        unk444.fn_80009A94(s);
    }
    unk454.fn_resize(0);
    fn_80241484(fn_object(), "OnInmatesEvicted", how == 1);
}

// 0x8023A3C0
bool Struct_802384A8::fn_8023A3C0() {
    return unk43C && unk440 > 0.0f;
}

// 0x8023A3EC
bool Struct_802384A8::fn_8023A3EC(const Struct_80026CAC* h) {
    return unk40C == *h || unk39C == 3;
}

// 0x8023A418
bool Struct_802384A8::fn_8023A418() {
    return unk40C.unk0 != 0 || unk39C == 3;
}

// 0x8023A440
// Changes its state (again, if force)
void Struct_802384A8::fn_8023A440(int state, bool force) {
    if (state != unk39C || force) {
        switch (unk39C) {
        case 0: {
            Struct_800331EC* mover = fn_mover();
            mover->fn_vt64(0x409);
            mover->fn_vt98(0.0f);
            mover->fn_vt54(0);
            break;
        }
        case 4:
            unk54C = true;
            break;
        case 2:
            fn_800DA790(fn_object(), "OnEndWindUp");
            break;
        }
        Struct_800331EC* mover = fn_mover();
        switch (state) {
        case 0:
            mover->fn_vt64(0x400);
            mover->fn_vt98(unk5D8[2].unk0 != 0 ? unk5D8[2].unk0->unk14 : 0.0f);
            mover->fn_vt54(0);
            break;
        case 3:
            fn_80240F74(11);
            break;
        case 4:
            mover->fn_vt12C();
            fn_80241484(fn_object(), "OnEnterContainment", unk538.unk0);
            unk3A0 = 0;
            break;
        case 2:
            fn_800DA790(fn_object(), "OnStartWindUp");
            fn_80240F74(6);
            Struct_8021F870::fn_8021FFD4();
            break;
        }
        if (unk43C && state != 1) {
            fn_8023C818(false);
        }
        unk3A4 = 0.0f;
        unk39C = state;
    }
}

// 0x8023A64C
void Struct_802384A8::fn_8023A64C(float dt) {
    bool stop = false;
    unk4A0 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    if (unk490 > 0.0f) {
        stop = true;
        if (sqrtf(fn_8023D860().fn_lengthSq()) < 0.5f) {
            unk490 = 0.0f;
        }
    }
    if (unk554) {
        switch (unk550) {
        case 4:
        case 5:
        case 10:
            stop = true;
            break;
        }
    }
    Struct_800331EC* mover = fn_mover();
    if (stop) {
        mover->fn_vt54(0);
    } else if (unk148 >= 0) {
        fn_8023A8CC(dt);
    } else if (unk8A8.unk4 <= 0.0f) {
        if (unk8A8.unk0) {
            fn_800C0580(mover);
        }
        fn_8024066C(dt);
        unk8A8.unk0 = unk8B0->fn_80220210();
        if (unk8A8.unk0) {
            fn_800BFA38(mover,
                        true, -1.0f);
            if (unk310.unkC) {
                unk8B0->fn_80220334();
            }
        }
    } else {
        unk8A8.unk4 -= dt;
    }
}

// 0x8023A8CC
// Steers it with its pad, the way its camera looks
void Struct_802384A8::fn_8023A8CC(float dt) {
    Struct_800331EC* mover = fn_mover();
    Struct_8010BFDC* view = fn_view(unk14C);
    Struct_80023FF8* camera = view != 0 ? view->fn_8010C1A0() : 0;
    Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
    if (pad != 0) {
        if (camera != 0) {
            float scale;
            float x = pad->fn_80029FFC(0) / 127.0f;
            float y = pad->fn_80029FFC(1) / 127.0f;
            RwMatrixTag* m = RwFrameGetLTM(camera->unk6C);
            Struct_80007C74 forward(m->at);
            Struct_80007C74 right(m->right);
            Struct_80007C74 dir(0.0f, 0.0f, 0.0f);
            Struct_80007C74 flat;
            flat = forward;
            flat.y = 0.0f;
            fn_normalize(flat);
            flat *= -y;
            dir += flat;
            flat = right;
            flat.y = 0.0f;
            fn_normalize(flat);
            flat *= -x;
            dir += flat;
            dir *= fn_8023D8FC();
            unk4A0 = dir;
            scale = unk68.unkD4;
            float speed = scale * fn_length(dir);
            if (speed > scale * fn_8023D8FC()) {
                speed = scale * fn_8023D8FC();
            }
            if (speed < fn_8023D8FC() / 10.0f) {
                speed = 0.0f;
            }
            fn_normalize(dir);
            mover->fn_vt98(speed);
            if (speed > 1.0e-6f) {
                mover->fn_vt8C(&dir);
                if (unk39C == 2) {
                    mover->fn_vt54(2);
                } else {
                    mover->fn_vt54(1);
                }
            } else {
                mover->fn_vt54(0);
            }
            if (fn_justPressed(pad, 'h')) {
                fn_8023C3A4();
            } else if (fn_8023C8D0() && unk488) {
                fn_8023C3A4();
            }
            fn_8023C5DC(dt, fn_heldEither(pad, 'i', 'j'));
        }
    } else {
        mover->fn_vt54(0);
    }
}

// 0x8023B12C
// Looks for a dock, and docks at it
void Struct_802384A8::fn_8023B12C(float dt) {
    if (unk39C != 1 && unk39C != 6) {
        unk424 = false;
        return;
    }
    Struct_80225C48* manager = fn_802403B4();
    Struct_80007C74 pos = fn_802396E8();
    Struct_802350B4_Home dock = manager->fn_80225E2C()->fn_8023585C(&pos);
    float dist = fn_flatDistance(pos, dock.unk0);
    if (dist < unk574) {
        unk410 = dock;
        unk424 = true;
    } else if (unk424 && dist > 0.08f + unk574) {
        unk424 = false;
    }
    if (!fn_isZero(unk3B0)) {
        fn_8023BAB8(dt);
        return;
    }
    if (unk444.unk4 == 0 || unk39C == 2 || fn_8023A3C0()) {
        return;
    }
    bool docking = false;
    if (unk424) {
        bool slow = fn_length(unk4A0) <= unk578;
        bool force = fn_8023C8D0();
        if (slow || force) {
            docking = true;
            fn_8023B6B0(dt, force, &pos, &dock);
        }
    }
    if (unk568 > 0.0f) {
        if (unk424) {
            if (!unk488) {
                unk568 -= dt;
                if (unk568 <= 0.0f) {
                    float d = fn_flatDistance(unk410.unk0, Struct_80007C74(fn_object()->unk6C->unk10.pos));
                    if (d < 0.05f + unk56C) {
                        unk568 = 0.3f;
                        unk56C = d;
                    } else {
                        unk568 = 0.0f;
                    }
                }
            }
        } else {
            unk568 = 0.0f;
        }
    }
    if (!docking) {
        unk3A8 = 0.0f;
    }
}

// 0x8023B6B0
void Struct_802384A8::fn_8023B6B0(float dt, bool force, const Struct_80007C74* pos,
                                  const Struct_802350B4_Home* dock) {
    Struct_80026CAC h = fn_80237FDC<Struct_80026CAC, void*>(
        static_cast<Struct_800CB2A0*>(lbl_804E67C8)->unk18C, &dock->unk0, 0, 0);
    Struct_80021F3C* o = fn_object();
    if (!(h == o->unk58)) {
        return;
    }
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    Struct_80009DAC* c = o->unk2C->unk14;
    if (unk3A8 >= 0.1f || force) {
        unk3A8 = 0.1f;
        RwMatrixTag& m = fn_object()->unk6C->unk10;
        Struct_80007C74 spot = dock->unk0;
        spot.x += 0.05f + c->unk3C.x;
        Struct_80007C74 d = spot - m.pos;
        d.y = 0.0f;
        if (fn_length(d) > 0.05f) {
            mover->fn_vt118(&d, false);
        } else {
            Struct_80007C74 n(fn_object()->unk6C->unk10.at);
            fn_normalize(n);
            float side = n.z < 0.0f ? -1.0f : 1.0f;
            fn_8019C114(fn_object(), Struct_80007C74(0.0f, 0.0f, side),
                        Struct_80007C74(0.0f, 1.0f, 0.0f));
            unk474 = *dock;
            unk488 = true;
            unk48C = false;
        }
        mover->fn_vtB0(0.0f);
        mover->fn_vt12C();
        mover->fn_vt54(0);
    } else {
        unk3A8 += dt;
    }
}

// 0x8023BAB8
// Stops moving against the push from another player
void Struct_802384A8::fn_8023BAB8(float dt) {
    Struct_800331EC* mover = fn_mover();
    if (mover->fn_vt50() == 1) {
        Struct_80007C74* t = mover->fn_vt80();
        if (fn_dot(Struct_80007C74(*t), unk3B0) < 0.0f) {
            mover->fn_vt54(2);
        }
    }
    unk3B0 = Struct_80007C74(0.0f, 0.0f, 0.0f);
}

// 0x8023BB78
void Struct_802384A8::fn_8023BB78(float dt) {
}

// 0x8023BB7C
void Struct_802384A8::fn_8023BB7C(float dt) {
    if (unk454.unk4 != 0) {
        fn_8023A0DC(1);
    }
    fn_mover()->fn_vt54(0);
}

// 0x8023BBD4
void Struct_802384A8::fn_8023BBD4(float dt) {
    Struct_800331EC* mover = fn_mover();
    if ((unk39C == 1 || unk39C == 2) && !unk54E && !unk54D && mover->fn_vt104() && !fn_invincible()) {
        fn_80239B5C(true);
    }
    if (!unk54E && (fn_invincible() || unk54D)) {
        Struct_80225C48* manager = fn_802403B4();
        Struct_80021F3C* t = fn_getObject(manager->fn_80225E2C()->fn_80235F10());
        Struct_80009DAC* tc = t->unk2C->unk14;
        Struct_80009DAC* c = fn_object()->unk2C->unk14;
        float depth = (tc->unk30.z + tc->unk3C.z) - (c->unk30.z - c->unk3C.z);
        if (depth > 0.0f) {
            mover->fn_vt118(&(Struct_80007C74(0.0f, 0.0f, 1.0f) * fabsf(depth)), true);
        }
    }
    if (unk54D) {
        Struct_80007C74 hit(0.0f, 0.0f, 0.0f);
        if (fn_8019CF28(fn_object(), unk530, unk534, &hit)) {
            unk54E = true;
            unk54D = false;
        } else {
            fn_80240458(dt, &hit);
        }
    }
}

// 0x8023BE34
void Struct_802384A8::fn_8023BE34(float dt) {
    if (unk498 > 0.0f) {
        unk498 -= dt;
    }
    if (unk49C > 0.0f) {
        unk49C -= dt;
    }
    fn_8023C21C();
    fn_800FCFA0(&unk494, 10.0f, 10.0f * dt);
    fn_8023BBD4(dt);
    if (unk54C) {
        if (unk548) {
            if (unk54E) {
                float d = sqrtf((fn_vector(fn_object()->unk6C->unk10.pos) - unk538.unk0).fn_lengthSq());
                if (d > 0.3f) {
                    fn_80239810();
                }
            }
        } else {
            unk54C = false;
        }
    }
}

// 0x8023C054
void Struct_802384A8::fn_8023C054(float dt) {
    unk68.fn_8001CE00(fn_object()->unk30);
    fn_80240BDC();
    unk68.fn_8001CE54();
    unk3D4 = fn_8023D860();
    fn_802403B4()->fn_80225E2C()->fn_80235D20(fn_object());
    fn_vt70(dt);
    fn_800BEE7C(false, dt);
    fn_80240098();
    bool nearDock = unk424;
    bool docked = unk488;
    fn_8023B12C(dt);
    if (nearDock != unk424) {
        if (unk424) {
            fn_80241984(fn_object(), "OnDockingAreaEntered", unk410.unk0, unk410.unkC);
        } else {
            fn_800DA790(fn_object(), "OnDockingAreaExited");
        }
    }
    if (unk48C) {
        unk488 = false;
    }
    unk48C = true;
    if (docked != unk488) {
        if (unk488) {
            fn_80241984(fn_object(), "OnDockingSnapped", unk474.unk0, unk474.unkC);
        } else {
            fn_800DA790(fn_object(), "OnDockingUnsnapped");
        }
    }
    fn_8024093C(dt);
    unk3BC = unk3C8;
    unk3C8 = Struct_80007C74(0.0f, 0.0f, 0.0f);
}

// 0x8023C21C
// Takes in the inmates that have arrived
void Struct_802384A8::fn_8023C21C() {
    for (unsigned int i = 0; i < unk464.unk4;) {
        Struct_802384A8_Slot& s = unk464[i];
        Struct_8022A220* j = fn_inmate(fn_deref<Struct_80021F3C>(s.unk18));
        if (j->unk28 == 4) {
            i++;
        } else {
            unk454.fn_80009A94(s);
            unk464.fn_removeAt(i);
        }
    }
}

// 0x8023C3A4
void Struct_802384A8::fn_8023C3A4() {
    if (!unk488 && unk424 && unk444.unk4 != 0) {
        unk568 = 0.3f;
        unk56C = fn_flatDistance(unk410.unk0, fn_vector(fn_object()->unk6C->unk10.pos));
    } else if (!(unk498 > 0.0f)) {
        unk498 = 0.2f;
        if (unk488) {
            fn_8023C970();
            if (fn_8023C8D0()) {
                unk568 = 0.0f;
            }
        } else if (unk424 && unk444.unk4 == 0) {
            fn_8023C8E8(&unk410, 3);
        } else if (unk454.unk4 != 0) {
            unsigned int n = fn_8023CF0C();
            if (n != 0) {
                fn_80241484(fn_object(), "OnPrimaryButtonPressedInmateReleased", (int)n);
            } else {
                fn_800DA790(fn_object(), "OnPrimaryButtonPressedNoResponse");
            }
        } else {
            fn_800DA790(fn_object(), "OnPrimaryButtonPressedNoResponse");
        }
    }
}

// 0x8023C5DC
// Winds up while the button's held, and dashes when it's let go
void Struct_802384A8::fn_8023C5DC(float dt, bool held) {
    if (!unk43C) {
        if (unk39C == 2) {
            if (held) {
                return;
            }
        } else if (!held) {
            return;
        }
        if (held) {
            fn_8023C818(false);
            fn_8023A440(2, false);
        } else {
            Struct_80007C74 forward(fn_object()->unk6C->unk10.at);
            fn_normalize(forward);
            float speed = fn_lerp(0.0f, unk584, fn_8023C89C());
            Struct_800331EC* mover = fn_mover();
            Struct_80007C74 v = forward * speed;
            mover->fn_vt128(&v);
            fn_8023C818(true);
            fn_8023A440(1, false);
        }
    }
}

// 0x8023C818
void Struct_802384A8::fn_8023C818(bool dashing) {
    if (unk43C != dashing) {
        if (dashing) {
            fn_800DA790(fn_object(), "OnDashStart");
        } else {
            fn_800DA790(fn_object(), "OnDashEnd");
        }
        unk440 = 0.0f;
        unk43C = dashing;
    }
}

// 0x8023C89C
float Struct_802384A8::fn_8023C89C() {
    if (unk39C != 2) {
        return 0.0f;
    }
    float t = unk3A4 / unk580;
    return lbl_804E5FB0 < t ? lbl_804E5FB0 : t;
}

// 0x8023C8D0
bool Struct_802384A8::fn_8023C8D0() {
    return unk568 > 0.0f;
}

// 0x8023C8E8
// Tells the script an inmate couldn't be collected
void Struct_802384A8::fn_8023C8E8(const Struct_802350B4_Home* dock, int reason) {
    fn_802403B4();
    fn_80241984(fn_object(), "OnPrimaryButtonPressedCannotCollectInmate", reason,
                *dock->unk10.fn_get());
}

// 0x8023C970
bool Struct_802384A8::fn_8023C970() {
    Struct_80225C48* manager = fn_802403B4();
    if (unk444.unk4 == 0) {
        if (fn_vt48()) {
            fn_8023C8E8(&unk474, 3);
        }
        return false;
    }
    Struct_80026CAC h = manager->fn_80225E2C()->fn_802359CC(
        reinterpret_cast<const RwV3d*>(&unk474.unk0), false, true);
    if (h.unk0 == 0) {
        if (fn_vt48()) {
            fn_8023C8E8(&unk474, 2);
        } else {
            return false;
        }
    } else {
        Struct_80021F3C* j = fn_deref<Struct_80021F3C>(h);
        float height, x, z;
        x = unk3E0.x;
        z = unk3E0.z;
        height = 2.0f * fn_object()->unk2C->unk14->unk3C.y;
        Struct_802384A8_Slot& s = unk444.unk0[unk444.unk4 - 1];
        s.unk18 = h;
        unk464.fn_80009A94(s);
        unk444.unk4--;
        fn_inmate(j)->fn_8022A7F0(fn_object()->unk58, Struct_80007C74(x, height, z),
                                     Struct_80007C74(x, 0.15f, z), s.unk0);
        fn_inmate(j)->unkCC = Struct_80026CAC(fn_object()->unk58);
        Struct_802350B4_Home home = fn_inmate(j)->unk8C;
        fn_80241484(fn_object(), "OnPrimaryButtonPressedInmateCollected", *home.unk10.fn_get());
        if (unk8B0 != 0) {
            unk8B0->fn_802201A0();
        }
    }
    RwMatrixTag& m = fn_object()->unk6C->unk10;
    Struct_80007C74 pos(m.pos);
    Struct_80007C74 n(m.at);
    fn_normalize(n);
    if (fn_8018D2C8(n.x, n.z, unk474.unk0.x - pos.x, unk474.unk0.z - pos.z) < 0.0f) {
        fn_80240F74(4);
    } else {
        fn_80240F74(5);
    }
    fn_8023A440(6, false);
    return true;
}

// Where p's trolley is in the world (fn_80239ABC, without the copy)
static inline Struct_80007C74 fn_trolleyInWorld(Struct_802384A8* p) {
    const Struct_80007C74& trolley = p->fn_80239AA0();
    return fn_toWorld(p->fn_object()->unk6C->unk10, trolley);
}

// 0x8023CDF4
// Whether the springpad o will take inmates from it
bool Struct_802384A8::fn_8023CDF4(Struct_80021F3C* o) {
    if (unk3FC.fn_find(o->unk58) != -1) {
        return true;
    }
    Struct_80007C74 p = fn_trolleyInWorld(this);
    return static_cast<Struct_80226574*>(o)->fn_802267B4()->fn_80243BF0(&p);
}

// Whether h is a handle to nothing
static inline bool fn_isNull(Struct_80026CAC h) {
    return h.unk0 == 0;
}

// 0x8023CF0C
// Lets all its inmates go at the nearest springpad; how many there were
unsigned int Struct_802384A8::fn_8023CF0C() {
    Struct_80225C48* manager = fn_802403B4();
    if (unk454.unk4 == 0) {
        return 0;
    }
    Struct_80007C74 pos = fn_802396E8();
    Struct_80026CAC h = manager->fn_80225E2C()->fn_80235C04(&pos);
    if (fn_isNull(h)) {
        return 0;
    }
    Struct_80021F3C* target = fn_deref<Struct_80021F3C>(h);
    if (!fn_8023CDF4(target)) {
        return 0;
    }
    float step = static_cast<Struct_80226574*>(target)->fn_802267B4()->unk1A0;
    int n = 0;
    for (unsigned int i = 0; i < unk454.unk4; i++) {
        Struct_802384A8_Slot& s = unk454[i];
        Struct_80021F3C* j = fn_deref<Struct_80021F3C>(s.unk18);
        s.unk18.unk0 = 0;
        unk444.fn_80009A94(s);
        fn_inmate(j)->fn_8022AB9C(fn_object()->unk58, h, s.unkC, i * step);
        n++;
    }
    unk454.fn_resize(0);
    fn_80240F74(10);
    return n;
}

// The unit vector along v (or 0), taking its own copy
static inline Struct_80007C74 fn_unit(Struct_80007C74 v) {
    float len = sqrtf(v.fn_lengthSq());
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v *= 1.0f / len;
    }
    return v;
}

// 0x8023D27C
// Gets pushed along dir (or back into the yard, if pushed against a wall)
void Struct_802384A8::fn_8023D27C(float dt, const Struct_80007C74* dir) {
    Struct_800331EC* mover = fn_mover();
    Struct_80007C74 push(dir->x, dir->y, dir->z);
    unk3C8 = push;
    if (!fn_isZero(unk3BC) &&
        unk3BC.x * unk4F0.unk0.pos.x + unk3BC.y * unk4F0.unk0.pos.y +
                unk3BC.z * unk4F0.unk0.pos.z <= 0.0f) {
        RwMatrixTag& m = fn_object()->unk6C->unk10;
        const RwV3d& p = fn_802403B4()->fn_80225E2C()->fn_80235F74();
        push = fn_unit(Struct_80007C74(p.x - m.pos.x, p.y - m.pos.y, p.z - m.pos.z));
        unk3C8 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    }
    unk3B0 = push;
    fn_normalize(unk3B0);
    unk3B0 *= 2.5f;
    Struct_80007C74 step = unk3B0 * dt;
    mover->fn_vt118(&step, false);
}

// 0x8023D660
void Struct_802384A8::fn_8023D660(float dt) {
    unk3FC.fn_resize(0);
    for (Struct_8000A0B4* c = fn_object()->unk2C->unk14->fn_8000A0B4(); c != 0; c = c->unk2C) {
        Struct_80026CAC h = fn_8019CCF4(c, &fn_object()->unk58);
        if (unk3EC.fn_find(h) == -1) {
            Struct_80021F3C* t = fn_getObject(h);
            if (t != 0) {
                if (t->fn_vt44() == 0x71) {
                    fn_8023D948(dt, t);
                } else if (t->fn_vt44() == 0x74) {
                    fn_8023E3A4(dt, t);
                } else if (t->fn_vt44() == 0x73) {
                    fn_8023E9BC(dt, t);
                }
            }
            unk3EC.fn_80009A94(h);
        }
    }
}

// 0x8023D860
// How fast it is going
Struct_80007C74 Struct_802384A8::fn_8023D860() {
    Struct_800331EC* const mover = fn_mover();
    Struct_80007C74* a = mover->fn_vt100();
    Struct_80007C74* b = mover->fn_vtFC();
    return Struct_80007C74(b->x + a->x, b->y + a->y, b->z + a->z);
}

// 0x8023D8FC
// The speed it runs at
float Struct_802384A8::fn_8023D8FC() {
    float k = fn_800BF968(0, true, unk150);
    float scale = fn_lerp(1.2f, 0.8f, k);
    return scale * unk144;
}

// Passes the bump on to the other player, the direction turned round
static inline void fn_hitBack(Struct_802384A8* p, float speed, Struct_80007C74 dir, const Struct_80007C74* forward,
                              bool dashing, Struct_802384A8* by, bool byDashing) {
    p->fn_8023F1FC(speed, &dir, forward, dashing, by, byDashing);
}

// 0x8023D948
// Bumps into another player
void Struct_802384A8::fn_8023D948(float dt, Struct_80021F3C* t) {
    bool dashing = fn_8023A3C0();
    bool otherDashing = static_cast<Struct_802263E0*>(t)->fn_80226554()->fn_8023A3C0();
    if (!dashing && !otherDashing) {
        if (unk424) {
            bool nearer = false;
            if (fn_isZero(unk3B0)) {
                Struct_802384A8* other = static_cast<Struct_802263E0*>(t)->fn_80226554();
                if (!fn_isZero(other->unk3B0)) {
                    nearer = true;
                } else {
                    Struct_80007C74 otherPos(t->unk6C->unk10.pos);
                    Struct_80007C74 pos(fn_object()->unk6C->unk10.pos);
                    float oz = unk410.unk0.z - otherPos.z;
                    float z = unk410.unk0.z - pos.z;
                    float ox = unk410.unk0.x - otherPos.x;
                    float x = unk410.unk0.x - pos.x;
                    nearer = x * x + z * z <= ox * ox + oz * oz;
                }
            }
            bool moving = fn_mover()->fn_vt50() == 1 || unk424;
            if (nearer && moving) {
                Struct_80007C74 d = fn_vector(t->unk6C->unk10.pos) -
                                    fn_vector(fn_object()->unk6C->unk10.pos);
                d.y = 0.0f;
                if (!fn_isZero(d)) {
                    static_cast<Struct_802263E0*>(t)->fn_80226554()->fn_8023D27C(dt, &d);
                }
            }
        }
    } else {
        float speed = sqrtf(fn_8023D860().fn_lengthSq());
        float otherSpeed = sqrtf(
            static_cast<Struct_802263E0*>(t)->fn_80226554()->fn_8023D860().fn_lengthSq());
        Struct_80007C74 pos(fn_object()->unk6C->unk10.pos);
        RwMatrixTag& om = static_cast<Struct_802263E0*>(t)->fn_80226554()->fn_object()->unk6C->unk10;
        Struct_80007C74 dir = fn_vector(om.pos) - pos;
        dir.y = 0.0f;
        fn_normalize(dir);
        Struct_80007C74 forward(fn_object()->unk6C->unk10.at);
        forward.y = 0.0f;
        fn_normalize(forward);
        Struct_80007C74 otherForward(t->unk6C->unk10.at);
        otherForward.y = 0.0f;
        fn_normalize(otherForward);
        if (!fn_isZero(dir)) {
            Struct_802384A8* other = static_cast<Struct_802263E0*>(t)->fn_80226554();
            fn_8023F1FC(speed, &dir, &forward, dashing,
                        static_cast<Struct_802263E0*>(t)->fn_80226554(), otherDashing);
            fn_hitBack(other, otherSpeed, -dir, &otherForward, otherDashing, this, dashing);
            other->unk3EC.fn_80009A94(Struct_80026CAC(fn_object()->unk58));
        }
    }
}

// The inmate h is a handle to (0 if it's freed or something else)
static inline Struct_80021F3C* fn_inmateOf(Struct_80026CAC h) {
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0 && o->fn_vt44() == 0x74) {
        return o;
    }
    return 0;
}

// 0x8023E3A4
// Bumps into an inmate (and those it's touching)
void Struct_802384A8::fn_8023E3A4(float dt, Struct_80021F3C* t) {
    if (!fn_inmate(t)->fn_8022B70C()) {
        return;
    }
    Struct_80007C74 pos = fn_802396E8();
    Struct_80007C74 forward(fn_object()->unk6C->unk10.at);
    forward.y = 0.0f;
    fn_normalize(forward);
    float speed = sqrtf(fn_8023D860().fn_lengthSq());
    fn_8023EA80(dt, speed, t, &pos, &forward);
    Struct_80009A94<Struct_80026CAC> seen;
    Struct_80009A94<Struct_80026CAC> queue;
    seen.fn_80009A94(t->unk58);
    Struct_80021F3C* cur = t;
    while (cur != 0) {
        for (Struct_8000A0B4* c = cur->unk2C->unk14->fn_8000A0B4(); c != 0; c = c->unk2C) {
            Struct_80026CAC h = fn_8019CCF4(c, &cur->unk58);
            Struct_80021F3C* n = fn_inmateOf(h);
            if (n != 0 && seen.fn_find(h) == -1) {
                fn_8023EA80(dt, speed, n, &pos, &forward);
                if (queue.fn_find(h) == -1) {
                    queue.fn_80009A94(h);
                }
                seen.fn_80009A94(h);
            }
        }
        if (queue.unk4 == 0) {
            break;
        }
        cur = fn_deref<Struct_80021F3C>(queue[queue.unk4 - 1]);
        queue.unk4--;
    }
}

// 0x8023E9BC
// Notes a springpad it has touched
void Struct_802384A8::fn_8023E9BC(float dt, Struct_80021F3C* t) {
    if (unk3FC.fn_find(t->unk58) == -1) {
        unk3FC.fn_80009A94(t->unk58);
    }
}

static inline float fn_linear(float v, float scale, float add) {
    return v * scale + add;
}

// v times k times dt
static inline Struct_80007C74 fn_scaled(const Struct_80007C74& v, float k, float dt) {
    float x = v.x * k;
    float y = v.y * k;
    float z = v.z * k;
    return Struct_80007C74(x * dt, y * dt, z * dt);
}

// The larger of the two
static inline float fn_max(float a, float b) {
    return b > a ? b : a;
}

// Sets v's members
static inline void fn_set(Struct_80007C74* v, float x, float y, float z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

// out = a + b
static inline void fn_setSum(Struct_80007C74* out, const Struct_80007C74& a, const Struct_80007C74& b) {
    fn_set(out, a.x + b.x, a.y + b.y, a.z + b.z);
}

// out = v scaled to length 1 (zero if it has no length)
static inline void fn_setNormalized(Struct_80007C74* out, const Struct_80007C74& v) {
    float len = fn_length(v);
    if (len == 0.0f) {
        out->x = out->y = out->z = 0.0f;
    } else {
        *out = v * (1.0f / len);
    }
}

// How hard p shoves: the faster it goes, the harder
static inline float fn_shoveStrength(Struct_802384A8* p) {
    return fn_clamp(0.5f + sqrtf(p->fn_8023D860().fn_lengthSq()), lbl_804E5FB4, lbl_804E5FB8);
}

// 0x8023EA80
// Shoves an inmate out of the way
void Struct_802384A8::fn_8023EA80(float dt, float speed, Struct_80021F3C* t,
                                  const Struct_80007C74* pos, const Struct_80007C74* dir) {
    Struct_80007C74 away(t->unk6C->unk10.pos.x - pos->x, 0.0f, t->unk6C->unk10.pos.z - pos->z);
    Struct_800331EC* inmate = static_cast<Struct_800331EC*>(t->unk28);
    fn_normalize(away);
    float d = fn_dot(*dir, away);
    if (d < 0.0f) {
        return;
    }
    float x = fn_linear(d, 1.25f, 0.25f);
    float s = x;
    if (x >= 1.0f) {
        s = 1.0f;
    }
    away *= s;
    float k = 1.1f * speed + 0.5f;
    inmate->fn_vt118(&fn_scaled(*dir, k, dt), true);
    const Struct_80007C74* b = inmate->fn_vt100();
    const Struct_80007C74* a = inmate->fn_vtFC();
    Struct_80007C74 vel(a->x + b->x, a->y + b->y, a->z + b->z);
    float mag = fn_shoveStrength(this);
    Struct_80007C74 add = away * mag;
    Struct_80007C74 sum;
    fn_setSum(&sum, vel, add);
    mag = fn_max(mag, sqrtf(vel.fn_lengthSq()));
    if (fn_length(sum) > mag) {
        fn_setNormalized(&sum, sum);
        sum *= mag;
        add = sum - vel;
    }
    inmate->fn_vt128(&add);
}

// Knocks p, going at vel, along push
static inline void fn_knock(Struct_802384A8* p, Struct_80007C74 vel, bool dashing,
                            const Struct_80007C74& push) {
    p->fn_8023F738(&vel, dashing, &push);
}

// 0x8023F1FC
// The knock two players give each other
void Struct_802384A8::fn_8023F1FC(float speed, const Struct_80007C74* dir,
                                  const Struct_80007C74* fwd, bool dashing, Struct_802384A8* other,
                                  bool otherDashing) {
    float d = fn_dot(*dir, *fwd);
    if (d < 0.0f) {
        return;
    }
    float x = fn_linear(d, 1.5f, 0.0f);
    float s = x;
    if (x >= 1.0f) {
        s = 1.0f;
    }
    Struct_80007C74 push = *dir * s * speed * 0.6f;
    float m = fn_8024005C(fn_length(push), 1.0f, 0.0f);
    fn_normalize(push);
    push *= m;
    if (fn_length(push) > 1.8f) {
        fn_knock(other, fn_8023D860(), dashing, push);
        fn_knock(this, other->fn_8023D860(), otherDashing, -push);
    }
}

// out = a + b
static inline void fn_add(Struct_80007C74& out, Struct_80007C74& a, Struct_80007C74& b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

// 0x8023F738
// Gets knocked by a dashing player
void Struct_802384A8::fn_8023F738(const Struct_80007C74* vel, bool otherDashing,
                                  const Struct_80007C74* push) {
    if (!fn_8023A418() && otherDashing) {
        fn_80240F74(9);
        if (unk8B0 != 0) {
            unk8B0->fn_802201D8();
        }
        unk568 = 0.0f;
    } else {
        return;
    }
    if (unk49C <= 0.0f) {
        fn_800DA790(fn_object(), "OnWindupDashCollide");
    }
    unk49C = 0.2f;
    if (unk43C) {
        unk440 = 0.0f;
    }
    Struct_800331EC* m = fn_mover();
    const Struct_80007C74* b = m->fn_vt100();
    const Struct_80007C74* a = m->fn_vtFC();
    Struct_80007C74 own(a->x + b->x, a->y + b->y, a->z + b->z);
    Struct_80007C74 sum;
    // The push is read as non-const here, so it's read again for d's copy
    fn_add(sum, own, const_cast<Struct_80007C74&>(*push));
    Struct_80007C74 d = *push;
    if (fn_length(sum) > fn_length(*vel)) {
        fn_normalize(sum);
        sum *= fn_length(*vel);
        d = sum - own;
        if (fn_dot(d, *push) < 0.0f) {
            return;
        }
    }
    if (fn_length(sum) > 8.0f) {
        fn_normalize(sum);
        sum *= 8.0f;
        d = sum - own;
        if (fn_dot(d, *push) < 0.0f) {
            return;
        }
    }
    float change = sqrtf((own - sum).fn_lengthSq());  // (worked out but never used)
    Struct_800331EC* mover = fn_mover();
    unk490 += fn_length(d);
    mover->fn_vt128(&d);
}

// 0x8024005C
// Speed scaled up, by at most what's left to take
float Struct_802384A8::fn_8024005C(float speed, float scale, float add) {
    float v = speed * scale + add;
    float extra = v - speed;
    if (extra > 0.0f) {
        if (extra > unk494) {
            extra = unk494;
        }
        v = speed + extra;
        unk494 -= extra;
    }
    return v;
}

// 0x80240098
// Keeps how its frame has moved
void Struct_802384A8::fn_80240098() {
    unk4F0 = unk4B0;
    fn_80094840(&unk4F0.unk0);
    fn_800951F8(&unk4F0.unk0, &fn_object()->unk6C->unk10);
    unk4B0 = fn_matrix(fn_object());
}

// 0x802401E4
// Adds a place in the trolley
void Struct_802384A8::fn_802401E4(float angle, float spread) {
    Struct_80007C74 trolley = unk3E0;
    Struct_80007C74 side(unk5A4 * sinf(angle), 0.0f, cosf(angle));
    Struct_80007C74 way(unk5A4 * sinf(spread), 0.0f, cosf(spread));
    Struct_80007C74 d = side * unk58C;
    way *= unk590;
    Struct_80007C74 at = trolley + d;
    at.y = unk588;
    Struct_80007C74 rise(0.0f, unk594, 0.0f);
    unk444.fn_80009A94(Struct_802384A8_Slot(at, trolley + way + rise));
}

// 0x802403B4
// The minigame's manager
Struct_80225C48* Struct_802384A8::fn_802403B4() {
    if (unk570.unk0 == 0) {
        Struct_80021F3C* o = lbl_804E67C8->fn_8005E4E0(unk5B8);
        if (o != 0) {
            unk570 = o->unk58;
        } else {
            return 0;
        }
    }
    return static_cast<Struct_80225C48*>(fn_deref<Struct_80021F3C>(unk570));
}

// 0x80240458
void Struct_802384A8::fn_80240458(float dt, const Struct_80007C74* to) {
    Struct_800331EC* mover = fn_mover();
    Struct_80007C74 pos = fn_8019B3A8(fn_object());
    Struct_80007C74 d(pos.x - to->x, 0.0f, pos.z - to->z);
    if (fn_isZero(d)) {
        d = Struct_80007C74(1.0f, 0.0f, 0.0f);
    } else {
        fn_normalize(d);
    }
    const Struct_80007C74& step = d * dt * 0.5f;
    mover->fn_vt118(&step, true);
}

// 0x8024066C
// Steers it with its computer player
void Struct_802384A8::fn_8024066C(float dt) {
    Struct_800331EC* mover = fn_mover();
    unk8B0->fn_8021FAE0(dt);
    float speed = unk8B0->fn_8021FE50() * fn_8023D8FC();
    unk4A0 = *unk8B0->fn_8021FF94();
    fn_normalize(unk4A0);
    unk4A0 *= speed;
    if (speed > 0.0f) {
        mover->fn_vt98(speed);
        mover->fn_vt8C(unk8B0->fn_8021FF94());
        mover->fn_vt54(1);
    } else {
        mover->fn_vt54(0);
    }
    unsigned int buttons = unk8B0->unk74;
    if ((buttons & 1) != 0 || (buttons & 2) != 0) {
        fn_8023C3A4();
    }
    fn_8023C5DC(dt, (unk8B0->unk74 & 4) != 0);
}

// 0x8024093C
void Struct_802384A8::fn_8024093C(float dt) {
    if (unk55C.fn_size() > 0) {
        float speed = sqrtf(fn_8023D860().fn_lengthSq());
        if (unk39C == 1 && speed > unk5BC) {
            if (unk8B4 == 0) {
                unk8B4 = fn_object()->fn_80022EF4()->fn_80047F68(unk55C, false, 0.0f);
                if (unk8B4 != 0) {
                    unk8B4->fn_whenDone(fn_80047788, &unk8B4);
                }
            }
            if (unk8B4 != 0) {
                float volume = fn_8019B0E4(speed, unk5BC, unk5C0, unk5C4, unk5C8);
                float pitch = fn_8019B0E4(speed, unk5BC, unk5C0, unk5CC, unk5D0);
                unk8B4->fn_80047C7C(volume);
                unk8B4->fn_80047C2C(pitch);
            }
        } else if (unk8B4 != 0) {
            unk8B4->fn_whenDone(0, 0);
            unk8B4->fn_80047AB4(0.0f, false);
            unk8B4 = 0;
        }
    }
}

// 0x80240BDC
void Struct_802384A8::fn_80240BDC() {
    if (unk554) {
        if (!fn_8019B028(&unk5D8[unk550], &unk558, 0)) {
            return;
        }
        unk554 = false;
    }
    switch (unk39C) {
    case 2:
        unk5D8[7].unkC = 1.0f;
        break;
    case 3:
        unk5D8[12].unkC = 1.0f;
        break;
    case 4:
        if (unk3A0 != 0) {
            if (unk3A0 == 1 && fn_8019B028(&unk5D8[13], &unk558, 0)) {
                unk8B8.fn_8006CA64("OnJumpToGroundComplete");
                unk3A0 = 2;
            }
            if (unk5D8[13].unkC <= 0.0f) {
                unk5D8[0].unkC = 1.0f;
            }
        } else {
            unk5D8[14].unkC = 1.0f;
        }
        break;
    case 1:
        fn_80240D08();
        break;
    default:
        unk5D8[0].unkC = 1.0f;
        break;
    }
}

// The animations of p standing and moving: the dash's while it dashes, else by how fast it goes
static inline void fn_blendAnims(Struct_802384A8* p, Struct_800331EC* mover, Struct_8001DA18* anim) {
    if (p->fn_8023A3C0()) {
        p->unk5D8[8].unkC = 1.0f;
        return;
    }
    float speed = sqrtf(mover->fn_vtFC()->fn_lengthSq());
    if (mover->fn_vt50() & 4) {
        p->unk5D8[3].unkC = 1.0f;
        return;
    }
    if (p->unk68.fn_8001CF74(speed, &p->unk5D8[0], &p->unk5D8[1])) {
        if (speed > 0.001f) {
            p->unk5D8[1].unkC = 1.0f;
            p->unk5D8[0].unkC = -1.0f;
            anim->fn_vt64(speed, 8);
        }
    } else if (!p->unk68.fn_8001CF74(speed, &p->unk5D8[1], &p->unk5D8[2])) {
        if (p->unk68.fn_8001CF74(speed, &p->unk5D8[2], 0)) {
            anim->fn_vt64(speed, 0x10);
        }
    }
}

// 0x80240D08
void Struct_802384A8::fn_80240D08() {
    Struct_800331EC* mover = fn_mover();
    fn_blendAnims(this, mover, fn_object()->unk30);
}

// 0x80240F74
void Struct_802384A8::fn_80240F74(int anim) {
    unk550 = anim;
    unk554 = true;
    unk558 = false;
}

// 0x80240F8C
// Script: takes control of the player, or gives it back
int fn_80240F8C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(scripted, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_802384A8* p = fn_playerOf(o);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    if (scripted != 0) {
        p->fn_8023A440(0, false);
    } else {
        p->fn_8023A440(1, false);
    }
    return GM_OK;
}

// 0x80241078
// Script: how many inmates the player has
int fn_80241078(gmThread* a_thread) {
    Struct_802384A8* p = fn_scriptPlayer(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(p->unk454.unk4);
    return GM_OK;
}

// 0x80241144
// Script: lets the player out of the containment, unhurtable for a time
int fn_80241144(gmThread* a_thread) {
    Struct_802384A8* p = fn_scriptPlayer(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    p->fn_8023A440(1, false);
    float time = 1.0f;
    if (a_thread->GetNumParams() > 0) {
        GM_CHECK_FLOAT_PARAM(t, 0);
        time = t;
    }
    p->unk28 = 0.0f;
    p->unk30 = time;
    return GM_OK;
}

// 0x8024126C
// Script: jumps the player down to the ground, giving what to wait on
int fn_8024126C(gmThread* a_thread) {
    Struct_802384A8* p = fn_scriptPlayer(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    p->unk3A0 = 1;
    p->unk558 = false;
    a_thread->PushUser(p->unk8B8.fn_8006CA14());
    return GM_OK;
}

// 0x8024135C
void fn_8024135C(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_803A01EC, 4);
}

gmFunctionEntry lbl_803A01EC[] = {
    {"BOSetScriptedState", fn_80240F8C},
    {"BOGetInmateCount", fn_80241078},
    {"BOJumpToGround", fn_8024126C},
    {"BOPlayerReleaseFromContainment", fn_80241144},
};
