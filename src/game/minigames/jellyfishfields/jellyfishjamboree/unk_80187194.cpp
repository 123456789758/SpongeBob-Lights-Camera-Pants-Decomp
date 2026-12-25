// Jellyfish Jamboree: The end of the jellyfish manager (the functions its script calls and the ones
// that call it) and the net catcher's part: a character whose net on a pole catches jellyfish and
// slings them out again, steered by a pad or by the computer, with powerups and the functions its
// script calls. The file name and the names in it are made up.
// NON-MATCHING: 20 functions
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_80187194.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_801935E8.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017B4CC.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017BA64.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017BBC0.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8018507C.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8018C3A0.h"
#include "game/util/unk_8018CA60.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "game/system/unk_800CB2A0.h"
#include "game/system/unk_800DA790.h"
#include "game/rendering/unk_8010BC20.h"
#include "game/system/unk_800DA9D0.h"
#include "game/unk_ids.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_80190E74.h"
#include "engine/math/unk_80007C74.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_8009D3A8.h"
#include "engine/system/unk_80020014.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <string.h>
#include <new>
#include "gmVector3Lib.h"

#pragma explicit_zero_data on

// The default constructor is inlined in this file (unk_80007BC8.cpp has the copy that's linked)
inline Struct_80007C74::Struct_80007C74() {}

// v as a unit vector (zero if it has no length)
static inline Struct_80007C74 fn_unit(const Struct_80007C74& v) {
    float len = sqrtf(fn_dot(v, v));
    if (len == 0.0f) {
        return Struct_80007C74(0.0f, 0.0f, 0.0f);
    }
    return v * (1.0f / len);
}

static inline void fn_setPhase(Struct_8001C9D4& a, float phase) {
    if (a.unk4 != 0) {
        a.unk4->fn_setPhase(phase);
    }
}

// Whether the controller's animations are all there
static inline bool fn_loaded(const Struct_8001CAB8& c) {
    return c.unkCC && c.unkCD;
}

// The object part is on
static inline Struct_80021F3C* fn_owner(const Struct_80187194* part) {
    return part->Struct_80023F8C::unk4;
}

// The pad's button for b (through its button map)
static inline int fn_button(const Struct_80029550* pad, int b) {
    return pad->unkC != 0 ? pad->unkC[b] : b;
}
static inline bool fn_held(const Struct_80029550* pad, int b) {
    return (pad->unk18 & (1 << fn_button(pad, b))) != 0;
}
static inline bool fn_pressed(const Struct_80029550* pad, int b) {
    unsigned char i = fn_button(pad, b);
    return (pad->unk18 & (1 << i)) != 0 && (pad->unk14 & (1 << i)) == 0;
}

// Adds a vector parameter to the call of a script function
static inline void fn_addParam(const Struct_80007C74& v) {
    gmCallScript::AddParamUser(gmVector3_Create(gmCallScript::Thread()->GetMachine(), &v.x));
}

// Call the script function name of o, if it has one, with the given parameters

// 0x8018B8A0
inline void fn_8018B8A0(const Struct_80021F3C* o, const char* name, const Struct_80007C74& a,
                        const Struct_80007C74& b) {
    if (fn_beginScript(o, name)) {
        fn_addParam(a);
        fn_addParam(b);
        gmCallScript::End();
    }
}

// 0x8018BB8C
inline void fn_8018BB8C(const Struct_80021F3C* o, const char* name, const Struct_80007C74& a,
                        const Struct_80021F3C* other, const int& n) {
    if (fn_beginScript(o, name)) {
        fn_addParam(a);
        gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(other->unk24)->fn_8004724C());
        gmCallScript::AddParamInt(n);
        gmCallScript::End();
    }
}

// 0x8018BEB8
inline void fn_8018BEB8(const Struct_80021F3C* o, const char* name, const int& a) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(a);
        gmCallScript::End();
    }
}

// 0x8018C124
inline void fn_8018C124(const Struct_80021F3C* o, const char* name, const float& a) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamFloat(a);
        gmCallScript::End();
    }
}

// The catcher part of the thread's object (0 if it isn't a catcher's object)
static inline Struct_80187194* fn_thisCatcher(gmThread* a_thread) {
    Struct_80021F3C* o = static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks());
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x52u) {
        return 0;
    }
    return static_cast<Struct_80187194*>(o->unk34);
}

// 0x80187194
Struct_80187194::Struct_80187194()
    : unk60C(false), unk644(false), unk6A8(0.0f), unk6AC(0.0f), unk6B0(0.0f), unk6B4(0.0f),
      unk6B8(0.0f), unk6BC(0.0f), unk6C0(0.0f), unk6C4(0.0f), unk6C8(0.0f), unk6CC(0.0f),
      unk6D0(0.0f), unk6D4(0.0f), unk6D8(0.0f), unk6DC(0.0f), unk6E0(0.0f), unk6E4(0.0f),
      unk6E8(0.0f) {
    unk5DC = 1;
    unk5FD = false;
    unk5F0 = 0;
    unk5F4 = 0.0f;
    unk5F9 = false;
    unk5FA = false;
    unk5FB = false;
    unk5FC = false;
    unk5F8 = false;
    unk6EC.unk0 = 0;
    unk634 = 0.0f;
    unk630 = 0;
    unk6F8 = 0;
    unk648.x = 0.0f;
    unk648.y = 0.0f;
    unk648.z = 0.0f;
    unk654 = 0.0f;
    unk658 = 0.0f;
    unk65C = 0.0f;
    unk660 = 0.0f;
    unk664 = false;
    for (int i = 0; i < 5; i++) {
        unk668[i] = Struct_80007C74(0.0f, 0.0f, 0.0f);
    }
    unk6A4 = 0;
}

