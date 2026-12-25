// Jellyfish Jamboree: The jellyfish's behaviour part: it wanders about or runs from a character
// chasing it, dances with other jellyfish, is caught in a net, carried there and launched again, is
// taken up by the extractor and zaps characters that come near. It also has the functions its
// script calls and the ones that call its script. The file name and the names in it are made up.
// NON-MATCHING: 13 functions
#include "game/objects/unk_800DC2D4.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017F308.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8018507C.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_80187194.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8018C3A0.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "game/system/unk_800CB2A0.h"
#include "game/system/unk_800DA790.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800FCFA0.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/rendering/unk_8010BC20.h"
#include "game/unk_ids.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017B4CC.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017BA64.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017BBC0.h"
#include "engine/math/unk_80007C74.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_8009D3A8.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include <math.h>
#include <new>

#pragma explicit_zero_data on

// The default constructor is inlined in this file (unk_80007BC8.cpp has the copy that's linked)
inline Struct_80007C74::Struct_80007C74() {}

// Whether the jellyfish is held by a net
static bool lbl_804E5AF0 = false;
static bool lbl_804E5AF1 = true;

// Adds a vector parameter to the call
static inline void fn_addParam(const Struct_80007C74& v) {
    gmCallScript::AddParamUser(gmVector3_Create(gmCallScript::Thread()->GetMachine(), &v.x));
}

// Call the script function name of o, if it has one, with the given parameters

// 0x80183E2C
inline void fn_80183E2C(const Struct_80021F3C* o, const char* name, const int& a) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(a);
        gmCallScript::End();
    }
}

// 0x80184098
inline void fn_80184098(const Struct_80021F3C* o, const char* name, const bool& a) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(a ? 1 : 0);
        gmCallScript::End();
    }
}

// 0x80184310
inline void fn_80184310(const Struct_80021F3C* o, const char* name, const Struct_80021F3C* other) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(other->unk24)->fn_8004724C());
        gmCallScript::End();
    }
}

// 0x80184590
inline void fn_80184590(const Struct_80021F3C* o, const char* name, const float& a,
                        const Struct_80007C74& v) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamFloat(a);
        fn_addParam(v);
        gmCallScript::End();
    }
}

// 0x80184860
inline void fn_80184860(const Struct_80021F3C* o, const char* name, const int& a,
                        const Struct_80021F3C* other) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(a);
        gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(other->unk24)->fn_8004724C());
        gmCallScript::End();
    }
}

// 0x80184B28
inline void fn_80184B28(const Struct_80021F3C* o, const char* name, const Struct_80021F3C* other,
                        const Struct_80007C74& v) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(other->unk24)->fn_8004724C());
        fn_addParam(v);
        gmCallScript::End();
    }
}

// v as a unit vector (zero if it has no length)
static inline Struct_80007C74 fn_unit(const Struct_80007C74& v) {
    float len = sqrtf(fn_dot(v, v));
    if (len == 0.0f) {
        return Struct_80007C74(0.0f, 0.0f, 0.0f);
    }
    return v * (1.0f / len);
}

// Where o is
static inline const Struct_80007C74& fn_position(Struct_80021F3C* o) {
    return reinterpret_cast<const Struct_80007C74&>(o->fn_matrix().unk30);
}

static inline void fn_setMatrix(Struct_80021F3C* o, const Struct_80104D88_Matrix& m) {
    RwFrameTransform(o->unk6C, &m.unk0, 0);
}

// Moves o to pos
static inline void fn_setPosition(Struct_80021F3C* o, const Struct_80007C74& pos) {
    Struct_80104D88_Matrix m = fn_matrix(o);
    m.fn_setPos(pos);
    fn_setMatrix(o, m);
}

// Whether o was drawn this frame
static inline bool fn_isDrawn(Struct_80021F3C* o) {
    return o->unk38->unk30 == o->unk50->unk8;
}

// The angle from a to b, seen from above
static inline float fn_angleTo(const Struct_80007C74& a, const Struct_80007C74& b) {
    return fn_8018D284(b.x - a.x, b.z - a.z);
}

static inline float fn_max(const float& a, const float& b) {
    return a > b ? a : b;
}

static inline float fn_min(const float& a, const float& b) {
    return a < b ? a : b;
}

// The jellyfish's world
static inline Struct_800CB2A0* fn_world(Struct_80021F3C* o) {
    return static_cast<Struct_800CB2A0*>(o->unk50);
}

// 0x8017F308
Struct_8017F308::Struct_8017F308()
    : unk70(false), unkDC(false), unk10C(0.0f), unk110(0.0f), unk114(0.0f), unk118(0.0f),
      unk11C(0.0f), unk120(0.0f), unk124(0.0f), unk128(0.0f), unk12C(0.0f), unk130(0.0f),
      unk134(0.0f), unk138(0.0f), unk13C(0.0f), unk140(0.0f), unk144(0.0f), unk148(0.0f),
      unk14C(0.0f), unk150(0.0f), unk154(0.0f), unk158(0.0f), unk15C(0.0f) {
    unk108 = 3.4028235e38f;
    unkCD = false;
    unkBC = 0.0f;
    unk104 = 0.0f;
    unk60 = 0;
    unk54 = 0;
    unk58 = false;
    unk64 = 0.0f;
    unk68.unk0 = 0;
    unk74 = lbl_804C0F60;
    unk81 = false;
    unk84.unk0 = 0;
    unk160 = 0.0f;
    unk164 = 0.0f;
    unk168 = 0.0f;
    unk16C = 0.0f;
    unk170 = 1.0f;
    unkA8.unk0 = 0;
    unkAC.unk0 = 0;
    unkB0.unk0 = 0;
    unkB4.unk0 = 0;
    unk174 = 0.0f;
    unkC0 = 0.0f;
    unkC4 = 0.0f;
    unkC8 = 0.0f;
    unkE0.x = 0.0f;
    unkE0.y = 0.0f;
    unkE0.z = 0.0f;
    unkCC = false;
    memset(&unkEC, 0, sizeof(unkEC));
}

