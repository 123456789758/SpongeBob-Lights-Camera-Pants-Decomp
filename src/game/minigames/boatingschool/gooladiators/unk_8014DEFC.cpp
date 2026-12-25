// Goo-ladiators: The hook (the part of the type 0x4A objects): it goes down to the rider (or
// whatever it's after), picks it up, carries it back to where it started, sets it down and goes
// away, one state at a time. It plays its sounds and draws its beam to the ground. The file name
// and the names in it are made up.
// NON-MATCHING: 7 functions
#include "game/objects/unk_800DC2D4.h"
#include "game/minigames/boatingschool/gooladiators/unk_8014DEFC.h"
#include "game/minigames/boatingschool/gooladiators/unk_8014AAD8.h"
#include "game/minigames/boatingschool/gooladiators/unk_8014DBDC.h"
#include "game/minigames/boatingschool/gooladiators/unk_8015053C.h"
#include "game/minigames/boatingschool/gooladiators/unk_801506B8.h"
#include "game/effects/unk_800A6FC4.h"
#include "game/util/unk_8019B028.h"
#include "engine/objects/parts/unk_8003CA18.h"
#include "engine/math/unk_8009D3A8.h"
#include "engine/sound/unk_80047788.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/world/unk_8006E550.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80042014.h"
#include "gmMachine.h"
#include <stdlib.h>

// RenderWare
extern "C" RwMatrix* RwMatrixOptimize(RwMatrix* m, const void* tolerance);

// The script machine
// Whether the beam of the hook is being drawn (-1 while it is)
extern signed char lbl_804E6938;

// unk_80047788.cpp: forgets the sound once it's done

inline Struct_80007C74::Struct_80007C74() {}

// The object h is for (0 if it's gone)
static inline Struct_80021F3C* fn_objectOf(Struct_80026CAC h) {
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0) {
        return o;
    }
    return 0;
}

// Has done called with data when the sound's over
static inline void fn_whenDone(Struct_800477D4* sound, void (*done)(Struct_800477D4*, void*, int), void* data) {
    sound->unk54 = done;
    sound->unk58 = data;
}

// v as RenderWare's vector
static inline const RwV3d* fn_rw(const Struct_80007C74& v) {
    return reinterpret_cast<const RwV3d*>(&v);
}

// The object h is for, if it's a rider (0 if not). The cast to Struct_8015053C is what puts that
// class's weak fn_vt44 in this unit, where the original has it.
static inline Struct_8014DBDC* fn_riderOf(Struct_80026CAC h) {
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0 && static_cast<Struct_8015053C*>(o)->fn_vt44() == 0x48) {
        return static_cast<Struct_8014DBDC*>(o);
    }
    return 0;
}

// Stops its sound
inline void Struct_8014DEFC::fn_stopSound() {
    if (unk80 != 0) {
        fn_whenDone(unk80, 0, 0);
        unk80->fn_80047AB4(0.0f, false);
        unk80 = 0;
    }
}

// 0x8014DEFC
Struct_8014DEFC::Struct_8014DEFC() : Struct_8002CE84(0, 4, 0) {
    // NON-MATCHING: first draft
    unk28 = Struct_80026CAC();
    unk2C = Struct_80026CAC();
    unk38 = 1;
    unk4C = 0.0f;
    unk50 = 0.0f;
    unk54 = 0.0f;
    unk58 = 0.0f;
    unk5C = 7.0f;
    unk60 = 0.0f;
    unk64 = 0.0f;
    unk68 = 0.0f;
    unk6C = 0.0f;
    unk74 = 0.0f;
    unk40 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk30 = "";
    unk34 = false;
    unk3C = false;
    unk70 = -3.4028235e38f;
    unk80 = 0;
    switch (rand() % 3) {
    case 0:
        unk7C = "hook_down01";
        break;
    case 1:
        unk7C = "hook_down02";
        break;
    case 2:
    default:
        unk7C = "hook_down03";
        break;
    }
    switch (rand() % 3) {
    case 0:
        unk78 = "hook_up01";
        break;
    case 1:
        unk78 = "hook_up02";
        break;
    case 2:
    default:
        unk78 = "hook_up03";
        break;
    }
}