// 0x80187328
Struct_80187194::~Struct_80187194() {
    if (unk6F8 != 0) {
        unk6F8->~Struct_801AB790();
        fn_80095A24(unk6F8);
    }
}

// 0x801873F8
Struct_80187194* fn_801873F8(Struct_80021F3C* o, Struct_800BEBE8_Data* data) {
    Struct_80187194* part = (Struct_80187194*)fn_800959F4(sizeof(Struct_80187194), 0);
    new (part) Struct_80187194;
    part->fn_vt10(o);
    part->fn_800BEBE8(data, true);
    memset(&part->unk6F0, 0, sizeof(part->unk6F0));
    part->unk6F0.unk0 = true;
    part->unk6F0.unk4 = 0.0f;
    if (o->unk28 != 0 && o->unk28->fn_vt4C() == 3) {
        o->unk28->fn_vt64(0x409);
    }
    fn_8018B7D8(lbl_804E6770);
    return part;
}

// 0x801874DC
void Struct_80187194::fn_vt0C() {
    this->~Struct_80187194();
    fn_80095A24(this);
}

// 0x80187520
bool Struct_80187194::fn_vt14() {
    bool r = Struct_800BE874::fn_vt14();
    fn_80187AD4(unk5DC, true);
    return r;
}

// 0x8018756C
void Struct_80187194::fn_8018756C() {
    if (!fn_vt48()) {
        unk6F8 = (Struct_801AB790*)fn_800959F4(sizeof(Struct_801AB790), 0);
        new (unk6F8) Struct_801AB790;
        Struct_80026CAC h = Struct_80023F8C::unk4->unk58;
        unk6F8->fn_801ABA14(&h);
        unk6F8->fn_801B0C04();
    }
    unk6A8 = fn_scriptFloat(Struct_80023F8C::unk4, "m_whirlpoolStunTimeMin", 0.0f);
    unk6AC = fn_scriptFloat(Struct_80023F8C::unk4, "m_whirlpoolStunTimeMax", 1.0f);
    unk6B0 = fn_scriptFloat(Struct_80023F8C::unk4, "m_launchSpreadMultiplier", 1.2f);
    unk6B4 = fn_scriptFloat(Struct_80023F8C::unk4, "m_netRadiusCatch", 0.4f);
    unk6B8 = fn_scriptFloat(Struct_80023F8C::unk4, "m_maxExtendTime", 2.0f);
    unk6BC = fn_scriptFloat(Struct_80023F8C::unk4, "m_telescopicPoleMaxScanRange", 50.0f);
    unk6C0 = fn_scriptFloat(Struct_80023F8C::unk4, "m_telescopicPoleExtensionExtraLength", 0.0f);
    unk6C4 = fn_scriptFloat(Struct_80023F8C::unk4, "m_netBlockExtrusionZAxis", 0.4f);
    unk6C8 = fn_scriptFloat(Struct_80023F8C::unk4, "m_minNetSlingReleaseTime", 0.45f);
    unk6CC = fn_scriptFloat(Struct_80023F8C::unk4, "m_slingshotForceMultiplier", 4.0f);
    unk6D0 = fn_scriptFloat(Struct_80023F8C::unk4, "m_botSwipeRateDelayMin", 0.25f);
    unk6D4 = fn_scriptFloat(Struct_80023F8C::unk4, "m_botSwipeRateDelayMax", 1.0f);
    unk6D8 = fn_scriptFloat(Struct_80023F8C::unk4, "m_lowerBotSpeedMultiplier", 0.5f);
    unk6DC = fn_scriptFloat(Struct_80023F8C::unk4, "m_animExtensionBegin", 0.45f);
    unk6E0 = fn_scriptFloat(Struct_80023F8C::unk4, "m_animExtensionEnd", 0.45f);
    unk6B8 = fn_scriptFloat(Struct_80023F8C::unk4, "m_maxExtendTime", 2.0f);
    unk6E4 = fn_scriptFloat(Struct_80023F8C::unk4, "m_acceptableReturnRangeXMin", -4.8f);
    unk6E8 = fn_scriptFloat(Struct_80023F8C::unk4, "m_acceptableReturnRangeXMax", 4.6f);
}

// 0x8018782C
void Struct_80187194::fn_8018782C() {
    if (!unk664 && fn_loaded(unk68)) {
        reinterpret_cast<Struct_8019D054*>(&unk39C[8])->fn_8019D054("freeze_here", &unk660);
        unk660 /= unk39C[8].unk0 != 0 ? unk39C[8].unk0->unk8 : 0.0f;
        unk664 = true;
    }
}

// 0x801878E4
void Struct_80187194::fn_vt18() {
    Struct_800BE874::fn_vt18();
}