// 0x8017F484
Struct_8017F308::~Struct_8017F308() {
}

// 0x8017F4FC
Struct_8017F308* fn_8017F4FC(Struct_80021F3C* o, Struct_800DC068_Data* data) {
    Struct_8017F308* part = (Struct_8017F308*)fn_800959F4(sizeof(Struct_8017F308), 0);
    new (part) Struct_8017F308;
    part->fn_vt10(o);
    part->fn_800DB398(data);
    fn_80183DFC(lbl_804E6770);
    return part;
}

// 0x8017F580
void Struct_8017F308::fn_vt0C() {
    this->~Struct_8017F308();
    fn_80095A24(this);
}

// 0x8017F5C4
bool Struct_8017F308::fn_8017F5C4(float t) {
    if (unkC4 <= t) {
        return false;
    }
    return !fn_8017F630() ? false : fn_801800A0() != 0;
}

// 0x8017F630
bool Struct_8017F308::fn_8017F630() {
    int drawn = fn_isDrawn(Struct_80023F8C::unk4);
    return drawn;
}

// 0x8017F654
bool Struct_8017F308::fn_8017F654() {
    if (unkC0 <= 5.0f) {
        return false;
    }
    bool remove = !(unk60 <= 2 ? true : fn_isDrawn(Struct_80023F8C::unk4));
    switch (unk54) {
    case 6: {
        if (fn_distance(fn_position(Struct_80023F8C::unk4), unk74) <= 0.5f) {
            remove = true;
        }
        break;
    }
    case 2:
        if (fn_801834A0()) {
            remove = false;
        }
        break;
    case 0:
        break;
    default:
        remove = false;
        break;
    }
    if (remove) {
        Struct_80021F3C* o = Struct_80023F8C::unk4;
        Struct_800CB2A0* world = fn_world(o);
        Struct_80026CAC h(o);
        if (world->unk100.fn_find(h) == -1) {
            world->unk100.fn_80009A94(h);
        }
        return true;
    }
    return false;
}

// 0x8017F918
void Struct_8017F308::fn_8017F918(const Struct_80007C74& at) {
    fn_8017FAB4(6, false);
    unk74 = fn_position(Struct_80023F8C::unk4);
    unk74.y += 100.0f;
    unk74.x += fn_randRange(-50.0f, 50.0f);
    Struct_800DC534* mover = fn_mover();
    mover->fn_vtA4(0.0f);
    mover->fn_vt84(&unk74);
    mover->fn_vt54(1);
    mover->fn_vt64(0x400);
    fn_800DA790(Struct_80023F8C::unk4, "OnExtractorRelease");
    fn_80183948(unk11C);
}

// 0x8017FA4C
void Struct_8017F308::fn_8017FA4C(Struct_80021F3C* o, bool captured) {
    if (captured) {
        fn_8017FAB4(1, false);
        unkB8 = o->unk58;
    } else {
        fn_8017FAB4(0, false);
        unkB8.unk0 = 0;
    }
}

// 0x8017FAB4
void Struct_8017F308::fn_8017FAB4(int state, bool force) {
    if (unk54 != state || force) {
        int& current = unk54;
        int old = current;
        current = state;
        Struct_800DC534* mover = fn_mover();
        switch (old) {
        case 1:
            unkCC = false;
            unkB8.unk0 = 0;
            Struct_80023F8C::unk4->unk38->fn_80023FD4(true);
            if (Struct_80023F8C::unk4->unk2C != 0) {
                Struct_80023F8C::unk4->unk2C->fn_vt20(true);
            }
            fn_80184098(Struct_80023F8C::unk4, "UpdateCapturedState", lbl_804E5AF0);
            break;
        case 0:
            fn_80182A34();
            break;
        case 3:
            fn_801816F0();
            break;
        case 7:
            unkA8.unk0 = 0;
            break;
        case 2:
            unkB4.unk0 = 0;
            break;
        case 4:
        case 8:
            fn_801816F0();
            break;
        }
        switch (state) {
        case 1:
            unkEC.unk0 = false;
            unkBC = 3.4028235e38f;
            if (Struct_80023F8C::unk4->unk2C != 0) {
                Struct_80023F8C::unk4->unk2C->fn_vt20(false);
            }
            fn_80184098(Struct_80023F8C::unk4, "UpdateCapturedState", lbl_804E5AF1);
            if (unk81) {
                fn_80182A34();
            }
            break;
        case 0:
            unk108 = 3.4028235e38f;
            mover->fn_vt54(0);
            mover->fn_vt64(0x400);
            break;
        case 3:
            unk70 = false;
            unk64 = 0.0f;
            if (mover != 0) {
                mover->fn_vtAC(unk120);
            }
            break;
        case 7:
            mover->fn_vt54(0);
            mover->fn_vtA4(0.0f);
            mover->fn_vt94(0.0f);
            break;
        case 8:
            fn_80183948(unk124);
            break;
        case 4:
            if (Struct_80023F8C::unk4->unk2C != 0) {
                Struct_80023F8C::unk4->unk2C->fn_vt20(false);
            }
            break;
        case 5:
            mover->fn_vtAC(720.0f);
            break;
        case 2:
            unkC0 = 5.0f;
            break;
        case 10:
            fn_800DA790(Struct_80023F8C::unk4, "OnSplatBegin");
            break;
        }
        if (state != 0) {
            unk88.fn_8019D2CC();
        }
        unk60 = 0;
        unk5C = 0.0f;
        fn_80183E2C(Struct_80023F8C::unk4, "OnStateChanged", static_cast<int>(state));
    }
}