// 0x8014E0CC
Struct_8014DEFC::~Struct_8014DEFC() {
}

// 0x8014E144
// Makes the hook for o from its data
Struct_8014DEFC* fn_8014E144(Struct_80021F3C* o, Struct_8015053C_Data* data) {
    Struct_8014DEFC* part = (Struct_8014DEFC*)fn_800959F4(sizeof(Struct_8014DEFC), 0);
    new (part) Struct_8014DEFC;
    part->fn_vt10(o);
    part->unk4C = data->unk7C;
    part->unk50 = data->unk80;
    part->unk54 = data->unk84;
    part->unk58 = data->unk88;
    part->unk5C = data->unk8C;
    part->unk60 = data->unk90;
    part->unk64 = data->unk94;
    part->unk6C = data->unk98;
    fn_80150510(lbl_804E6770);
    return part;
}

// 0x8014E1FC
// Releases it
void Struct_8014DEFC::fn_vt0C() {
    this->~Struct_8014DEFC();
    fn_80095A24(this);
}

// 0x8014E240
// Steps it on by dt
void Struct_8014DEFC::fn_vt2C(float dt) {
    // NON-MATCHING: first draft
    if (fn_8014E8E0() == 0) {
        fn_8014EA28(7);
    }
    switch (unk38) {
    case 1:
        break;
    case 2:
        fn_8014EE30(dt);
        break;
    case 3:
        fn_8014F178();
        break;
    case 4:
        fn_8014FAC8();
        break;
    case 5:
        fn_8014FD08();
        break;
    case 6:
        fn_8014FF34();
        break;
    case 7:
        fn_801500E4();
        break;
    }
    bool carrying = false;
    Struct_801506B8* rider = fn_8014E92C();
    if (rider != 0 && rider->unk648 == fn_owner()->unk58) {
        carrying = true;
    } else if (unk38 == 4) {
        carrying = true;
    }
    if (carrying) {
        Struct_80007C74 pos = fn_posOf(fn_owner());
        Struct_80007C74 delta = pos - fn_8014F014() - unk40;
        fn_8014EB98(&delta);
    }
    unk3C = false;
    switch (unk38) {
    case 6:
    case 3:
        unk80 = fn_8019B150(fn_owner(), unk80, unk7C);
        if (unk80 != 0) {
            fn_whenDone(unk80, fn_80047788, &unk80);
        }
        break;
    case 4:
    case 5:
    case 7:
        unk80 = fn_8019B150(fn_owner(), unk80, unk78);
        if (unk80 != 0) {
            fn_whenDone(unk80, fn_80047788, &unk80);
        }
        break;
    default:
        fn_stopSound();
        break;
    }
}

// 0x8014E4B8
// Where its target is held (less where it's held from, if relative)
Struct_80007C74 Struct_8014DEFC::fn_8014E4B8(bool relative) const {
    Struct_80021F3C* target = fn_objectOf(unk2C);
    if (target == 0) {
        return Struct_80007C74(0.0f, 0.0f, 0.0f);
    }
    Struct_80007C74 p(0.0f, 0.0f, 0.0f);
    Struct_8002CF54* tree = target->fn_80022E30();
    if (tree != 0) {
        int bone = tree->fn_8002D820(static_cast<Struct_8014DBDC*>(target)->unk80);
        if (bone >= 0 && target->unk30 != 0) {
            p = target->unk30->fn_8002B0CC(bone, false);
        } else {
            p = fn_posOf(target);
        }
    }
    if (relative) {
        Struct_80007C74 from = fn_8014E7C8();
        p -= from;
    }
    return p;
}