// 0x80187904
void Struct_80187194::fn_vt58() {
    unk39C[0].unk14 = 2;
    unk39C[0].unk28 = "Idle";
    unk39C[1].unk14 = 2;
    unk39C[1].unk28 = "Walk";
    unk39C[2].unk14 = 2;
    unk39C[2].unk28 = "Run";
    unk39C[3].unk14 = 2;
    unk39C[3].unk28 = "Turn";
    unk39C[4].unk14 = 8;
    unk39C[4].unk28 = "NetSwipe";
    unk39C[4].unk18 = 0.0f;
    unk39C[4].unk1C = 0.2f;
    unk39C[5].unk14 = 2;
    unk39C[5].unk28 = "SlingIdle";
    unk39C[6].unk14 = 8;
    unk39C[6].unk28 = "SlingPull";
    unk39C[6].unk18 = 0.15f;
    unk39C[6].unk1C = 0.1f;
    unk39C[7].unk14 = 8;
    unk39C[7].unk28 = "SlingShot";
    unk39C[7].unk18 = 0.15f;
    unk39C[7].unk1C = 0.15f;
    unk39C[8].unk14 = 8;
    unk39C[8].unk28 = "WhirlpoolFlung";
    unk39C[8].unk18 = 0.1f;
    unk39C[8].unk1C = 0.15f;
    unk39C[9].unk14 = 2;
    unk39C[9].unk28 = "WhirlpoolIdle";
    unk39C[9].unk18 = 0.2f;
    unk39C[10].unk14 = 8;
    unk39C[10].unk28 = "Zapped";
    unk39C[10].unk18 = 0.05f;
    unk39C[10].unk1C = 0.05f;
    unk39C[11].unk14 = 2;
    unk39C[11].unk28 = "Dance";
    unk39C[11].unk18 = 0.2f;
}

// 0x80187AD4
void Struct_80187194::fn_80187AD4(int state, bool force) {
    // NON-MATCHING: first draft
    if (force || state != unk5DC) {
        switch (unk5DC) {
        case 1:
            break;
        case 0: {
            Struct_800331EC* m =
                static_cast<Struct_800331EC*>(Struct_80023F8C::unk4->unk28);
            m->fn_vt64(0x409);
            m->fn_vt98(0.0f);
            m->fn_vt54(0);
            break;
        }
        }
        switch (state) {
        case 0: {
            Struct_800331EC* m =
                static_cast<Struct_800331EC*>(Struct_80023F8C::unk4->unk28);
            m->fn_vt64(0x400);
            m->fn_vt98(unk39C[2].unk0 != 0 ? unk39C[2].unk0->unk14 : 0.0f);
            m->fn_vt54(0);
            break;
        }
        }
        unk5DC = state;
    }
}

// 0x80187C08
void Struct_80187194::fn_vt2C(float dt) {
    // NON-MATCHING: first draft
    fn_player()->unk98 = false;
    if (unk630 != 0 && unk634 > 0.0f) {
        unk634 -= dt;
        if (unk634 <= 0.0f) {
            fn_8018AB5C(0, 0.0f);
        }
    }
    if (unk654 > 0.0f) {
        unk654 -= dt;
    }
    if (unk6EC.unk0 != 0) {
        switch (unk5DC) {
        case 1:
        default:
            fn_80188800(dt);
            fn_80188ED4(dt);
            break;
        case 3:
            if (!fn_80188E20(0)) {
                fn_80187AD4(1, false);
            }
            break;
        case 0:
            fn_80189E14(dt);
            break;
        case 2:
            break;
        }
    }
    if (Struct_80023F8C::unk4 != 0) {
        Struct_8001DA18* anim = Struct_80023F8C::unk4->unk30;
        Struct_800331EC* mover =
            static_cast<Struct_800331EC*>(Struct_80023F8C::unk4->unk28);
        unk68.fn_8001CE00(anim);
        fn_8018A18C(dt, mover, anim);
        unk68.fn_8001CE54();
    }
    Struct_80007C74 p = fn_posOf(Struct_80023F8C::unk4);
    if (unk644) {
        unk648 = p - unk638;
    } else {
        unk648 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    }
    unk638 = p;
    unk644 = true;
    fn_vt70(dt);
}

// 0x80187E68
void Struct_80187194::fn_80187E68(Struct_80023FF8* camera, Struct_80029550* pad,
                                  Struct_800331EC* mover) {
    // NON-MATCHING: first draft
    float ax = pad->fn_80029FFC(0) / 127.0f;
    float ay = pad->fn_80029FFC(1) / 127.0f;
    mover->fn_vt64(0x400);
    RwMatrix* m = RwFrameGetLTM(camera->unk6C);
    Struct_80007C74 at(m->unk20.x, 0.0f, m->unk20.z);
    Struct_80007C74 right(m->unk0.x, 0.0f, m->unk0.z);
    Struct_80007C74 dir(0.0f, 0.0f, 0.0f);
    Struct_80007C74 forward = fn_unit(at);
    dir += forward * -ay;
    Struct_80007C74 side = fn_unit(right);
    dir += side * -ax;
    dir *= unk144;
    float top = unk68.unkD4;
    float speed = top * fn_length(dir);
    float max = unk144 * top;
    if (speed > max) {
        speed = max;
    }
    if (speed < unk144 / 10.0f) {
        speed = 0.0f;
    }
    fn_normalize(dir);
    speed = fn_random(speed, 0.8f * speed);
    mover->fn_vt98(speed);
    if (speed > 0.000001f) {
        bool turn = true;
        if (unk5F0 == 1) {
            turn = false;
            fn_80188550(&dir);
        }
        mover->fn_vt8C(&dir);
        mover->fn_vt68(1);
        if (turn) {
            mover->fn_vt54(1);
        } else {
            mover->fn_vt54(2);
        }
    } else {
        mover->fn_vt54(0);
    }
}