// 0x8017FDC0
void Struct_8017F308::fn_8017FDC0() {
    unk10C = pow(fn_scriptFloat(Struct_80023F8C::unk4, "m_netResponseRange", 0.3f), 2.0f);
    unk110 = pow(fn_scriptFloat(Struct_80023F8C::unk4, "m_playerResponseRange", 0.5f), 2.0f);
    unk114 = fn_scriptFloat(Struct_80023F8C::unk4, "m_scurryDistance", 1.0f);
    unk118 = fn_scriptFloat(Struct_80023F8C::unk4, "m_tractorBeamSpeed", 7.0f);
    unk11C = fn_scriptFloat(Struct_80023F8C::unk4, "m_milkedSpeedModifier", 3.0f);
    unk120 = fn_scriptFloat(Struct_80023F8C::unk4, "m_dancingTurnSpeed", 1080.0f);
    unk124 = fn_scriptFloat(Struct_80023F8C::unk4, "m_technoBeatBoxSpeedModifier", 1.8f);
    unk128 = fn_scriptFloat(Struct_80023F8C::unk4, "m_minTimeToZap", 2.0f);
    unk12C = fn_scriptFloat(Struct_80023F8C::unk4, "m_autoTargetLaunchDeceleration", 0.0f);
    unk130 = fn_scriptFloat(Struct_80023F8C::unk4, "m_launchDeceleration", -1.0f);
    unk134 = fn_scriptFloat(Struct_80023F8C::unk4, "m_breakOutSpeed", 0.5f);
    unk138 = fn_scriptFloat(Struct_80023F8C::unk4, "m_minTimeBetweenDance", 4.0f);
    unk13C = fn_scriptFloat(Struct_80023F8C::unk4, "m_dancingRadius", 0.9f);
    unk140 = fn_scriptFloat(Struct_80023F8C::unk4, "m_wanderingHeight", 1.0f);
    unk144 = fn_scriptFloat(Struct_80023F8C::unk4, "m_launchedHeight", 1.5f);
    unk148 = fn_scriptFloat(Struct_80023F8C::unk4, "m_scurrySpeedModifier", 2.5f);
    unk14C = fn_scriptFloat(Struct_80023F8C::unk4, "m_playerZapDistanceLimit", 2.0f);
    unk150 = fn_scriptFloat(Struct_80023F8C::unk4, "m_playableAreaMinX", -7.0f);
    unk154 = fn_scriptFloat(Struct_80023F8C::unk4, "m_playableAreaMaxX", 5.5f);
    unk158 = fn_scriptFloat(Struct_80023F8C::unk4, "m_playableAreaMinZ", -2.0f);
    unk15C = fn_scriptFloat(Struct_80023F8C::unk4, "m_playableAreaMaxZ", 6.5f);
}

// 0x801800A0
bool Struct_8017F308::fn_801800A0() {
    return unkCC;
}

// 0x801800A8
void Struct_8017F308::fn_vt44() {
    fn_8017FDC0();
    fn_8017FAB4(unk54, true);
}

// Plays its animation at the speed v
static inline void fn_setRate(Struct_8017F308* part, float v) {
    if (v != part->unk170) {
        part->unk170 = v;
        part->fn_800DB444(v);
    }
}

// 0x801800E4
void Struct_8017F308::fn_vt2C(float dt) {
    if (unk58 || fn_8017BBA0(fn_801833D0())->unk30) {
        Struct_800DC534* mover = fn_mover();
        if (mover != 0) {
            mover->fn_vt54(0);
        }
        fn_setRate(this, 1.0f);
        return;
    }
    unk5C += dt;
    unkC0 += dt;
    unkC8 += dt;
    unk64 += dt;
    if (fn_isDrawn(Struct_80023F8C::unk4)) {
        unkC4 += dt;
    }
    if (unk54 == 1) {
        fn_80180D34(dt);
        return;
    }
    if (fn_8017F654()) {
        return;
    }
    Struct_800DC534* mover = fn_mover();
    if (unkC8 > 1.0f) {
        if (fn_801833D0() != 0 && fn_8017BBA0(fn_801833D0()) != 0) {
            Struct_80007C74 p = fn_position(Struct_80023F8C::unk4);
            if (fn_8017BBA0(fn_801833D0())->fn_801858DC(&p, 0)) {
                unkCC = false;
            } else {
                unkCC = true;
            }
        } else {
            unkCC = false;
        }
        unkC8 = 0.0f;
    }
    if (unk54 == 3 || unk54 == 0) {
        if (!unk88.fn_8019D1E8() && fn_8017BBA0(fn_801833D0())->fn_801858A0(0)) {
            fn_8017FAB4(8, false);
        }
    } else if (unk54 == 8) {
        if (!fn_8017BBA0(fn_801833D0())->fn_801858A0(0)) {
            fn_8017FAB4(0, false);
        }
    }
    switch (unk54) {
    case 4:
        fn_801811A4(dt);
        break;
    case 10:
        fn_80182400(dt);
        break;
    case 2:
        fn_801808F4(dt);
        break;
    case 9:
        fn_801824F8(dt);
        break;
    case 3:
        fn_80182604(dt);
        break;
    case 0:
        if (!unk88.fn_8019D1E8()) {
            fn_80181C84(dt);
        }
        break;
    case 8:
        if (!unk88.fn_8019D1E8()) {
            fn_80181B54(dt);
        }
        break;
    case 6:
        fn_801805D4(dt);
        break;
    case 7:
        fn_80180614(dt);
        break;
    }
    if (mover != 0) {
        float v0 = mover->fn_vt90();
        Struct_800DB18C::fn_vt2C(dt);
        bool wandering = unk54 == 0 && !unk88.fn_8019D1E8();
        if (wandering) {
            if (mover->fn_vt90() > 0.0f && v0 < 0.0f) {
                float limit = 0.3f;
                if (unk81) {
                    limit = 0.6f;
                }
                if (mover->fn_vtA0() > limit) {
                    mover->fn_vt94(2.0f * v0);
                }
            }
        }
        if (mover->fn_vt50() != 0 && !(mover->fn_vt60() & 0x400)) {
            mover->fn_vt68(0x400);
        }
    }
    unk60++;
    Struct_80007C74 p = fn_position(Struct_80023F8C::unk4);
    if (unkDC) {
        unkE0 = p - unkD0;
    } else {
        unkE0 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    }
    unkD0 = p;
    unkDC = true;
    fn_80182810(dt);
}