// 0x8014E638
// Starts the beam drawing, and draws it from the object to the ground
void fn_8014E638(Struct_80042090* part) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = part->Struct_80023F8C::unk4;
    Struct_800A76D8* beam = reinterpret_cast<Struct_800A76D8*>(static_cast<Struct_8015053C*>(o)->unk70);
    lbl_804E6938 = -1;
    Struct_80007C74 start = fn_posOf(o);
    beam->fn_800A76D8(fn_rw(start));
    beam->fn_800A7704(fn_rw(fn_8014CC98(start)));
    beam->fn_vt14(0.01f);
    beam->fn_vt18();
    lbl_804E6938 = 0;
}

// 0x8014E6E0
// Switches it on: finds what it hangs from
bool Struct_8014DEFC::fn_vt14() {
    Struct_80021F3C* o = fn_owner();
    unk28 = o->fn_80022E30()->fn_80023FC0()->fn_80023F9C()->unk58;
    static_cast<Struct_800DC534*>(o->unk28)->fn_vt68(0x200);
    unk68 = static_cast<Struct_800DC534*>(o->unk28)->fn_vt90();
    return true;
}

// 0x8014E76C
void Struct_8014DEFC::fn_vt18() {
}

// 0x8014E770
// Lets go of its sound
void Struct_8014DEFC::fn_vt34() {
    fn_stopSound();
}

// 0x8014E7C8
// Where the object it hangs from is
Struct_80007C74 Struct_8014DEFC::fn_8014E7C8() const {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_getObject(unk28);
    if (o != 0) {
        return Struct_80007C74(o->unk6C->unk10.unk30.x, o->unk6C->unk10.unk30.y, o->unk6C->unk10.unk30.z);
    }
    return lbl_804C0F60;
}

// 0x8014E844
// Its target, if it's a rider (0 if not)
Struct_8014DBDC* Struct_8014DEFC::fn_8014E844() const {
    if (unk2C.unk0 == 0) {
        return 0;
    }
    return fn_riderOf(unk2C);
}

// 0x8014E8E0
// Its target, whatever it is (0 if it's gone)
Struct_80021F3C* Struct_8014DEFC::fn_8014E8E0() const {
    if (unk2C.unk0 == 0) {
        return 0;
    }
    return fn_getObject(unk2C);
}

// 0x8014E92C
// The rider's part of its target, if it's a rider
Struct_801506B8* Struct_8014DEFC::fn_8014E92C() {
    Struct_80021F3C* o = fn_8014E844();
    if (o == 0) {
        return 0;
    }
    return fn_8014DE5C(o);
}

// The rider's part of its target (0 if that isn't a rider): fn_8014E92C written as one expression,
// the form fn_8014E9DC's code has
inline Struct_801506B8* Struct_8014DEFC::fn_riderPart() {
    Struct_8014DBDC* rider = fn_8014E844();
    return rider != 0 ? fn_8014DE5C(rider) : 0;
}

// 0x8014E9DC
// Sets its target (and starts hooking)
void Struct_8014DEFC::fn_8014E9DC(const Struct_80026CAC* h) {
    unk2C = *h;
    if (fn_owner()->unk38 != 0) {
        fn_owner()->unk38->fn_80023FD4(false);
    }
    fn_8014EA28(2);
}

// 0x8014EA28
// Starts the state, and moves it on
void Struct_8014DEFC::fn_8014EA28(int state) {
    unk3C = true;
    int old = unk38;
    if (old != state) {
        unk38 = state;
        switch (old) {
        case 6: {
            Struct_801506B8* part = fn_riderPart();
            if (part != 0) {
                part->fn_80150DA8(0, unk58);
            }
            break;
        }
        }
        switch (state) {
        case 2:
            fn_8014EE30(0.0f);
            break;
        case 4:
            fn_8014F648();
            break;
        case 5:
            fn_8014FBC4();
            break;
        case 6:
            fn_8014FDEC();
            break;
        case 7:
            fn_80150018();
            break;
        }
    }
}