// 0x80188550
void Struct_80187194::fn_80188550(Struct_80007C74* dir) {
    // NON-MATCHING: first draft
    bool blocked = false;
    Struct_80007C74 sum(0.0f, 0.0f, 0.0f);
    for (int i = 0; i < 5; i++) {
        const Struct_80007C74& n = unk668[i];
        if (!fn_isZero(n) && fn_dot(n, *dir) < 0.9f) {
            blocked = true;
            break;
        }
        sum += n;
    }
    if (blocked) {
        unk668[0] = *dir;
        for (int i = 1; i < 5; i++) {
            unk668[i] = Struct_80007C74(0.0f, 0.0f, 0.0f);
        }
    } else {
        unk668[unk6A4++] = *dir;
        if (unk6A4 >= 5) {
            unk6A4 = 0;
        }
        *dir = sum + *dir;
        fn_normalize(*dir);
    }
}

// 0x80188800
void Struct_80187194::fn_80188800(float dt) {
    // NON-MATCHING: first draft
    Struct_800331EC* mover =
        static_cast<Struct_800331EC*>(Struct_80023F8C::unk4->unk28);
    if (unk148 >= 0) {
        Struct_8010BFDC* view = lbl_804E6A20->fn_get(unk14C);
        Struct_80023FF8* camera = view != 0 ? view->fn_8010C1A0() : 0;
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        bool ok = pad != 0 && !fn_80189F98();
        if (ok) {
            if (camera != 0) {
                fn_80187E68(camera, pad, mover);
                if (fn_pressed(pad, 0x4E) && !unk610.fn_8019D1E8()) {
                    fn_80189ADC(0);
                }
                bool swing = fn_held(pad, 0x4F);
                if (!swing) {
                    swing = fn_held(pad, 0x50);
                }
                if (unk5F9) {
                    fn_80189734();
                } else if (swing && !unk610.fn_8019D1E8()) {
                    bool keep = true;
                    if (unk5F0 == 1 && unk6B8 >= 0.0f && unk5F4 >= unk6B8) {
                        keep = false;
                        fn_80189734();
                    }
                    if (keep) {
                        fn_80189ADC(1);
                    }
                } else if (!swing) {
                    fn_80189734();
                }
            }
        } else {
            mover->fn_vt54(0);
        }
    } else {
        if (unk6F0.unk4 <= 0.0f) {
            if (unk6F8 != 0) {
                if (unk6F0.unk0) {
                    fn_800C0580(mover);
                }
                fn_80189E18(dt);
                if (unk6F0.unk0) {
                    fn_800BFA38(mover, true, dt);
                }
            }
        } else {
            unk6F0.unk4 -= dt;
        }
    }
}

// 0x80188AF4
bool Struct_80187194::fn_80188AF4() {
    return unk5E0.unk4 != 0;
}

// 0x80188B08
void Struct_80187194::fn_80188B08() {
    // NON-MATCHING: first draft
    while (fn_80188E20(0)) {
        Struct_80007C74 p = fn_posOf(Struct_80023F8C::unk4);
        Struct_80007C74 t = fn_8018AF2C();
        Struct_80007C74 d = t - p;
        fn_80188BC8(&d);
    }
}

// 0x80188BC8
Struct_80021F3C* Struct_80187194::fn_80188BC8(const Struct_80007C74* dir) {
    return unk5E0.unk4 != 0 ? fn_80188C04(&unk5E0, dir) : 0;
}

// Takes the last one off list
static inline Struct_80026CAC fn_pop(Struct_80009A94<Struct_80026CAC>* list) {
    Struct_80026CAC h = list->unk0[list->unk4 - 1];
    list->unk4--;
    return h;
}

// 0x80188C04
Struct_80021F3C* Struct_80187194::fn_80188C04(Struct_80009A94<Struct_80026CAC>* list,
                                              const Struct_80007C74* dir) {
    // NON-MATCHING: first draft
    if (list->unk4 == 0) {
        return 0;
    }
    Struct_80021F3C* o = fn_lookUp(fn_pop(list));
    if (o != 0) {
        fn_8017BA3C(o)->fn_8017FA4C(fn_801895F0(), false);
        fn_8017BA3C(o)->fn_80182C20(fn_8018AF2C(), *dir);
        fn_8018B8A0(fn_owner(this), "OnJellyfishReleased", fn_8018AF2C(), *dir);
        return o;
    }
    return 0;
}

// 0x80188D4C
bool Struct_80187194::fn_80188D4C(Struct_80021F3C* o, bool on, float dt) {
    // NON-MATCHING: first draft
    if (fn_80188EC0()) {
        return false;
    }
    bool r = unk610.fn_8019D310(o, dt, on);
    if (unk610.fn_8019D22C()) {
        fn_800DA790(Struct_80023F8C::unk4, "OnWhirlpoolEnter");
        unk5F8 = false;
    } else if (unk610.fn_8019D27C()) {
        fn_800DA790(Struct_80023F8C::unk4, "OnWhirlpoolExit");
    }
    return r;
}

// 0x80188E20
bool Struct_80187194::fn_80188E20(Struct_8017C9BC* part) {
    if (part != 0 && unk5F0 != 0) {
        return false;
    }
    if (part != 0) {
        Struct_80021F3C* o = part->Struct_80023F8C::unk4;
        if (o != fn_lookUp(unk6EC)) {
            return false;
        }
    }
    return unk5E0.unk4 != 0;
}