// 0x801805D4
void Struct_8017F308::fn_801805D4(float dt) {
    Struct_80030D80* c = Struct_80023F8C::unk4->unk2C;
    if (c != 0 && !c->unk18) {
        fn_8019CE1C(Struct_80023F8C::unk4, 0);
    }
}

// 0x80180614
void Struct_8017F308::fn_80180614(float dt) {
    Struct_80021F3C* const o = fn_lookUp(unkA8);
    if (o != 0 && fn_801808C0() <= 0.0f) {
        fn_80184310(Struct_80023F8C::unk4, "OnZapPlayer", o);
    }
}

// 0x801806C8
void Struct_8017F308::fn_801806C8() {
    // NON-MATCHING: first draft
    Struct_800CB2A0* world = fn_world(Struct_80023F8C::unk4);
    if (world == 0) {
        return;
    }
    Struct_800146B8* scene = world->unk58;
    if (scene != 0 && unkDC) {
        Struct_80007C74 a = unkD0;
        Struct_80007C74 b = fn_position(Struct_80023F8C::unk4);
        Struct_80009A94<Struct_80009DAC*> in;
        for (unsigned int i = 0; i < world->unk18C.unk4; i++) {
            const Struct_80026CAC& h = world->unk18C.unk0[i];
            if (h.unk0 != 0) {
                Struct_80021F3C* player = fn_lookUp(h);
                if (player != 0) {
                    Struct_80021F3C* extractor = fn_8017BFB4(player)->fn_8018AFB8();
                    if (extractor != 0 && extractor->unk2C != 0) {
                        Struct_80009DAC* shape = extractor->unk2C->unk14;
                        if (shape != 0) {
                            in.fn_80009A94(shape);
                        }
                    }
                }
            }
        }
        Struct_8000A870 hit;
        if (scene->fn_800159A8(fn_80182B1C(), &a, &b, &hit, &in)) {
            Struct_800DC534* mover = fn_mover();
            if (mover != 0) {
                mover->fn_vtA4(0.0f);
                mover->fn_vt94(0.0f);
            }
            fn_8017FAB4(10, false);
        }
    }
}

// 0x801808C0
float Struct_8017F308::fn_801808C0() {
    if (unk54 != 7) {
        return 0.0f;
    }
    return fn_max(0.0f, unk128 - unk5C);
}

// 0x801808F4
void Struct_8017F308::fn_801808F4(float dt) {
    // NON-MATCHING: first draft
    Struct_800DC534* mover = fn_mover();
    if (unkCD) {
        unkCD = false;
        Struct_80007C74 p = fn_position(Struct_80023F8C::unk4);
        Struct_80021F3C* player = fn_lookUp(unkB4);
        Struct_80007C74 dir = fn_facing(Struct_80023F8C::unk4);
        if (fn_80181784(player, &p, &dir)) {
            Struct_80007C74 up(0.0f, 1.0f, 0.0f);
            fn_8019C114(Struct_80023F8C::unk4, dir, up);
        }
        if (unkEC.unk0) {
            fn_80181784(player, &p, &unkEC.unk4);
        }
        const Struct_80007C74& t = p + dir * 100.0f;
        mover->fn_vt84(&t);
    }
    float h = fn_80182E70();
    Struct_80007C74 pos = fn_position(Struct_80023F8C::unk4);
    if (pos.y > h) {
        Struct_80104D88_Matrix m = fn_matrix(Struct_80023F8C::unk4);
        pos.y = h - 0.02f;
        m.fn_setPos(pos);
        fn_setMatrix(Struct_80023F8C::unk4, m);
        Struct_80007C74 t = *mover->fn_vt80();
        t.y = h - 0.02f;
        mover->fn_vt84(&t);
        Struct_80007C74 up(0.0f, 1.0f, 0.0f);
        Struct_80007C74 at(m.unk0.unk20);
        fn_8019C114(Struct_80023F8C::unk4, at, up);
    }
    if (fn_801834A0()) {
        Struct_80026CAC target = unkB0;
        if (fn_80181584(target)) {
            fn_80183250();
            return;
        }
    }
    fn_80180C70(dt);
}

// 0x80180C70
void Struct_8017F308::fn_80180C70(float dt) {
    Struct_800DC534* mover = fn_mover();
    float decel = fn_801834A0() ? unk12C : unk130;
    float speed = dt * decel + mover->fn_vtA0();
    if (speed >= 0.5f) {
        mover->fn_vtA4(speed);
    } else {
        fn_8017FAB4(0, false);
    }
}