// 0x8014EB98
// Moves its target by delta
void Struct_8014DEFC::fn_8014EB98(const Struct_80007C74* delta) {
    // NON-MATCHING: first draft
    if (fn_8014E844() != 0) {
        Struct_8014DBDC* rider = fn_8014E844();
        Struct_800331EC* mover = rider != 0 ? static_cast<Struct_800331EC*>(rider->unk28) : 0;
        if (mover != 0) {
            mover->fn_vt118(delta, 0);
        }
    } else {
        Struct_80021F3C* o = fn_8014E8E0();
        if (o != 0 && o->unk50 != 0 && o->unk60[0] != 0) {
            Struct_80031DC8_Matrix m = o->unk6C->unk10;
            m.unk30.x += delta->x;
            m.unk30.y += delta->y;
            m.unk30.z += delta->z;
            o->unk50->fn_8005F8B8(o, o->unk60[0], &m);
        }
    }
}

// 0x8014EE30
// State 2: waits, then goes to the ground over its target and shows itself
void Struct_8014DEFC::fn_8014EE30(float dt) {
    if (unk74 < unk4C) {
        unk74 += dt;
        return;
    }
    Struct_80042090_Sphere sphere;
    if (fn_owner()->unk38->fn_vt48(&sphere)) {
        Struct_80007C74 held = fn_8014F014();
        Struct_80007C74 ground = fn_8014CC98(held);
        Struct_80031DC8_Matrix m = fn_owner()->fn_matrix();
        Struct_80007C74 pos = ground;
        pos.y += 2.0f * sphere.unkC;
        m.unk30.x = pos.x;
        m.unk30.y = pos.y;
        m.unk30.z = pos.z;
        m.unkC &= 0xFFFDFFFF;
        RwFrameTransform(fn_owner()->unk6C, &m, 0);
        if (fn_owner()->unk38 != 0) {
            fn_owner()->unk38->fn_80023FD4(true);
        }
        fn_8014EA28(3);
    }
}

// 0x8014F014
// Where its target is held from (the middle of the rider's body, or where it's held)
Struct_80007C74 Struct_8014DEFC::fn_8014F014() const {
    if (fn_8014E844() != 0) {
        return fn_8014E4B8(true);
    }
    Struct_80021F3C* o = fn_8014E8E0();
    Struct_80007C74 p(0.0f, 0.0f, 0.0f);
    if (o != 0 && o->unk2C != 0 && o->unk2C->unk14 != 0) {
        Struct_80009DAC* c = o->unk2C->unk14;
        p = c->unk30;
        p.y += 0.8f * c->unk3C.y;
    }
    return p;
}

// 0x8014F178
// State 3: goes to the target
void Struct_8014DEFC::fn_8014F178() {
    if (fn_8014E844() != 0) {
        fn_8014F38C();
        return;
    }
    if (fn_8014E8E0() == 0 || fn_owner()->unk28 == 0 ||
        static_cast<Struct_800DC534*>(fn_owner()->unk28)->fn_vt4C() != 5) {
        return;
    }
    Struct_800DC534* mover = static_cast<Struct_800DC534*>(fn_owner()->unk28);
    if (mover != 0) {
        if (unk3C) {
            Struct_80007C74 target = fn_8014F014();
            float speed = unk50;
            mover->fn_vt54(1);
            mover->fn_vt68(2);
            mover->fn_vt84(&target);
            mover->fn_vt8C(speed);
            return;
        }
        if (mover->fn_vt50() != 1) {
            fn_8014EA28(4);
        }
    }
}