// 0x80188EC0
bool Struct_80187194::fn_80188EC0() {
    return unk5F0 != 0;
}

// 0x80188ED4
void Struct_80187194::fn_80188ED4(float dt) {
    if (unk5F0 != 0) {
        switch (unk5F0) {
        case 1:
            fn_80188F58();
            break;
        case 2:
            break;
        case 3:
        case 4:
            fn_80188F5C();
            break;
        }
        unk5F4 += dt;
    }
}

// 0x80188F58
void Struct_80187194::fn_80188F58() {
}

// 0x80188F5C
void Struct_80187194::fn_80188F5C() {
    // NON-MATCHING: first draft
    bool sweeping = fn_8018A788();
    if (sweeping && unk5FC) {
        unk5FB = true;
    }
    if (fn_room() == 0 || !unk5FA || unk39C[4].unk4 == 0) {
        return;
    }
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(Struct_80023F8C::unk4->unk50);
    if (world != 0) {
        Struct_80007C74 net = fn_8018AF2C();
        Struct_80007C74 last;
        if (!unk60C) {
            last = net;
        } else {
            last = unk600;
        }
        bool first = true;
        float r2 = fn_801896C0();
        Struct_80007C74 at(fn_facing(Struct_80023F8C::unk4).x, 0.0f, fn_facing(Struct_80023F8C::unk4).z);
        fn_normalize(at);
        Struct_80007C74 end = last + at * unk6BC;
        float wide = 2.0f * r2;
        for (unsigned int i = 0; i < world->unk19C.unk4; i++) {
            Struct_80021F3C* j = fn_lookUp(world->unk19C.unk0[i]);
            if (j != 0 && fn_8017BA3C(j)->fn_80182AD4()) {
                Struct_80007C74 jp = fn_posOf(j);
                if (sweeping && unk5FC && fn_8018AB1C(false) && first &&
                    fn_8018CB80(last.x, last.z, end.x, end.z, jp.x, jp.z) <= wide) {
                    fn_8017C010(fn_801895F0(),
                                unk6C0 + fn_distance(fn_posOf(Struct_80023F8C::unk4), jp));
                }
                float d2 = fn_8018CB80(last.x, last.z, net.x, net.z, jp.x, jp.z);
                if (first && d2 <= r2) {
                    fn_8017BA3C(j)->fn_8017FA4C(fn_801895F0(), true);
                    unk5E0.fn_80009A94(j->unk58);
                    if (sweeping && fn_8018AB1C(false)) {
                        fn_8017BFBC(fn_801895F0());
                    }
                    first = false;
                    fn_8018BB8C(fn_owner(this), "OnJellyfishNetted", fn_8018AF2C(), j,
                                unk5E0.unk4);
                } else {
                    fn_8017BA3C(j)->fn_80183880(d2, fn_801895F0());
                }
            }
        }
        if (sweeping) {
            unk5FC = false;
        }
        unk600 = net;
        unk60C = true;
    }
}

// 0x8018958C
float Struct_80187194::fn_8018958C(bool b) {
    if (b) {
        if (fn_8018AB1C(false)) {
            return fn_8017C2FC(fn_801895F0());
        }
        return fn_player()->unkA8;
    }
    return unk6C4;
}

// 0x801895F0
Struct_80021F3C* Struct_80187194::fn_801895F0() {
    return Struct_80023F8C::unk4;
}

// 0x801895F8
Struct_80021F3C* Struct_80187194::fn_801895F8() {
    // NON-MATCHING: first draft
    if (unk6FC.unk0 == 0) {
        const char* name = "OBJ_manager";
        name = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24)->fn_800476D4("m_managerObjectName", name);
        if (name != 0) {
            Struct_80021F3C* o = Struct_80023F8C::unk4->unk50->fn_8005E4E0(name);
            if (o != 0) {
                unk6FC = o->unk58;
                return o;
            }
        }
        return 0;
    }
    return fn_lookUp(unk6FC);
}

// 0x801896C0
float Struct_80187194::fn_801896C0() {
    // NON-MATCHING: first draft
    float r = fn_8018AAF0();
    float wide = 1.2f * unk6B4;
    r = r * (unk6B4 - wide) + wide;
    return r * r;
}

// 0x80189704
float Struct_80187194::fn_80189704(unsigned int i) {
    return unk6B0 * i + unk6CC;
}

// 0x80189734
void Struct_80187194::fn_80189734() {
    if (unk5F0 == 1) {
        if (unk5F4 <= unk6C8) {
            unk5F9 = true;
            return;
        }
        Struct_80007C74 at = fn_facing(Struct_80023F8C::unk4);
        fn_normalize(at);
        float speed = fn_80189C38();
        for (unsigned int i = 0; i < unk5E0.unk4; i++) {
            Struct_80021F3C* o = fn_lookUp(unk5E0.unk0[i]);
            if (o != 0) {
                fn_8017BA3C(o)->fn_8017FA4C(Struct_80023F8C::unk4, false);
                float s = speed * fn_80189704(i);
                if (unk630 == 3) {
                    Struct_80021F3C* extractor = fn_lookUp(unk6EC);
                    if (extractor != 0) {
                        fn_8017BA3C(o)->fn_80182E78(s, fn_801895F0(), fn_8018AF2C(), at, extractor);
                        fn_8017BA3C(o)->fn_8018310C(extractor);
                    }
                } else {
                    fn_8017BA3C(o)->fn_80182E78(s, fn_801895F0(), fn_8018AF2C(), at, 0);
                }
            }
        }
        unk5E0.fn_resize(0);
        fn_80189CA4();
    }
    unk5F9 = false;
}