// 0x80180D34
void Struct_8017F308::fn_80180D34(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    if (o->unk38->unk2C_80) {
        Struct_80007C74 net = fn_8017BFB4(fn_lookUp(unkB8))->fn_8018AF2C();
        Struct_80007C74 d = fn_position(Struct_80023F8C::unk4) - net;
        if (unkBC <= 0.0f) {
            Struct_80023F8C::unk4->unk38->fn_80023FD4(false);
        } else {
            unkBC = fn_min(sqrtf(fn_dot(d, d)), unkBC);
            fn_800FCFA0(&unkBC, 0.0f, dt * unk118);
            Struct_80104D88_Matrix m = fn_matrix(Struct_80023F8C::unk4);
            Struct_80007C74 n = fn_unit(d);
            m.fn_setPos(net + n * unkBC);
            fn_setMatrix(Struct_80023F8C::unk4, m);
        }
    }
}

// 0x801811A4
void Struct_8017F308::fn_801811A4(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* extractor = fn_lookUp(unkAC);
    Struct_8017C9BC* part = static_cast<Struct_8017C9BC*>(fn_8018C87C(extractor));
    Struct_80007C74 base = part->fn_8017EA0C();
    Struct_80007C74 d = fn_position(Struct_80023F8C::unk4) - base;
    unk104 = fn_min(sqrtf(fn_dot(d, d)), unk104);
    unk104 = fn_max(unk104 - unk118 * dt, 0.0f);
    Struct_80007C74 n = fn_unit(d);
    fn_setPosition(Struct_80023F8C::unk4, base + n * unk104);
    if (unk104 <= 0.0f) {
        fn_80183250();
    }
}

// 0x80181584
bool Struct_8017F308::fn_80181584(const Struct_80026CAC& h) {
    // NON-MATCHING: first draft
    Struct_800DC534* mover = fn_mover();
    Struct_80021F3C* target = fn_lookUp(h);
    if (target == 0 || mover == 0) {
        return true;
    }
    if (mover->fn_vt50() == 0) {
        return true;
    }
    Struct_80007C74 t = static_cast<Struct_8017C9BC*>(fn_8018C87C(target))->fn_8017DF08();
    if (fn_distanceSq(t, *mover->fn_vt80()) >= 0.25f) {
        mover->fn_vt84(&t);
    }
    return false;
}

// 0x801816F0
void Struct_8017F308::fn_801816F0() {
    Struct_800DC534* mover = fn_mover();
    if (mover != 0) {
        mover->fn_vt8C(unk164);
        mover->fn_vtAC(unk160);
    }
    unk3C = unk168;
    unk40 = unk16C;
    unk170 = 1.0f;
    fn_800DB444(unk170);
}

// 0x80181784
bool Struct_8017F308::fn_80181784(Struct_80021F3C* player, const Struct_80007C74* pos,
                                  Struct_80007C74* dir) {
    // NON-MATCHING: first draft
    float top = fn_80182E70();
    Struct_80007C74 target = fn_8017BFB4(player)->fn_8018AEB8();
    Struct_80021F3C* extractor = fn_8017BFB4(player)->fn_8018AFB8();
    float h = static_cast<Struct_8017C9BC*>(fn_8018C87C(extractor))->fn_8017E1A4();
    float dy = top - pos->y;
    float dz = (target.z + h) - pos->z;
    if (dy < 0.0f) {
        return false;
    }
    if (fabsf(dy) > 0.000001f && dz * dir->z > 0.0f && fabsf(dir->z) > 0.000001f) {
        fn_normalize(*dir);
        float t = dz / dir->z;
        if (fabsf(t) > 0.000001f) {
            dir->y = fn_clamp(dy / t, 0.0f, 1.0f);
        } else {
            dir->y = 1.0f;
        }
    } else {
        dir->y = 0.1f;
    }
    fn_normalize(*dir);
    return true;
}

// 0x80181B54
void Struct_8017F308::fn_80181B54(float dt) {
    Struct_8018507C* manager = fn_8017BBA0(fn_801833D0());
    Struct_80007C74 pos;
    if (manager->fn_801858A0(&pos)) {
        Struct_8018507C* m = fn_8017BBA0(fn_801833D0());
        float phase = 0.0f;
        float len = fn_800DB4CC();
        if (len > 0.0f) {
            phase = fn_800DB55C() / len;
        }
        if (!m->unk50) {
            m->unk4C = phase;
            m->unk50 = true;
        } else {
            float d = fn_80185048(phase, m->unk4C, 1.0f);
            float k = fn_clamp(2.0f * (0.5f + d), 0.7f, 1.3f);
            fn_800DB444(unk170 * k);
        }
        fn_80184590(Struct_80023F8C::unk4, "OnBeatBoxUpdate", dt, pos);
    }
}

