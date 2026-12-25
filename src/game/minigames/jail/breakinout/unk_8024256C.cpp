// Breakin' Out: The mode part of a springpad, which the inmates bounce off over the wall: it moves
// between the spots the manager keeps, runs off when a light spooks it, and plays its animations by
// how it moves. The file name and the names in it are made up.
// NON-MATCHING: 5 functions

#include "game/minigames/jail/breakinout/unk_8024256C.h"
#include "game/system/unk_800DA790.h"
#include "game/system/unk_800DA9D0.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "game/util/unk_8019B028.h"
#include "engine/math/unk_80007C74.h"
#include "engine/animation/unk_8001BDBC.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/memory/unk_8009597C.h"
#include <math.h>
#include <new>
#include "game/minigames/jail/breakinout/unk_80225C48.h"
#include "game/minigames/jail/breakinout/unk_8022FDDC.h"
#include "gmMachine.h"
#include "gmThread.h"

inline Struct_80007C74::Struct_80007C74() {}

class gmMachine;

// The script functions' registration, at the end of the file
void fn_80243EEC(gmMachine* a_machine);
void fn_80243F18();

// The distance between a and b along the ground
static inline float fn_flatDistance(const Struct_80007C74& a, const Struct_80007C74& b) {
    // NON-MATCHING: first draft
    float x = a.x - b.x;
    float z = a.z - b.z;
    return sqrtf(x * x + z * z);
}