// 0x80189ADC
void Struct_80187194::fn_80189ADC(int mode) {
    // NON-MATCHING: first draft
    if (unk5F0 == 0) {
        switch (mode) {
        case 1:
            if (unk5E0.unk4 != 0) {
                unk5F0 = 1;
                fn_800DA790(Struct_80023F8C::unk4, "OnNetExtendBegin");
            }
            break;
        case 0:
            if (unk654 <= 0.0f) {
                float delay = 0.0f;
                if (unk6F8 != 0) {
                    float max = unk6D0;
                    float min = unk6D4;
                    delay = fn_random(min, max);
                }
                unk654 = delay;
                if (fn_room() == 0) {
                    fn_800DA790(Struct_80023F8C::unk4, "OnNetSwipeFail");
                } else {
                    unk5F0 = 3;
                    unk5FB = false;
                    unk5FC = false;
                    fn_8018AB1C(true);
                    int n = unk5E0.unk4;
                    fn_8018BEB8(Struct_80023F8C::unk4, "OnNetSwipeBegin", n);
                }
            }
            break;
        }
        if (unk5F0 != 0) {
            unk5F4 = 0.0f;
            unk5F8 = false;
            unk5FA = false;
            unk60C = false;
        }
    }
}

// 0x80189C38
float Struct_80187194::fn_80189C38() {
    if (unk39C[6].unk4 != 0) {
        return unk39C[6].fn_phase();
    }
    return fn_clamp(unk5F4 / (unk39C[6].unk0 != 0 ? unk39C[6].unk0->unk8 : 0.0f), 0.0f, 1.0f);
}

// 0x80189CA4
void Struct_80187194::fn_80189CA4() {
    // NON-MATCHING: first draft
    if (unk5F0 == 3) {
        fn_8017C2F0(Struct_80023F8C::unk4);
        unk5F0 = 0;
        int n = unk5E0.unk4;
        fn_8018BEB8(Struct_80023F8C::unk4, "OnNetSwipeEnd", n);
    } else if (unk5F0 == 1) {
        float phase = fn_80189C38();
        unk68.fn_8001CE00(Struct_80023F8C::unk4->unk30);
        unk39C[7].unkC = 1.0f;
        unk68.fn_8001CE54();
        unk5F8 = true;
        unk5F4 = 0.0f;
        fn_setPhase(unk39C[7], 1.0f - phase);
        unk5F0 = 2;
        fn_8018C124(Struct_80023F8C::unk4, "OnNetExtendRelease", phase);
    } else {
        unk5F0 = 0;
    }
}

// 0x80189E14
void Struct_80187194::fn_80189E14(float dt) {
}

// 0x80189E18
void Struct_80187194::fn_80189E18(float dt) {
    if (unk6F8 != 0) {
        Struct_800331EC* mover =
            static_cast<Struct_800331EC*>(Struct_80023F8C::unk4->unk28);
        bool free = !fn_80189F98();
        if (free) {
            float a = unk144;
            float r = fn_8018AAF0();
            float lo = a * unk6D8;
            mover->fn_vt98(r * (a - lo) + lo);
        }
        unk6F8->fn_801ABA3C(dt, free);
        if (unk5F9) {
            fn_80189734();
        } else if (unk6F8->unk9) {
            bool keep = true;
            if (unk5F0 == 1 && unk6B8 >= 0.0f && unk5F4 >= unk6B8) {
                keep = false;
                fn_80189734();
            }
            if (keep) {
                fn_80189ADC(1);
            }
        } else {
            fn_80189734();
        }
        if (unk6F8->unk8 && !unk610.fn_8019D1E8()) {
            fn_80189ADC(0);
        }
    }
}

// 0x80189F98
bool Struct_80187194::fn_80189F98() {
    // NON-MATCHING: first draft
    if (unk610.fn_8019D448(0.2f)) {
        return true;
    }
    if (fn_player()->unk84) {
        return true;
    }
    if (unk39C[8].unk4 != 0) {
        return true;
    }
    Struct_80021F3C* manager = fn_801895F8();
    if (manager != 0 && fn_8017BBA0(fn_801895F8())->fn_801858A0(0)) {
        return true;
    }
    if (unk5DC == 2) {
        return true;
    }
    return unk5F0 == 4;
}