// 0x80181C84
void Struct_8017F308::fn_80181C84(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* chased = 0;
    if (unk81) {
        chased = fn_getObject(unk84);
        if (chased != 0) {
            Struct_80007C74 d = fn_position(Struct_80023F8C::unk4);
            d -= fn_position(chased);
            if (sqrtf(d.x * d.x + d.z * d.z) >= unk114) {
                fn_80182A34();
                chased = 0;
            }
        }
    }
    Struct_800DC534* mover = fn_mover();
    if (!unk88.fn_8019D1E8() && unk88.unkE) {
        if (mover != 0 && mover->fn_vtA0() <= 1.0f) {
            unk88.unkE = false;
            fn_801816F0();
        }
    } else {
        Struct_80007C74 p = fn_position(Struct_80023F8C::unk4);
        if (unk81 && chased != 0) {
            Struct_80007C74 n = p - fn_position(chased);
            n.y = 0.0f;
            if (fn_isZero(n)) {
                n.x = 1.0f;
            }
            Struct_80007C74 t = p + fn_unit(n);
            t.y = fn_80182E68();
            mover->fn_vt54(1);
            mover->fn_vt84(&t);
        } else {
            if (mover->fn_vt50() == 0) {
                float angle = fn_randRange(0.0f, 6.2831855f);
                float r = fn_randRange(0.5f, 1.5f);
                if (p.x < unk150 || p.x > unk154 || p.z < unk158 || p.z > unk15C) {
                    angle = fn_angleTo(p, Struct_80007C74(0.0f, 0.0f, 0.0f)) +
                            fn_randRange(-0.62831855f, 0.62831855f);
                    r = fn_randRange(1.2f, 2.2f);
                }
                Struct_80007C74 t(p.x + r * cosf(angle), fn_80182E68(), p.z + r * sinf(angle));
                mover->fn_vt54(1);
                mover->fn_vt84(&t);
            }
        }
    }
    Struct_80007C74 p = fn_position(Struct_80023F8C::unk4);
    float d = fn_80182E68() - p.y;
    float band = 0.2f + unk108;
    if (d > band) {
        p.y += d - fn_clamp(d, -band, band);
        fn_setPosition(Struct_80023F8C::unk4, p);
    } else {
        unk108 = fn_min(unk108, fabsf(d));
    }
}

// 0x80182400
void Struct_8017F308::fn_80182400(float dt) {
    Struct_80007C74 s(1.0f, 1.0f, 1.0f);
    if (unk5C <= 0.05f) {
        s.z = 1.0f - unk5C / 0.05f;
    } else {
        s.z = (unk5C - 0.05f) / 0.4f;
        if (s.z >= 1.0f) {
            s.z = 1.0f;
            fn_8017FAB4(0, false);
        }
    }
    s.z = fn_max(0.2f, s.z);
    s.x = s.y = 2.0f - s.z;
    s *= fn_object()->unk84;
    fn_8017B8C8(fn_801833C8(), &s);
}

// 0x801824F8
void Struct_8017F308::fn_801824F8(float dt) {
    Struct_800DC534* mover = fn_mover();
    if (mover->fn_vt50() != 0) {
        mover->fn_vt54(0);
    }
    fn_80180C70(dt);
    fn_801806C8();
}

// Who it's dancing with (0 once the other has stopped)
static inline Struct_80021F3C* fn_partner(Struct_8017F308* part) {
    Struct_80021F3C* o = fn_lookUp(part->unk68);
    Struct_80021F3C* partner = 0;
    if (o != 0 && fn_8017BA3C(o)->unk54 == 3) {
        partner = o;
    }
    return partner;
}

// 0x80182604
void Struct_8017F308::fn_80182604(float dt) {
    // NON-MATCHING: first draft
    if (fn_partner(this) == 0) {
        fn_8017FAB4(0, false);
    } else if (unk64 < 2.0f) {
        if (!unk70) {
            Struct_80007C74 origin(0.0f, 0.0f, 0.0f);
            unk6C = fn_angleTo(origin, fn_facing(Struct_80023F8C::unk4));
            unk70 = true;
        }
        Struct_80007C74 p = fn_position(Struct_80023F8C::unk4);
        float a = 3.1415927f * (0.5f * unk64) + unk6C;
        Struct_80007C74 t(p.x + cosf(a), fn_80182E68(), p.z + sinf(a));
        Struct_800DC534* mover = fn_mover();
        if (mover != 0) {
            mover->fn_vt54(1);
            mover->fn_vt84(&t);
        }
    } else {
        fn_8017FAB4(0, false);
    }
}

// 0x80182810
void Struct_8017F308::fn_80182810(float dt) {
    // NON-MATCHING: first draft
    if (unkEC.unk0) {
        unkEC.unk10 -= unkEC.unk14 * dt;
        if (unkEC.unk10 <= 0.5f) {
            unkEC.unk0 = false;
        } else {
            Struct_80007C74 d = unkEC.unk4 * dt * unkEC.unk10;
            Struct_800DC534* mover = fn_mover();
            if (mover != 0) {
                mover->fn_push(d);
            }
        }
    }
}

// 0x801828C4
void Struct_8017F308::fn_801828C4(const Struct_80007C74* v, float a, float b) {
    unkEC.unk0 = true;
    unkEC.unk4 = *v;
    fn_normalize(unkEC.unk4);
    unkEC.unk10 = a;
    unkEC.unk14 = b;
}

// 0x80182A34
void Struct_8017F308::fn_80182A34() {
    unk81 = false;
    unk84.unk0 = 0;
    fn_801816F0();
}

// 0x80182AD4
bool Struct_8017F308::fn_80182AD4() {
    switch (unk54) {
    case 0:
    case 3:
    case 7:
    case 9:
        return true;
    case 2:
        return false;
    }
    return false;
}

// 0x80182B10
float Struct_8017F308::fn_80182B10() {
    return unk13C * unk13C;
}

// 0x80182B1C
float Struct_8017F308::fn_80182B1C() {
    return 0.1f * fn_object()->unk84;
}

// 0x80182B48
void Struct_8017F308::fn_80182B48(Struct_80021F3C* other) {
    fn_8017FAB4(3, false);
    unk64 = 0.0f;
    unk68 = other->unk58;
}

// 0x80182B98
bool Struct_8017F308::fn_80182B98() {
    if (!Struct_80023F8C::unk4->unk10) {
        return false;
    }
    if (unk54 != 0 || unk81 || unk88.fn_8019D1E8()) {
        return false;
    }
    return unk64 >= unk138;
}