// 0x8014F38C
// State 3 when the target's a rider: goes to where it's held, and tells it when it's close
void Struct_8014DEFC::fn_8014F38C() {
    if (fn_owner()->unk28 == 0 || fn_owner()->unk28->fn_vt4C() != 5) {
        return;
    }
    Struct_800DC534* mover = static_cast<Struct_800DC534*>(fn_owner()->unk28);
    if (mover == 0) {
        return;
    }
    Struct_80007C74 pos = fn_posOf(fn_owner());
    float floor = mover->fn_vt80()->y;
    if (mover->fn_vt50() == 1 && pos.y - floor < 1.0f) {
        Struct_80021F3C* o = fn_objectOf(unk2C);
        if (o != 0) {
            fn_8014DE5C(o)->fn_80151034(2, false);
        }
    }
    if (!mover->fn_vt5C(1)) {
        Struct_80007C74 target = fn_8014E4B8(true);
        float speed = unk50;
        if (pos.y - target.y > 1.0f) {
            target.y += 0.5f;
        } else {
            speed = 5.0f;
        }
        if (fn_near(target, pos, 0.05f) || pos.y < target.y) {
            fn_8014EA28(4);
            return;
        }
        mover->fn_vt54(1);
        mover->fn_vt68(2);
        mover->fn_vt84(&target);
        mover->fn_vt8C(speed);
    }
}

// 0x8014F648
// Starts state 4: hooks the target (puts it where the hook is, and stops it), and goes up
void Struct_8014DEFC::fn_8014F648() {
    // NON-MATCHING: first draft
    Struct_8014DBDC* rider = fn_8014E844();
    Struct_801506B8* part = rider != 0 ? fn_8014DE5C(rider) : 0;
    RwMatrix* hook = &fn_owner()->unk6C->unk10;
    float x = hook->unk30.x;
    float y = hook->unk30.y;
    float z = hook->unk30.z;
    if (part != 0) {
        part->fn_80150DA8(&fn_owner()->unk58, 0.0f);
        Struct_80021F3C* r = fn_8014E844();
        if (r != 0) {
            Struct_80031DC8_Matrix m = r->unk6C->unk10;
            Struct_80007C74 held = fn_8014E4B8(true);
            m.unk30.x += x - held.x;
            m.unk30.y += y - held.y;
            m.unk30.z += z - held.z;
            RwMatrixOptimize(&m, 0);
            m.unkC &= 0xFFFDFFFF;
            RwFrameTransform(r->unk6C, &m, 0);
        }
    } else {
        Struct_80021F3C* o = fn_8014E8E0();
        if (o != 0) {
            Struct_8003D0B4* mover = static_cast<Struct_8003D0B4*>(o->unk28);
            if (mover != 0) {
                mover->fn_vt98(&lbl_804C0F60);
                mover->fn_vt90(0.0f, &lbl_804C0F60);
            }
        }
    }
    Struct_80007C74 held = fn_8014F014();
    unk40.x = x - held.x;
    unk40.y = y - held.y;
    unk40.z = z - held.z;
    Struct_800DC534* mover = static_cast<Struct_800DC534*>(fn_owner()->unk28);
    if (mover != 0) {
        Struct_80007C74 target = *mover->fn_vt80();
        if (fn_8014E844() != 0) {
            target.y = unk6C;
        } else {
            target.y = 100.0f;
        }
        mover->fn_vt54(1);
        mover->fn_vt84(&target);
        mover->fn_vt8C(unk60);
    }
}

// 0x8014FAC8
// State 4: goes up
void Struct_8014DEFC::fn_8014FAC8() {
    Struct_800DC534* mover = static_cast<Struct_800DC534*>(fn_owner()->unk28);
    if (mover != 0) {
        if (fn_8014E844() == 0) {
            fn_80150104();
            return;
        }
        if (!mover->fn_vt5C(1)) {
            fn_8014EA28(5);
        }
    }
}

// 0x8014FBC4
// Starts state 5: goes over to where the rider started
void Struct_8014DEFC::fn_8014FBC4() {
    Struct_8014DBDC* rider = fn_8014E844();
    if (rider != 0) {
        Struct_800DC534* mover = static_cast<Struct_800DC534*>(fn_owner()->unk28);
        if (mover != 0) {
            Struct_80007C74 target = rider->unk88;
            target.y = unk6C;
            mover->fn_vt54(1);
            mover->fn_vt68(2);
            mover->fn_vt84(&target);
            mover->fn_vt8C(unk64);
        }
    }
}