// 0x8018A18C
void Struct_80187194::fn_8018A18C(float dt, Struct_800331EC* mover, Struct_8001DA18* anim) {
    // NON-MATCHING: first draft
    if (unk610.fn_8019D448(0.2f)) {
        if (unk610.unkE) {
            if (!fn_8018A6A4(dt)) {
                return;
            }
            Struct_80021F3C* o = unk610.fn_8019D194();
            if (o != 0) {
                fn_whirlpool(o)->fn_80191064();
            }
        } else {
            unk658 = unk65C = 0.0f;
            unk39C[9].unkC = 1.0f;
            return;
        }
    }
    if (unk39C[8].unk4 != 0) {
        if (fn_8018A6A4(dt)) {
            unk39C[0].unkC = 1.0f;
        }
        return;
    }
    if (unk5DC == 2) {
        float w = 0.0f;
        if (fn_8019B028(&unk39C[10], &unk5F8, &w)) {
            unk39C[0].unkC = 1.0f;
            fn_80187AD4(1, false);
        }
        if (w >= 0.15f) {
            fn_80188B08();
        }
        return;
    }
    if (fn_8018A79C(dt)) {
        return;
    }
    Struct_80021F3C* manager = fn_801895F8();
    if (manager != 0 && fn_8017BBA0(fn_801895F8())->fn_801858A0(0)) {
        unk39C[11].unkC = 1.0f;
        return;
    }
    float speed = fn_length(*mover->fn_vtFC());
    if (mover->fn_vt50() & 4) {
        unk39C[0].unkC = 1.0f;
        return;
    }
    if (unk68.fn_8001CF74(speed, &unk39C[0], &unk39C[2])) {
        if (speed > 0.001f) {
            unk39C[2].unkC = 1.0f;
            unk39C[0].unkC = -1.0f;
            anim->fn_vt64(speed, 8);
        }
    } else if (!unk68.fn_8001CF74(speed, &unk39C[2], &unk39C[2]) &&
               unk68.fn_8001CF74(speed, &unk39C[2], 0)) {
        anim->fn_vt64(speed, 0x10);
    }
}

// 0x8018A6A4
bool Struct_80187194::fn_8018A6A4(float dt) {
    unk39C[8].unkC = 1.0f;
    if (unk39C[8].unk4 != 0) {
        unk39C[8].unk4->unk2C = 0.0f;
    }
    if (unk65C <= 0.0f) {
        if (fn_8019B244(&unk39C[8], dt, unk660) >= unk660) {
            unk658 = 0.0f;
            unk65C = fn_random(unk6A8, unk6AC);
        }
    } else if (unk658 < unk65C) {
        unk658 += dt;
    } else if (fn_8019B244(&unk39C[8], dt, 1.0f) >= 1.0f) {
        unk39C[8].unkC = -1.0f;
        return true;
    }
    return false;
}

// 0x8018A788
bool Struct_80187194::fn_8018A788() {
    return unk5F0 == 3;
}

// 0x8018A79C
bool Struct_80187194::fn_8018A79C(float dt) {
    // NON-MATCHING: first draft
    switch (unk5F0) {
    case 3:
    case 4: {
        bool swipe = unk5F0 == 3;
        Struct_8001C9D4* a = &unk39C[4];
        if (fn_8019B028(a, &unk5F8, 0)) {
            unk39C[0].unkC = 1.0f;
            fn_80189CA4();
        } else {
            if (unk39C[4].unk4 != 0) {
                unk39C[4].unk4->unk2C = 0.0f;
            }
            if (unk5F4 <= 0.15f) {
                unk39C[4].unkC = unk5F4 / 0.15f;
                fn_setPhase(unk39C[4], 0.0f);
                if (unk5F0 == 4) {
                    unk5FA = true;
                }
            } else {
                unk5FA = true;
                unk39C[4].unkC = 1.0f;
                float rate = 1.0f;
                if (unk5F0 == 3) {
                    rate = 2.0f;
                    rate = fn_random(rate, 0.8f * rate);
                }
                float begin = unk6DC;
                float last = unk6E0;
                float end = 1.0f;
                if (swipe) {
                    if (fn_8018AB1C(false)) {
                        fn_8017C330(Struct_80023F8C::unk4, dt, &rate);
                    }
                    if (!unk5FB) {
                        end = begin;
                    } else if (fn_8017C2D4(Struct_80023F8C::unk4) <= 0.000001f) {
                        end = 1.0f;
                        unk5FC = false;
                    } else {
                        end = last;
                        if (fn_player()->unk99) {
                            fn_8017C288(Struct_80023F8C::unk4);
                        }
                    }
                }
                if (unk39C[4].fn_phase() >= last) {
                    unk5FA = false;
                }
                if (fn_8019B244(a, rate * dt, end) >= end && swipe && !unk5FB) {
                    unk5FC = true;
                }
            }
            if (unk39C[4].fn_phase() < 0.999999f) {
                return true;
            }
        }
        break;
    }
    case 1:
        if (fn_8019B028(&unk39C[6], &unk5F8, 0)) {
            unk39C[5].unkC = 1.0f;
        }
        return true;
    case 2: {
        if (fn_8019B028(&unk39C[7], &unk5F8, 0)) {
            unk39C[0].unkC = 1.0f;
            fn_80189CA4();
        }
        if (unk39C[7].fn_phase() < 1.0f) {
            return true;
        }
        break;
    }
    }
    return false;
}

// 0x8018AAF0
float Struct_80187194::fn_8018AAF0() {
    return fn_800BF968(0, true, unk150);
}

// 0x8018AB1C
bool Struct_80187194::fn_8018AB1C(bool save) {
    if (save || unk5F0 == 0) {
        bool r = unk630 == 1;
        if (save) {
            unk5FD = r;
        }
        return r;
    }
    return unk5FD;
}