// 0x80182C20
void Struct_8017F308::fn_80182C20(const Struct_80007C74& pos, Struct_80007C74 dir) {
    // NON-MATCHING: first draft
    Struct_8010BFDC_Matrix m;
    fn_normalize(dir);
    m.unk0 = Struct_800059D4(-dir.z, 0.0f, dir.x);
    m.unk10 = Struct_800059D4(0.0f, 1.0f, 0.0f);
    m.unk20 = Struct_800059D4(dir.x, 0.0f, dir.z);
    m.unk30 = Struct_800059D4(pos.x, pos.y, pos.z);
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    o->unk50->fn_8005F8B8(o, o->unk60[0], reinterpret_cast<RwMatrix*>(&m));
    fn_8017B688(fn_801833C8(), fn_object()->unk80);
}

// 0x80182E68
float Struct_8017F308::fn_80182E68() {
    return unk140;
}

// 0x80182E70
float Struct_8017F308::fn_80182E70() {
    return unk144;
}

// 0x80182E78
void Struct_8017F308::fn_80182E78(float speed, Struct_80021F3C* launcher,
                                  const Struct_80007C74& pos, Struct_80007C74 dir,
                                  Struct_80021F3C* target) {
    Struct_800DC534* mover = fn_mover();
    speed = fn_max(1.0f, speed);
    Struct_80007C74 p(pos);
    if (!fn_80181784(launcher, &p, &dir)) {
        p.y = unk144;
        dir.y = 0.0f;
    }
    fn_80182C20(p, dir);
    fn_8017B688(fn_801833C8(), fn_object()->unk80);
    fn_8017FAB4(2, false);
    mover->fn_vtA4(speed);
    mover->fn_vt8C(speed);
    mover->fn_vt54(1);
    if (target != 0) {
        mover->fn_vt64(0x400);
        Struct_80007C74 t = static_cast<Struct_8017C9BC*>(fn_8018C87C(target))->fn_8017DF08();
        mover->fn_vt84(&t);
        unkB0 = target->unk58;
    } else {
        mover->fn_vt64(0x600);
        const Struct_80007C74& t = p + dir * 100.0f;
        mover->fn_vt84(&t);
        unkB0.unk0 = 0;
    }
    mover->fn_vt94(0.0f);
    unkB4 = launcher->unk58;
    fn_80184860(Struct_80023F8C::unk4, "OnLaunched", target != 0, launcher);
}

// 0x801830EC
bool Struct_8017F308::fn_801830EC() {
    return unk54 == 2 || unk54 == 9;
}

// 0x8018310C
void Struct_8017F308::fn_8018310C(Struct_80021F3C* o) {
    unkAC = o->unk58;
}

// 0x80183118
bool Struct_8017F308::fn_80183118(Struct_80021F3C* o) {
    if (unk54 == 4) {
        return unkAC == o->unk58;
    }
    return false;
}

// 0x80183144
bool Struct_8017F308::fn_80183144(Struct_80021F3C* o) {
    if (fn_801834A0()) {
        return unkB0 == o->unk58;
    }
    return false;
}

// 0x801831A0
void Struct_8017F308::fn_801831A0(Struct_80021F3C* o) {
    unkAC = o->unk58;
    fn_8017FAB4(4, false);
    Struct_800DC534* mover = fn_mover();
    mover->fn_vt54(0);
    mover->fn_vtA4(0.0f);
    mover->fn_vt94(0.0f);
    fn_800DA790(Struct_80023F8C::unk4, "OnTractorBeamBegin");
    unk104 = 3.4028235e38f;
}

// Its object
static inline Struct_80021F3C* fn_owner(const Struct_8017F308* part) {
    return part->Struct_80023F8C::unk4;
}

// 0x80183250
void Struct_8017F308::fn_80183250() {
    Struct_80021F3C* extractor = fn_lookUp(unkAC);
    if (extractor != 0) {
        if (static_cast<Struct_8017C9BC*>(fn_8018C87C(extractor))->fn_8017CD9C(fn_801833C8())) {
            Struct_800DC534* mover = fn_mover();
            if (mover != 0) {
                mover->fn_vtA4(0.0f);
                mover->fn_vt94(0.0f);
            }
            fn_8017FAB4(5, false);
            fn_80184B28(fn_owner(this), "OnExtractorCatch", extractor,
                        static_cast<Struct_8017C9BC*>(fn_8018C87C(extractor))->fn_8017DF08());
        } else {
            fn_8017FAB4(9, false);
            fn_80184B28(fn_owner(this), "OnExtractorCatchOccupied", extractor,
                        static_cast<Struct_8017C9BC*>(fn_8018C87C(extractor))->fn_8017DF08());
        }
    }
}

// 0x801833C8
Struct_80021F3C* Struct_8017F308::fn_801833C8() {
    return Struct_80023F8C::unk4;
}

// The name of the manager's object if the script doesn't give one
static inline const char* fn_managerName() {
    return "OBJ_manager";
}

// 0x801833D0
Struct_80021F3C* Struct_8017F308::fn_801833D0() {
    // NON-MATCHING: first draft
    if (unk178.unk0 == 0) {
        const char* name = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24)->fn_800476D4("m_managerObjectName", fn_managerName());
        if (name != 0) {
            Struct_80021F3C* o = Struct_80023F8C::unk4->unk50->fn_8005E4E0(fn_managerName());
            if (o != 0) {
                unk178 = o->unk58;
                return o;
            }
        }
        return 0;
    }
    return fn_lookUp(unk178);
}

// 0x801834A0
bool Struct_8017F308::fn_801834A0() {
    if (unk54 != 2) {
        return false;
    }
    return fn_getObject(unkB0) != 0;
}