// 0x8014FD08
// State 5: goes over to where the rider started
void Struct_8014DEFC::fn_8014FD08() {
    if (fn_8014E844() != 0) {
        Struct_800DC534* mover = static_cast<Struct_800DC534*>(fn_owner()->unk28);
        if (mover != 0 && !mover->fn_vt5C(1)) {
            fn_8014EA28(6);
        }
    }
}

// 0x8014FDEC
// Starts state 6: goes down to where the rider started
void Struct_8014DEFC::fn_8014FDEC() {
    Struct_8014DBDC* rider = fn_8014E844();
    if (rider != 0) {
        Struct_800DC534* mover = static_cast<Struct_800DC534*>(fn_owner()->unk28);
        if (mover != 0) {
            Struct_80007C74 target = rider->unk88;
            target.y += rider->unkA0;
            mover->fn_vt54(1);
            mover->fn_vt84(&target);
            mover->fn_vt94(unk5C);
            mover->fn_vt8C(unk58);
        }
    }
}

// 0x8014FF34
// State 6: goes down to where the rider started
void Struct_8014DEFC::fn_8014FF34() {
    if (fn_8014E844() != 0) {
        Struct_800DC534* mover = static_cast<Struct_800DC534*>(fn_owner()->unk28);
        if (mover != 0 && !mover->fn_vt5C(1)) {
            fn_8014EA28(7);
        }
    }
}

// 0x80150018
// Starts state 7: goes up and away
void Struct_8014DEFC::fn_80150018() {
    Struct_800DC534* mover = static_cast<Struct_800DC534*>(fn_owner()->unk28);
    Struct_80007C74 target = *mover->fn_vt80();
    target.y = 100.0f;
    mover->fn_vt54(1);
    mover->fn_vt84(&target);
    mover->fn_vt8C(unk54);
    mover->fn_vt94(unk68);
}

// 0x801500E4
// State 7: goes up and away
void Struct_8014DEFC::fn_801500E4() {
    fn_80150104();
}

// 0x80150104
// Finishes it when it's gone out of sight
void Struct_8014DEFC::fn_80150104() {
    Struct_800DC534* mover = static_cast<Struct_800DC534*>(fn_owner()->unk28);
    if (mover == 0 || fn_owner()->unk38 == 0) {
        return;
    }
    bool stopped = !mover->fn_vt5C(1);
    Struct_80021F3C* self = fn_owner();
    bool visible = self->unk38->unk30 == self->unk50->unk8;
    if (self->unk6C->unk10.unk30.y < unk70) {
        visible = true;
    }
    if (fn_8014E844() == 0) {
        Struct_80021F3C* o = fn_8014E8E0();
        if (o != 0 && o->unk38 != 0 && o->unk38->unk30 == o->unk50->unk8) {
            visible = true;
        }
    }
    if (stopped || !visible) {
        fn_8014EA28(1);
        fn_801502D0();
    }
}

// 0x801502D0
// Puts it and its target on the world's list of objects to free
void Struct_8014DEFC::fn_801502D0() {
    // NON-MATCHING: first draft
    Struct_80021F3C* self = fn_owner();
    Struct_80021F3C* target = unk2C.unk0 == 0 ? 0 : fn_getObject(unk2C);
    Struct_8014DBDC* rider = fn_8014E844();
    if (rider == 0 && target != 0) {
        Struct_8005DF84* world = self->unk50;
        Struct_80026CAC h(target);
        if (world->unk100.fn_find(h) == (unsigned int)-1) {
            world->unk100.fn_80009A94(h);
        }
    }
    Struct_8005DF84* world = self->unk50;
    Struct_80026CAC h(self);
    if (world->unk100.fn_find(h) == (unsigned int)-1) {
        world->unk100.fn_80009A94(h);
    }
}

// 0x80150510
// Does nothing
void fn_80150510(gmMachine* a_machine) {
}