// 0x8018AB5C
void Struct_80187194::fn_8018AB5C(int powerup, float time) {
    // NON-MATCHING: first draft
    int old = unk630;
    bool changed = powerup != old;
    unk630 = powerup;
    unk634 = time;
    switch (old) {
    case 2:
        if (fn_801895F8() != 0) {
            fn_8017BBA0(fn_801895F8())->fn_80185800(false, fn_801895F0());
        }
        break;
    default:
        break;
    }
    switch (powerup) {
    case 1:
        break;
    case 2:
        if (fn_801895F8() != 0) {
            fn_8017BBA0(fn_801895F8())->fn_80185800(true, fn_801895F0());
        }
        break;
    case 0:
        if (changed) {
            fn_800DA790(Struct_80023F8C::unk4, "OnPowerupReset");
        }
        break;
    }
}

// 0x8018AEB8
Struct_80007C74 Struct_80187194::fn_8018AEB8() {
    Struct_80021F3C* o = fn_8018AFB8();
    if (o != 0) {
        Struct_80007C74 p = fn_posOf(o);
        return p;
    }
    return lbl_804C0F60;
}

// 0x8018AF2C
Struct_80007C74 Struct_80187194::fn_8018AF2C() {
    if (Struct_80023F8C::unk4->fn_80022E30() != 0 && fn_player()->unkA0 >= 0 &&
        Struct_80023F8C::unk4->unk30 != 0) {
        return Struct_80023F8C::unk4->unk30->fn_8002B0CC(fn_player()->unkA0, false);
    }
    return lbl_804C0F60;
}

// 0x8018AFB8
Struct_80021F3C* Struct_80187194::fn_8018AFB8() {
    return fn_lookUp(unk6EC);
}

// 0x8018B00C
// JJ_SetScriptedState(on): whether a script moves the catcher
int fn_8018B00C(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_80187194* part = fn_thisCatcher(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (on != 0) {
        part->fn_80187AD4(0, false);
    } else {
        part->fn_80187AD4(1, false);
    }
    if (fn_lookUp(part->unk6EC) != 0) {
        Struct_8017C9BC* extractor = static_cast<Struct_8017C9BC*>(fn_8018C87C(fn_lookUp(part->unk6EC)));
        extractor->unk200 = on != 0;
    }
    return GM_OK;
}

// 0x8018B2E8
// JJ_SetExtractorObject(object): the catcher's extractor
int fn_8018B2E8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 0);
    Struct_80187194* part = fn_thisCatcher(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (o != 0) {
        part->unk6EC = o->unk58;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// Gets parameter i as a float (false if it isn't a number)
static inline bool fn_paramNumber(gmThread* a_thread, int i, float& v) {
    if (a_thread->ParamType(i) == GM_INT) {
        v = a_thread->Param(i).m_value.m_int;
        return true;
    }
    if (a_thread->ParamType(i) == GM_FLOAT) {
        v = a_thread->Param(i).m_value.m_float;
        return true;
    }
    return false;
}

// 0x8018B3D0
// JJ_ApplyPowerup(name, time[, onlyIfNone]): gives the catcher a powerup
int fn_8018B3D0(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80187194* part = fn_thisCatcher(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(name, 0);
    int kind;
    if (stricmp(name, "None") == 0) {
        kind = 0;
    } else if (stricmp(name, "Telescopic") == 0) {
        kind = 1;
    } else if (stricmp(name, "Beatbox") == 0) {
        kind = 2;
    } else if (stricmp(name, "AutoTargeter") == 0) {
        kind = 3;
    } else {
        return GM_EXCEPTION;
    }
    float time;
    if (!fn_paramNumber(a_thread, 1, time)) {
        return GM_EXCEPTION;
    }
    if (a_thread->GetNumParams() > 2) {
        GM_CHECK_INT_PARAM(onlyIfNone, 2);
        if (onlyIfNone == 0 && part->unk630 != 0) {
            return GM_OK;
        }
    }
    part->fn_8018AB5C(kind, time);
    return GM_OK;
}

// 0x8018B608
// JJ_ZapPlayer(): the catcher's been zapped
int fn_8018B608(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(0);
    Struct_80187194* part = fn_thisCatcher(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (!part->unk610.fn_8019D1E8() && part->unk5DC != 2 && !part->fn_invincible()) {
        part->unk5F0 = 0;
        part->unk5F4 = 0.0f;
        part->unk5F9 = false;
        part->unk5FA = false;
        fn_8017C2F0(part->Struct_80023F8C::unk4);
        part->fn_80187AD4(2, false);
        Struct_800331EC* mover =
            static_cast<Struct_800331EC*>(part->Struct_80023F8C::unk4->unk28);
        if (mover != 0) {
            mover->fn_vt54(0);
            mover->fn_vtB0(0.0f);
        }
        part->unk5F8 = false;
    }
    return GM_OK;
}

// The catcher's script functions
gmFunctionEntry lbl_8039D6A8[] = {
    {"JJ_SetScriptedState", fn_8018B00C},
    {"JJ_ZapPlayer", fn_8018B608},
    {"JJ_ApplyPowerup", fn_8018B3D0},
    {"JJ_SetExtractorObject", fn_8018B2E8},
};

// 0x8018B7D8
void fn_8018B7D8(gmMachine* m) {
    m->RegisterTypeLibrary(lbl_804E6800, lbl_8039D6A8, 4);
}

// 0x8018B808
bool Struct_80187194::fn_vt38(const char* name, const char* value) {
    return false;
}

// 0x8018B830
Struct_801AB790::~Struct_801AB790() {
}

// 0x8018C390
Struct_8001C9D4* Struct_80187194::fn_vt54(int* count) {
    *count = 12;
    return unk39C;
}