// 0x801834F8
bool Struct_8017F308::fn_vt14() {
    bool r = Struct_800DB18C::fn_vt14();
    Struct_800DC534* mover = fn_mover();
    if (mover != 0) {
        unk160 = mover->fn_vtA8();
        unk164 = mover->fn_vt88();
    }
    unk168 = unk3C;
    unk16C = unk40;
    return r;
}

// 0x8018358C
void Struct_8017F308::fn_vt18() {
}

// 0x80183590
void Struct_8017F308::fn_80183590(Struct_80021F3C* o, const char* name) {
    if (unk88.fn_8019D1E8() || unk54 == 8) {
        return;
    }
    switch (unk54) {
    case 0:
    case 3: {
        if (fn_beginScript(Struct_80023F8C::unk4, name)) {
            int result;
            gmCallScript::SetReturnInt(result);
            gmCallScript::End();
            if (result == 1) {
                fn_8017FAB4(7, false);
                unkA8 = o->unk58;
            } else if (result == 2) {
                fn_801838BC(o);
            }
        }
        break;
    }
    }
}

// 0x80183844
void Struct_8017F308::fn_80183844(float dist, Struct_80021F3C* o) {
    if (dist >= unk110) {
        return;
    }
    fn_80183590(o, "OnPlayerNear");
}

// 0x80183880
void Struct_8017F308::fn_80183880(float dist, Struct_80021F3C* o) {
    if (dist >= unk10C) {
        return;
    }
    fn_80183590(o, "OnNetNear");
}

// 0x801838BC
void Struct_8017F308::fn_801838BC(Struct_80021F3C* o) {
    switch (unk54) {
    case 3:
        fn_8017FAB4(0, false);
    case 0:
        break;
    default:
        return;
    }
    if (!unk81) {
        unk81 = true;
        unk84 = o->unk58;
        fn_80183948(unk148);
    }
}

// 0x80183948
void Struct_8017F308::fn_80183948(float mult) {
    unk170 = mult;
    fn_800DB444(unk170);
    unk3C = mult * unk3C;
    Struct_800DC534* mover = fn_mover();
    if (mover != 0) {
        mover->fn_vt94(mult * unk3C);
        mover->fn_vt8C(mult * mover->fn_vt88());
    }
}

// 0x801839FC
bool Struct_8017F308::fn_801839FC(Struct_80021F3C* o, bool onlyIfIdle, float dt) {
    bool idle = false;
    switch (unk54) {
    case 0:
    case 3:
    case 9:
        idle = true;
        break;
    case 2:
        if (!fn_801834A0()) {
            idle = true;
        }
        break;
    }
    if (onlyIfIdle && !idle) {
        return false;
    }
    bool r = unk88.fn_8019D310(o, dt, onlyIfIdle);
    if (unk88.fn_8019D22C()) {
        if (unk54 == 3) {
            fn_8017FAB4(0, false);
        }
        fn_80182A34();
    } else if (unk88.fn_8019D27C()) {
        Struct_800DC534* mover = fn_mover();
        mover->fn_vt64(0x400);
        if (unk54 == 2) {
            unkCD = true;
        } else {
            mover->fn_vt54(0);
        }
    }
    return r;
}

// 0x80183BFC
bool Struct_8017F308::fn_80183BFC(Struct_80021F3C* o) {
    if (o != 0 && unk54 == 7) {
        return o->unk58 == unkA8;
    }
    return false;
}

// 0x80183C30
Struct_80007C74 Struct_8017F308::fn_80183C30(float dt) {
    return fn_80184E34(dt, Struct_80023F8C::unk4, fn_mover());
}

// The jellyfish's part of o (0 if o isn't a jellyfish)
static inline Struct_8017F308* fn_jellyfish(Struct_80021F3C* o) {
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x54u) {
        return 0;
    }
    return static_cast<Struct_8017F308*>(o->unk34);
}

// 0x80183C64
// JJ_JellyfishSetScriptedState(on): whether a script moves it
int fn_80183C64(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_8017F308* part = fn_jellyfish(static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks()));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->unk58 = on > 0;
    return GM_OK;
}

// 0x80183D3C
// JJ_EnterWanderingState(): lets it wander again
int fn_80183D3C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_8017F308* part = fn_jellyfish(static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks()));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (part->unk54 == 1) {
        return GM_OK;
    }
    part->fn_8017FAB4(0, false);
    return GM_OK;
}

// The jellyfish's script functions
gmFunctionEntry lbl_8039D5E4[] = {
    {"JJ_EnterWanderingState", fn_80183D3C},
    {"JJ_JellyfishSetScriptedState", fn_80183C64},
};

// 0x80183DFC
void fn_80183DFC(gmMachine* m) {
    m->RegisterTypeLibrary(lbl_804E6800, lbl_8039D5E4, 2);
}

// 0x80184E34
Struct_80007C74 fn_80184E34(float dt, Struct_80021F3C* o, Struct_800DC534* mover) {
    Struct_80007C74 p(0.0f, 0.0f, 0.0f);
    if (o != 0) {
        p = fn_position(o);
        if (mover != 0) {
            float speed = mover->fn_vtA0();
            Struct_80007C74 n = fn_facing(o);
            fn_normalize(n);
            p += n * speed * dt;
        }
    }
    return p;
}

// 0x80185048
float fn_80185048(float a, float b, float period) {
    // NON-MATCHING: first draft
    float d = b - a;
    if (d > 0.5f * period) {
        return d - period;
    }
    if (d < 0.5f * -period) {
        return d + period;
    }
    return d;
}