// Whether f, or both halves of a direction along the ground, are 0
static inline bool fn_isZero(float f) {
    // NON-MATCHING: first draft
    return 0.0f == f;
}
static inline bool fn_isZero(float x, float z) {
    // NON-MATCHING: first draft
    bool zero = false;
    if (fn_isZero(x) && fn_isZero(z)) {
        zero = true;
    }
    return zero;
}
// Whether a and b are the same
static inline bool fn_isEqual(const Struct_80007C74& a, const Struct_80007C74& b) {
    // NON-MATCHING: first draft
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

// Makes m a turn about y
static inline void fn_setRotationY(Struct_80031DC8_Matrix* m, float angle) {
    // NON-MATCHING: first draft
    m->unkC = 0;
    m->unk0.x = 1.0f;
    m->unk10.x = 0.0f;
    m->unk20.x = 0.0f;
    m->unk30.x = 0.0f;
    m->unk0.y = 0.0f;
    m->unk10.y = 1.0f;
    m->unk20.y = 0.0f;
    m->unk30.y = 0.0f;
    m->unk0.z = 0.0f;
    m->unk10.z = 0.0f;
    m->unk20.z = 1.0f;
    m->unk30.z = 0.0f;
    m->unkC = m->unk1C = m->unk2C = m->unk3C = 0;
    float s = sinf(angle);
    float c = cosf(angle);
    m->unk20.x = s;
    m->unk0.x = c;
    m->unk20.z = c;
    m->unk0.z = -s;
}

// Whether the mover has stopped or is turning
static inline bool fn_isIdle(Struct_800331EC* mover) {
    // NON-MATCHING: first draft
    return mover->fn_vt50() == 0 || mover->fn_vt50() == 2;
}

// The script event of a player bouncing on it
const char* lbl_804E5FC0 = "OnSpringPadBounce";

// 0x8024256C
Struct_8024256C::Struct_8024256C() : Struct_8002CE84(0, 4, 0) {
    // NON-MATCHING: first draft
    unk1AC.fn_8001CC78(0.25f, 0.25f);
    unk1AC.unk24 = reinterpret_cast<Struct_8001D32C*>(this);
    unk1AC.unk1C = fn_80243B34;
    unk1AC.unk20 = reinterpret_cast<void (*)(void*, Struct_8001C9D4*, const char*)>(fn_80243F18);
    for (int i = 0; i < 5; i++) {
        unk1AC.fn_8001CCD4(&unkA8[i]);
    }
    unk1AC.fn_8001CC84();
    unk2C = 0.0f;
    unk30 = 0.0f;
    unk290 = 0.0f;
    unk28 = 0;
    unk38 = 0;
    unk3C = 0;
    unk40 = 0;
    unk294 = 0.0f;
    unk34 = 0;
    unk4C = false;
    unk284 = false;
    unk285 = false;
    unk286 = false;
    unk44 = 3.4028235e38f;
    unk48 = 0.0f;
}

// 0x8024270C
Struct_8024256C::~Struct_8024256C() {
    Struct_80225C48* manager = fn_80243884();
    if (manager != 0) {
        Struct_80026CAC h = fn_object()->unk58;
        manager->fn_80225F94(h, false);
    }
}

// 0x802427E0
Struct_8024256C* fn_802427E0(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_8024256C* p = (Struct_8024256C*)fn_800959F4(sizeof(Struct_8024256C), 0);
    new (p) Struct_8024256C;
    p->fn_vt10(o);
    const float* values = reinterpret_cast<const float*>(reinterpret_cast<const char*>(data) + 0x7C);
    p->unk198 = values[0];
    p->unk19C = values[1];
    p->unk1A0 = values[2];
    p->unk1A4 = *reinterpret_cast<const char* const*>(values + 3);
    fn_80243EEC(lbl_804E6770);
    return p;
}

// 0x80242878
void Struct_8024256C::fn_80242878(int state, bool force) {
    // NON-MATCHING: first draft
    if (unk28 != state || force) {
        Struct_80225C48* manager = fn_80243884();
        switch (unk28) {
        case 2:
            break;
        case 1: {
            Struct_80007C74* spot = unk38;
            if (spot != 0) {
                Struct_802350B4* arena = manager->fn_80225E2C();
                arena->fn_80235768(spot, 0);
                unk38 = 0;
            }
            break;
        }
        case 0: {
            Struct_80007C74* spot = unk40;
            if (spot != 0) {
                Struct_802350B4* arena = manager->fn_80225E2C();
                arena->fn_80235768(spot, 1);
                unk40 = 0;
            }
            break;
        }
        case 3:
            break;
        }
        switch (state) {
        case 1: {
            fn_800DA790(fn_object(), "OnSpooked");
            Struct_80007C74* spot = unk3C;
            if (spot != 0) {
                Struct_802350B4* arena = manager->fn_80225E2C();
                arena->fn_80235768(spot, 1);
                unk3C = 0;
            }
            break;
        }
        }
        unk34 = 0;
        unk2C = 0.0f;
        unk28 = state;
        unk44 = 3.4028235e38f;
        unk48 = 0.0f;
    }
}

// 0x802429B4
// Moves it about
void Struct_8024256C::fn_802429B4(float dt) {
    // NON-MATCHING: first draft
    fn_80243884();
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
    Struct_80007C74 pos(fn_object()->unk6C->unk10.unk30);
    switch (unk28) {
    case 0:
        fn_80243128(dt);
        break;
    case 3:
        fn_802431CC(dt);
        break;
    case 1:
        if (fn_isIdle(mover) && unk38 != 0) {
            Struct_80007C74 spot = *unk38;
            if ((!unk4C && fn_isEqual(*mover->fn_vt80(), spot)) ||
                fn_flatDistance(spot, pos) < 0.3f) {
                fn_80242878(2, false);
            } else {
                mover->fn_vt54(1);
                mover->fn_vt8C(unk38);
            }
        }
        break;
    case 2:
        if (unk2C > unk19C) {
            fn_80242878(3, false);
        }
        break;
    }
    Struct_80007C74* spot = unk38 != 0 ? unk38 : unk3C;
    if (spot != 0) {
        unk284 = fabsf(spot->x - pos.x) > (unk284 ? 2.5f : 3.0f);
    } else {
        unk284 = false;
    }
    if (unk28 != 0) {
        if (spot != 0 && fn_flatDistance(*spot, pos) > 0.5f && !unk284) {
            unk4C = fn_80236024(fn_object(), unk34, &unk50, dt);
        } else {
            unk4C = false;
        }
        fn_802361C0(fn_object(), &unk84, dt);
        if (mover->fn_vt50() != 0) {
            mover->fn_vt68(2);
        }
    }
    if (mover->fn_vt50() != 0) {
        RwMatrix& frame = fn_object()->unk6C->unk10;
        Struct_80007C74* target = mover->fn_vt80();
        float z = target->z - frame.unk30.z;
        float x = target->x - frame.unk30.x;
        const RwV3d& forward = fn_object()->fn_matrix().unk20;
        Struct_80007C74 dir(forward.x, 0.0f, forward.z);
        dir = fn_normalized(dir);
        if (!fn_isZero(x, z) && !fn_isZero(dir)) {
            Struct_80031DC8_Matrix m;
            fn_setRotationY(&m, -fn_8018D2C8(dir.x, dir.z, x, z));
            mover->fn_vtC0(&m);
        }
    }
}

// 0x80243128
// Waits, then goes on to the next spot
void Struct_8024256C::fn_80243128(float dt) {
    if (unk40 != 0) {
        unk294 -= dt;
        if (unk294 < 0.0f) {
            if (unk3C != 0) {
                Struct_802350B4* arena = fn_80243884()->fn_80225E2C();
                arena->fn_80235768(unk3C, 1);
                unk3C = 0;
            }
            Struct_80007C74* next = unk3C;
            unk3C = unk40;
            unk40 = next;
            fn_80242878(3, false);
            fn_80243858(unk3C);
        }
    }
}

// 0x802431CC
// Wanders to a spot
void Struct_8024256C::fn_802431CC(float dt) {
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
    Struct_80225C48* manager = fn_80243884();
    Struct_80007C74 pos(fn_object()->unk6C->unk10.unk30);
    if (unk3C == 0) {
        unk3C = manager->fn_80225E2C()->fn_802356CC(&pos, 1);
        if (unk3C != 0) {
            fn_80243858(unk3C);
        }
        return;
    }
    if (unk3C == 0) {
        return;
    }
    Struct_80007C74 spot = *unk3C;
    float dist = fn_flatDistance(spot, pos);
    bool arrived = dist < 0.5f;
    if (dist < unk44 - 0.2f) {
        unk44 = dist;
        unk48 = 0.0f;
    } else {
        unk48 += dt;
        if (unk48 > 2.0f && fabsf(spot.x - pos.x) < 0.2f && fabsf(spot.z - pos.z) < 0.6f) {
            arrived = true;
            if (unk4C) {
                mover->fn_vt54(0);
            }
        }
    }
    if (fn_isIdle(static_cast<Struct_800331EC*>(fn_object()->unk28))) {
        if ((!unk4C && fn_isEqual(*mover->fn_vt80(), spot)) || arrived) {
            fn_80242878(0, false);
        } else {
            mover->fn_vt54(1);
            mover->fn_vt8C(unk3C);
        }
    }
}

// 0x80243530
// Picks its animation by how it moves
void Struct_8024256C::fn_80243530(float dt) {
    // NON-MATCHING: first draft
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
    Struct_8001DA18* anim = fn_object()->unk30;
    unk1AC.fn_8001CE00(anim);
    bool blend = true;
    if (unk285) {
        if (!fn_8019B028(&unkA8[4], &unk286, 0)) {
            blend = false;
        } else {
            unk285 = false;
        }
    }
    if (blend) {
        int which = 1;
        Struct_80007C74* v = mover->fn_vtFC();
        float x = v->x;
        float z = v->z;
        float speed = sqrtf(x * x + z * z);
        if (fabsf(z) > fabsf(x) && speed > 0.1f) {
            which = z > 0.0f ? 3 : 2;
        }
        if (!fn_isPicked(which) && (!unk28C || unk290 > 0.5f)) {
            unk288 = which;
            unk28C = true;
            unk290 = 0.0f;
        }
        unk290 += dt;
        which = unk288;
        if ((mover->fn_vt50() & 4) != 0) {
            unkA8[0].unkC = 1.0f;
        } else if (unk1AC.fn_8001CF74(speed, &unkA8[0], &unkA8[which])) {
            if (speed > 0.001f) {
                unkA8[which].unkC = 1.0f;
                unkA8[0].unkC = -1.0f;
                anim->fn_vt64(speed, 8);
            }
        } else if (unk1AC.fn_8001CF74(speed, &unkA8[which], 0)) {
            anim->fn_vt64(speed, 8);
        }
    }
    unk1AC.fn_8001CE54();
}

// 0x80243858
void Struct_8024256C::fn_80243858(const Struct_80007C74* spot) {
    unk34 = spot->z < fn_object()->unk6C->unk10.unk30.z ? 1 : 2;
}

// 0x80243884
Struct_80225C48* Struct_8024256C::fn_80243884() {
    if (unk1A8.unk0 == 0) {
        Struct_80021F3C* o = lbl_804E67C8->fn_8005E4E0(unk1A4);
        if (o != 0) {
            unk1A8 = o->unk58;
        } else {
            return 0;
        }
    }
    return fn_deref<Struct_80225C48>(unk1A8);
}

// 0x80243928
// Releases it
void Struct_8024256C::fn_vt0C() {
    this->~Struct_8024256C();
    fn_80095A24(this);
}

// 0x8024396C
void Struct_8024256C::fn_vt2C(float dt) {
    if (unk30 > 0.0f) {
        unk30 -= dt;
    }
    unk2C += dt;
    fn_802429B4(dt);
    fn_80243530(dt);
}

// 0x802439E4
// Switches it on: it joins the manager's list
bool Struct_8024256C::fn_vt14() {
    if (fn_object() != 0 && fn_object()->unk30 != 0) {
        fn_object()->unk30->unkB0 = &unk1AC;
    }
    Struct_80225C48* manager = fn_80243884();
    if (manager != 0) {
        Struct_80026CAC h = fn_object()->unk58;
        manager->fn_80225F94(h, true);
    }
    fn_80242878(3, true);
    return true;
}

// 0x80243ADC
void Struct_8024256C::fn_80243ADC(Struct_8023009C* light) {
}

// 0x80243AE0
bool Struct_8024256C::fn_80243AE0() {
    return unk28 == 0 && unk30 <= 0.0f;
}

// 0x80243B10
void Struct_8024256C::fn_80243B10(float time) {
    float until = unk1A0 + time;
    unk30 = unk30 > until ? unk30 : until;
}

// 0x80243B34
void fn_80243B34(void* data) {
    Struct_8024256C* p = static_cast<Struct_8024256C*>(data);
    p->unkA8[0].unk14 = 2;
    p->unkA8[0].unk28 = "Idle";
    p->unkA8[1].unk14 = 2;
    p->unkA8[1].unk28 = "RunSideways";
    p->unkA8[2].unk14 = 2;
    p->unkA8[2].unk28 = "RunForward";
    p->unkA8[3].unk14 = 2;
    p->unkA8[3].unk28 = "RunBackward";
    p->unkA8[4].unk14 = 8;
    p->unkA8[4].unk1C = 0.25f;
    p->unkA8[4].unk28 = "Bounce";
}

// 0x80243BF0
bool Struct_8024256C::fn_80243BF0(const Struct_80007C74* v) {
    // NON-MATCHING: first draft
    RwMatrix& m = fn_object()->unk6C->unk10;
    float z = m.unk30.z - v->z;
    float x = m.unk30.x - v->x;
    return x * x + z * z <= unk198 * unk198;
}

// 0x80243C34
void Struct_8024256C::fn_80243C34() {
    unk285 = true;
    unk286 = false;
}

// 0x80243C48
void Struct_8024256C::fn_80243C48() {
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
    mover->fn_vtB8(0.0f);
    mover->fn_vtD0(-1.0f);
}

// The mode part of a springpad (0 if o isn't one)
static inline Struct_8024256C* fn_partOf(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    if (o != 0 && o->fn_vt44() == 0x73u) {
        return static_cast<Struct_8024256C*>(o->unk34);
    }
    return 0;
}

// Starts a move to one of the manager's spots, taking time
static inline bool fn_begin(Struct_8024256C* part, float time) {
    // NON-MATCHING: first draft
    if (part->unk40 != 0) {
        return false;
    }
    if (part->unk28 != 0 || part->unk3C == 0) {
        return false;
    }
    Struct_80225C48* manager = part->fn_80243884();
    Struct_80007C74 pos = part->fn_object()->unk6C->unk10.unk30;
    part->unk40 = manager->fn_80225E2C()->fn_802356CC(&pos, 1);
    if (part->unk40 == 0) {
        return false;
    }
    part->unk294 = time;
    return true;
}

// BOShuffleLocation(time): starts the move (1 if it did)
// 0x80243CA4
int fn_80243CA4(gmThread* a_thread) {
    Struct_80021F3C* o = static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks());
    Struct_8024256C* part = fn_partOf(o);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(time, 0);
    a_thread->PushInt(fn_begin(part, time));
    return GM_OK;
}

static gmFunctionEntry lbl_804E5FC4[] = {
    { "BOShuffleLocation", fn_80243CA4 },
};

// Registers the script function
// 0x80243EEC
void fn_80243EEC(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_804E5FC4, 1);
}

// The callback unk_8024256C's part keeps at 0x1CC: does nothing
// 0x80243F18
void fn_80243F18() {
}
