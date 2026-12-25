// Hook, Line & Cheddar: The fishing line's mode part: a state machine that lets a player get on,
// reel up and down, charge and release, brings players back, and runs the cheese and gold lines.
// With the scripts' functions for a line. The file name and the names in it are made up.
// NON-MATCHING: 13 functions
#include "game/minigames/bonus/hooklineandcheddar/unk_802840BC.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_80276FC0.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_802769A0.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_802765C8.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_8028010C.h"
#include "game/effects/unk_800A6FC4.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_8009D3A8.h"
#include "gmVector3Lib.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"

inline Struct_80007C74 operator+(const RwV3d& a, const Struct_80007C74& b) {
    return Struct_80007C74(a.x + b.x, a.y + b.y, a.z + b.z);
}

extern signed char lbl_804E6938;

// A matrix that is aligned wherever it's made
struct Struct_80279FFC_Matrix : public RwMatrix {
    Struct_80279FFC_Matrix(const RwMatrix& m) : RwMatrix(m) {}
} __attribute__((aligned(16)));

inline Struct_80007C74::Struct_80007C74() {}

// The limits of the reeling sound's volume, the speeds and the fades
#pragma explicit_zero_data on
float lbl_804E6110 = 0.0f;
float lbl_804E6114 = 1.0f;
float lbl_804E6118 = 0.0f;
float lbl_804E611C = 1.0f;
float lbl_804E6120 = 0.0f;
float lbl_804E6124 = 0.0f;
float lbl_804E6128 = 0.0f;
float lbl_804E612C = 0.0f;
float lbl_804E6130 = 0.0f;
float lbl_804E6134 = 0.0f;
float lbl_804E6138 = 0.0f;
float lbl_804E613C = 1.0f;
float lbl_804E6140 = 0.0f;
float lbl_804E6144 = 1.0f;
float lbl_804E6148 = 0.0f;
float lbl_804E614C = 0.0f;
float lbl_804E6150 = 1.0f;
#pragma explicit_zero_data off

// The state a machine is in ("None" before it's in one)
static inline Struct_80125D00_State* fn_currentState(Struct_80125D00& p) {
    // NON-MATCHING: first draft
    Struct_80125D00_State* s = p.unk10;
    if (s == 0) {
        s = p.unk8->fn_801258F4("None");
    }
    return s;
}

// The state a machine is going to ("None" if it isn't)
static inline Struct_80125D00_State* fn_nextState(Struct_80125D00& p) {
    // NON-MATCHING: first draft
    Struct_80125D00_State* s = p.unk14;
    if (s == 0) {
        s = p.unk8->fn_801258F4("None");
    }
    return s;
}

// Makes v one long (zero stays zero)
static inline void fn_normalize(Struct_80007C74& v) {
    // NON-MATCHING: first draft
    float len = fn_length(v);
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v *= 1.0f / len;
    }
}

// The larger and the smaller of two
static inline float fn_max(float a, float b) {
    return a > b ? a : b;
}
static inline float fn_min(float a, float b) {
    return a < b ? a : b;
}

// Where o's frame is in the world
static inline Struct_80007C74 fn_worldPosition(const Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    Struct_80007BC8 m = *reinterpret_cast<const Struct_80007BC8*>(RwFrameGetLTM(o->unk6C));
    return Struct_80007C74(m.unk30.x, m.unk30.y, m.unk30.z);
}

// 0x80276FC0
// The part, with its states (they're made by the first of them)
Struct_80276FC0::Struct_80276FC0() : Struct_8002CE84(0, 0x10, 0) {
    unk48 = 0;
    unk4C = 0.0f;
    unk50 = 0.0f;
    unk54 = lbl_804C0F60;
    unk60 = lbl_804C0F60;
    unk74 = 0.0f;
    unk88 = 0.0f;
    unk8C = lbl_804C0F60;
    unkA4 = 0.0f;
    unkA8 = false;
    unkAC = 0.0f;
    unkB4 = lbl_804C0F60;
    unkC0 = false;
    unkC4 = 0.0f;
    unkC8 = false;
    unkCC = 0.0f;
    unkD0 = 0.0f;
    unkD4 = 0.0f;
    unkD8 = 0;
    unkDC = 0;
    unkE0 = false;
    unkF4 = false;
    unk44.unk0 = 0;
    unk6C.unk0 = 0;
    unk70.unk0 = 0;
    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def;
    if ((def = table->fn_80125CB8("IThinkHLCLine")) == 0) {
        def = table->fn_801259C8("IThinkHLCLine", 0);
        typedef Struct_80276FC0 Self;
        def->fn_801258C8("None", new Struct_80125D00_State("None", 0, 0, 0));
        def->fn_801258C8("PlayerAttaching", new Struct_80125D00_State("PlayerAttaching",
                    (Struct_80125D00_Begin)&Self::fn_8027B304, 0,
                    (Struct_80125D00_Step)&Self::fn_8027B61C));
        def->fn_801258C8("PlayerAttached", new Struct_80125D00_State("PlayerAttached",
                    (Struct_80125D00_Begin)&Self::fn_8027BB28, 0,
                    (Struct_80125D00_Step)&Self::fn_8027BB2C));
        def->fn_801258C8("PlayerLoadingMoveDownWait", new Struct_80125D00_State("PlayerLoadingMoveDownWait",
                    (Struct_80125D00_Begin)&Self::fn_8027C1BC, 0,
                    (Struct_80125D00_Step)&Self::fn_8027C1C8));
        def->fn_801258C8("PlayerLoadingMoveUp", new Struct_80125D00_State("PlayerLoadingMoveUp",
                    (Struct_80125D00_Begin)&Self::fn_8027BDC0, 0,
                    (Struct_80125D00_Step)&Self::fn_8027BE18));
        def->fn_801258C8("PlayerLoadingMoveDown", new Struct_80125D00_State("PlayerLoadingMoveDown",
                    (Struct_80125D00_Begin)&Self::fn_8027C504, 0,
                    (Struct_80125D00_Step)&Self::fn_8027C55C));
        def->fn_801258C8("PlayerLoaded", new Struct_80125D00_State("PlayerLoaded",
                    (Struct_80125D00_Begin)&Self::fn_8027C948, 0,
                    (Struct_80125D00_Step)&Self::fn_8027C94C));
        def->fn_801258C8("PlayerLoadedRelease", new Struct_80125D00_State("PlayerLoadedRelease",
                    (Struct_80125D00_Begin)&Self::fn_8027CBE0, 0,
                    (Struct_80125D00_Step)&Self::fn_8027CC00));
        def->fn_801258C8("PlayerDetachedMoveUp", new Struct_80125D00_State("PlayerDetachedMoveUp",
                    (Struct_80125D00_Begin)&Self::fn_8027D084, 0,
                    (Struct_80125D00_Step)&Self::fn_8027D0A4));
        def->fn_801258C8("PlayerRespawn", new Struct_80125D00_State("PlayerRespawn",
                    (Struct_80125D00_Begin)&Self::fn_8027D73C, 0,
                    (Struct_80125D00_Step)&Self::fn_8027D740));
        def->fn_801258C8("FadeOut", new Struct_80125D00_State("FadeOut",
                    (Struct_80125D00_Begin)&Self::fn_8027DFC0, 0,
                    (Struct_80125D00_Step)&Self::fn_8027DFE8));
        def->fn_801258C8("SafetyFadeIn", new Struct_80125D00_State("SafetyFadeIn",
                    (Struct_80125D00_Begin)&Self::fn_8027E18C, 0,
                    (Struct_80125D00_Step)&Self::fn_8027E198));
        def->fn_801258C8("SafetyPosition", new Struct_80125D00_State("SafetyPosition",
                    (Struct_80125D00_Begin)&Self::fn_8027E2B0, 0,
                    (Struct_80125D00_Step)&Self::fn_8027E2B4));
        def->fn_801258C8("SafetyPause", new Struct_80125D00_State("SafetyPause",
                    (Struct_80125D00_Begin)&Self::fn_8027E964, 0,
                    (Struct_80125D00_Step)&Self::fn_8027E98C));
        def->fn_801258C8("SafetyLeave", new Struct_80125D00_State("SafetyLeave",
                    (Struct_80125D00_Begin)&Self::fn_8027EB68, 0,
                    (Struct_80125D00_Step)&Self::fn_8027EB6C));
        def->fn_801258C8("CheeseEntryEffect", new Struct_80125D00_State("CheeseEntryEffect",
                    (Struct_80125D00_Begin)&Self::fn_8027F204, 0,
                    (Struct_80125D00_Step)&Self::fn_8027F208));
        def->fn_801258C8("CheeseIdle", new Struct_80125D00_State("CheeseIdle",
                    (Struct_80125D00_Begin)&Self::fn_8027F20C, 0,
                    (Struct_80125D00_Step)&Self::fn_8027F210));
        def->fn_801258C8("GoldFadeIn", new Struct_80125D00_State("GoldFadeIn",
                    (Struct_80125D00_Begin)&Self::fn_8027F414, 0,
                    (Struct_80125D00_Step)&Self::fn_8027F420));
        def->fn_801258C8("GoldMoveUp", new Struct_80125D00_State("GoldMoveUp",
                    (Struct_80125D00_Begin)&Self::fn_8027F538, 0,
                    (Struct_80125D00_Step)&Self::fn_8027F53C));
    } else {
        def->unk4++;
    }
    fn_80125D78(def);
}

// 0x80278438
Struct_80276FC0::~Struct_80276FC0() {
    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def = table->fn_80125CB8("IThinkHLCLine");
    if (--def->unk4 <= 0) {
        table->fn_80125BC0("IThinkHLCLine");
    }
}

// 0x80278568
// Makes a line's mode part
Struct_8002CE84* fn_80278568(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_80276FC0* part = (Struct_80276FC0*)fn_800959F4(sizeof(Struct_80276FC0), 0);
    new (part) Struct_80276FC0;
    part->fn_vt10(o);
    fn_802800B4(lbl_804E6770);
    return part;
}

// 0x802785D4
// Releases it
void Struct_80276FC0::fn_vt0C() {
    this->~Struct_80276FC0();
    fn_80095A24(this);
}

// 0x80278618
// Steps it on by dt
void Struct_80276FC0::fn_vt2C(float dt) {
    if (!unkE0) {
        unk74 += dt;
        unkA4 += dt;
        unkCC += dt;
        unkD0 += dt;
        unk98 = unk8C;
        fn_8027B148();
        fn_80125EE0(dt);
    }
}

// 0x802786B8
// Draws the line as lightning from its top to its bottom, in the line's tint
void Struct_80276FC0::fn_802786B8(Struct_80042090* r) {
    // NON-MATCHING: first draft
    Struct_802765C8* obj = static_cast<Struct_802765C8*>(r->Struct_80023F8C::unk4);
    Struct_80276FC0* part = static_cast<Struct_80276FC0*>(obj->unk34);
    Struct_800A76D8* lightning = obj->unk74;
    lbl_804E6938 = -1;
    RwRGBA white;
    white.red = 255;
    white.green = 255;
    white.blue = 255;
    white.alpha = 255;
    RwRGBA black;
    black.red = 0;
    black.green = 0;
    black.blue = 0;
    black.alpha = 0;
    if (obj->unk38 != 0 && obj->unk38->fn_vt50()) {
        white = *(RwRGBA*)obj->unk38->unk34;
    }
    lightning->fn_800A7730(&white, &white, &black);
    const Struct_80007C74& start = part->fn_8027A0E0();
    lightning->fn_800A76D8((const RwV3d*)&start);
    const Struct_80007C74& end = part->fn_8027A58C();
    lightning->fn_800A7704((const RwV3d*)&end);
    lightning->fn_vt14(0.01f);
    lightning->fn_vt18();
    lbl_804E6938 = 0;
}

// 0x802787E8
// Switches it on: finds its manager and puts it where its kind of line starts
bool Struct_80276FC0::fn_vt14() {
    Struct_802765C8* obj = fn_object();
    unk44 = obj->unk50->fn_8005E4E0(obj->unk70.fn_80069074());
    fn_80279138()->fn_802808D0(obj);
    unk4C = fn_randRange(static_cast<Struct_802769A0*>(fn_80279100())->unkB4,
                         static_cast<Struct_802769A0*>(fn_80279100())->unkB8);
    unk50 = fn_80279138()->fn_80280A4C(unk4C, Struct_80007C74(0.5f, 0.5f, 0.0f)).z;
    unkA4 = fn_randRange(0.0f, 3.1415927f);
    if (obj->unk78 == 0) {
        float x = fn_randRange(static_cast<Struct_802769A0*>(fn_80279100())->unkA4,
                               static_cast<Struct_802769A0*>(fn_80279100())->unkA8);
        float y = fn_randRange(static_cast<Struct_802769A0*>(fn_80279100())->unkAC, 0.5f);
        fn_80279FFC(fn_80279138()->fn_80280A4C(unk4C, Struct_80007C74(x, y, 0.0f)));
        fn_changeState("CheeseEntryEffect");
    } else if (obj->unk78 == 1) {
    } else if (obj->unk78 == 2) {
        float x = fn_randRange(static_cast<Struct_802769A0*>(fn_80279100())->unkA4,
                               static_cast<Struct_802769A0*>(fn_80279100())->unkA8);
        fn_80279FFC(fn_80279138()->fn_80280A4C(unk4C, Struct_80007C74(x, 1.1f, 0.0f)));
        fn_changeState("GoldFadeIn");
    }
    return true;
}

// 0x80278B28
// Switches it off
void Struct_80276FC0::fn_vt18() {
    fn_80279138()->fn_80280990(Struct_80023F8C::unk4);
}

// 0x80278B5C
void Struct_80276FC0::fn_80278B5C(const Struct_8009A2A8& name, Struct_80021F3C* a, Struct_80021F3C* b) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
    if (gmCallScript::BeginObject(name.fn_80069074(), &script->unk18, script->fn_8004724C(), false)) {
        if (a != 0) {
            gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(a->fn_80022D64())->fn_8004724C());
        }
        if (b != 0) {
            gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(b->fn_80022D64())->fn_8004724C());
        }
        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
        gmCallScript::End();
    }
}

// 0x80278E40
void Struct_80276FC0::fn_80278E40(const Struct_8009A2A8& name, Struct_80021F3C* a, int n) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
    if (gmCallScript::BeginObject(name.fn_80069074(), &script->unk18, script->fn_8004724C(), false)) {
        if (a != 0) {
            gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(a->fn_80022D64())->fn_8004724C());
        }
        gmCallScript::AddParamInt(n);
        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
        gmCallScript::End();
    }
}

// 0x80279100
Struct_80021F3C* Struct_80276FC0::fn_80279100() {
    return fn_getObject(unk44);
}

// 0x80279138
Struct_8027FFDC* Struct_80276FC0::fn_80279138() {
    Struct_80021F3C* o = fn_getObject(unk44);
    if (o == 0) {
        return 0;
    }
    return static_cast<Struct_8027FFDC*>(o->unk34);
}

// 0x80279184
Struct_80021F3C* Struct_80276FC0::fn_80279184(bool current) {
    const Struct_80026CAC& h = current ? unk6C : unk70;
    return fn_getObject(h);
}

// 0x802791D0
Struct_802840BC* Struct_80276FC0::fn_802791D0(bool current) {
    const Struct_80026CAC& h = current ? unk6C : unk70;
    Struct_80021F3C* o = fn_getObject(h);
    if (o == 0) {
        return 0;
    }
    return static_cast<Struct_802840BC*>(o->unk34);
}

// 0x80279230
// Whether it's been off the screen for a few steps
bool Struct_80276FC0::fn_80279230() {
    Struct_80021F3C* obj = Struct_80023F8C::unk4;
    Struct_80042090* model = obj->unk38;
    unsigned int frame = obj->unk50->unk8;
    if (frame == model->unk30 || !model->unk2C_80) {
        unk48 = 0;
        return false;
    }
    if (unk48 < 5) {
        unk48++;
        return false;
    }
    unk48 = 0;
    return true;
}

// 0x8027929C
bool Struct_80276FC0::fn_8027929C() {
    return unk6C.unk0 != 0;
}

// 0x802792B0
bool Struct_80276FC0::fn_802792B0() {
    if (unk6C.unk0 != 0) {
        return false;
    }
    if (fn_8012586C(fn_currentState(*this), "FadeOut") || fn_8012586C(fn_nextState(*this), "FadeOut")) {
        return false;
    }
    if (fn_802798CC()) {
        return false;
    }
    if (fn_8012586C(fn_currentState(*this), "CheeseEntryEffect") ||
        fn_8012586C(fn_nextState(*this), "CheeseEntryEffect")) {
        return false;
    }
    return true;
}

// 0x80279480
void Struct_80276FC0::fn_80279480(Struct_80021F3C* player, bool attached, bool respawn) {
    // NON-MATCHING: first draft
    Struct_802765C8* obj = fn_object();
    unk6C = player;
    int n = 0;
    if (obj->unk78 == 0) {
        unkF4 = true;
    }
    if (respawn) {
        fn_changeState("PlayerRespawn");
    } else if (attached) {
        fn_changeState("PlayerAttached");
    } else {
        Struct_802840BC* part = fn_partOf<Struct_802840BC>(unk6C);
        n = part->fn_80286DF8() ? 1 : 2;
        fn_changeState("PlayerAttaching");
    }
    fn_80278E40("OnPlayerAttach", player, n);
}

// 0x80279648
void Struct_80276FC0::fn_80279648(bool fade) {
    fn_80278B5C("OnPlayerDetach", fn_80279184(true), 0);
    unk70 = unk6C;
    unk6C.unk0 = 0;
    unk74 = 0.0f;
    fn_changeState(fade ? "FadeOut" : "PlayerDetachedMoveUp");
}

// 0x80279740
float Struct_80276FC0::fn_80279740() {
    return unk74;
}

// 0x80279748
void Struct_80276FC0::fn_80279748(Struct_80021F3C* o) {
    Struct_80026CAC h(o);
    if (unk78.fn_find(h) == -1) {
        unk78.fn_80009A94(h);
    }
}

// 0x80279808
void Struct_80276FC0::fn_80279808(Struct_80021F3C* o) {
    unk78.fn_remove(Struct_80026CAC(o));
}

// 0x802798C4
int Struct_80276FC0::fn_802798C4() {
    return unk78.unk4;
}

// 0x802798CC
bool Struct_80276FC0::fn_802798CC() {
    return unkC8 != 0;
}

// 0x802798E0
bool Struct_80276FC0::fn_802798E0() {
    if (fn_8012586C(fn_currentState(*this), "PlayerLoadingMoveUp") ||
        fn_8012586C(fn_currentState(*this), "PlayerLoadingMoveDownWait") ||
        fn_8012586C(fn_currentState(*this), "PlayerLoadingMoveDown") ||
        fn_8012586C(fn_currentState(*this), "PlayerLoaded")) {
        return true;
    }
    return false;
}

// 0x80279A7C
bool Struct_80276FC0::fn_80279A7C() {
    if (fn_802798E0()) {
        return false;
    }
    if (fn_8012586C(fn_currentState(*this), "PlayerRespawn")) {
        return false;
    }
    return true;
}

// 0x80279C8C
void Struct_80276FC0::fn_80279C8C() {
    if (fn_80279F14() >= 1.0f) {
        fn_changeState("PlayerLoadingMoveDownWait");
    } else {
        fn_changeState("PlayerLoadingMoveUp");
    }
}

// 0x80279D4C
void Struct_80276FC0::fn_80279D4C(float t) {
    // NON-MATCHING: first draft
    Struct_802765C8* obj = fn_object();
    fn_80278B5C("OnPlayerDetach", fn_80279184(true), 0);
    unk70 = unk6C;
    unk6C.unk0 = 0;
    unk74 = 0.0f;
    if (t <= obj->unk168.unk0[0]) {
        unkC4 = 0.0f;
    } else if (t >= obj->unk168.unk0[1]) {
        unkC4 = 1.0f;
    } else {
        unkC4 = (t - obj->unk168.unk0[0]) / (obj->unk168.unk0[1] - obj->unk168.unk0[0]);
    }
    unkC8 = t >= obj->unk170;
    if (unkC8) {
        fn_80278B5C("OnLoadReleaseHooking", fn_80279184(false), 0);
    }
    fn_changeState("PlayerLoadedRelease");
}

// 0x80279F14
float Struct_80276FC0::fn_80279F14() {
    Struct_802769A0* m = static_cast<Struct_802769A0*>(fn_80279100());
    Struct_80007C74 r = fn_partOf<Struct_8027FFDC>(unk44)
                             ->fn_80280A4C(unk4C, Struct_80007C74(0.0f, m->unkB0, 0.0f));
    Struct_80007C74 q = fn_8027A12C();
    return fabsf(q.y - r.y);
}

// 0x80279FFC
// Moves its frame to (v.x, v.y), at its depth
void Struct_80276FC0::fn_80279FFC(const Struct_80007C74& v) {
    Struct_80279FFC_Matrix m = Struct_80023F8C::unk4->fn_matrix();
    Struct_80007C74 p(v);
    p.z = unk50;
    m.unk30.x = p.x;
    m.unk30.y = p.y;
    m.unk30.z = p.z;
    m.unkC &= ~0x20000;
    RwFrameTransform(Struct_80023F8C::unk4->unk6C, &m, 0);
}

// 0x8027A0E0
Struct_80007C74 Struct_80276FC0::fn_8027A0E0() {
    Struct_80007C74 p(RwFrameGetLTM(Struct_80023F8C::unk4->unk6C)->unk30);
    return p;
}

// 0x8027A12C
// Where the player hangs
Struct_80007C74 Struct_80276FC0::fn_8027A12C() {
    return RwFrameGetLTM(Struct_80023F8C::unk4->unk6C)->unk30 + unk54;
}

// 0x8027A19C
float Struct_80276FC0::fn_8027A19C(bool b) {
    return b ? unk4C : unk50;
}

// 0x8027A1B4
bool Struct_80276FC0::fn_8027A1B4() {
    if (fn_object()->unk78 != 0) {
        return false;
    }
    return !unkF4;
}

// 0x8027A1DC
bool Struct_80276FC0::fn_8027A1DC() {
    if (fn_8012586C(fn_currentState(*this), "SafetyFadeIn") ||
        fn_8012586C(fn_currentState(*this), "SafetyPosition") ||
        fn_8012586C(fn_currentState(*this), "SafetyPause")) {
        return true;
    }
    return false;
}

// 0x8027A320
void Struct_80276FC0::fn_8027A320(float t, const Struct_80007C74& p) {
    fn_80279FFC(p);
    unkD4 = t;
    fn_changeState("SafetyFadeIn");
}

// 0x8027A468
bool Struct_80276FC0::fn_8027A468(const Struct_80026CAC& h) {
    return unkE4.fn_find(h) != -1;
}

// 0x8027A4C8
void Struct_80276FC0::fn_8027A4C8(const Struct_80026CAC& h) {
    if (unkE4.fn_find(h) == -1) {
        unkE4.fn_80009A94(h);
    }
}

// 0x8027A58C
// Where the line comes down from: the point above the screen over the line
Struct_80007C74 Struct_80276FC0::fn_8027A58C() {
    Struct_80007C74 s = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280BA8(fn_8027A0E0());
    s.y = -0.2f;
    return fn_partOf<Struct_8027FFDC>(unk44)->fn_80280A4C(unk4C, s);
}

// 0x8027A6AC
// Moves it by the player's input: the input picks one of eight directions' speed and reel rate,
// which the line accelerates towards, and it slows when there's no input
Struct_80007C74 Struct_80276FC0::fn_8027A6AC(float dt, bool noY) {
    // NON-MATCHING: first draft
    Struct_802765C8* obj = fn_object();
    Struct_80007C74 input = fn_partOf<Struct_802840BC>(unk6C)->fn_80285EAC();
    Struct_80007C74 vel = unk8C;
    if (noY) {
        input.y = 0.0f;
        vel.y = 0.0f;
    }
    if (fabsf(input.x) > 0.05f || fabsf(input.y) > 0.05f) {
        float a = atan2f(input.x, input.y);
        float af = fabsf(a);
        float step = 0.78539819f;
        int sector = (int)(af / step);
        float frac = af - sector * step;
        int i;
        int j;
        float t;
        if (a > 0.0f) {
            i = sector;
            j = sector + 1;
            t = 1.0f - frac / step;
        } else {
            int half = (int)(3.1415927f / step);
            j = half + (half - sector);
            i = j - 1;
            if (j > half * 2 - 1) {
                j = 0;
            }
            t = frac / step;
        }
        unk88 = fn_lerp(obj->unkCC.unk0[j], obj->unkCC.unk0[i], t) * fn_length(input);
        Struct_80007C74 dir = input;
        fn_normalize(dir);
        dir *= unk88 * fn_length(input);
        vel += dir * obj->unkC4 * dt;
        if (fn_length(vel) > unk88) {
            fn_normalize(vel);
            vel *= unk88;
        }
        float rate = fn_lerp(obj->unkEC.unk0[j], obj->unkEC.unk0[i], t);
        if (fabsf(rate) > 0.02f) {
            if (unkD8 == 0) {
                unkD8 = static_cast<Struct_80047DF8*>(obj->fn_80022EF4())
                            ->fn_80047F68(fn_partOf<Struct_802840BC>(unk6C)->unk40 + "reel", false, 0.0f);
            }
            float ay = fabsf(input.y);
            float ax = fabsf(input.x);
            float volume;
            if (ax > ay) {
                if (ax < 0.5f) {
                    ax = 0.2f;
                }
                volume = ax < lbl_804E6110 ? lbl_804E6110 : (ax > lbl_804E6114 ? lbl_804E6114 : ax);
            } else {
                if (ay < 0.5f) {
                    ay = 0.2f;
                }
                volume = ay < lbl_804E6118 ? lbl_804E6118 : (ay > lbl_804E611C ? lbl_804E611C : ay);
            }
            if (unkD8 != 0) {
                unkD8->fn_80047C2C(rate);
                unkD8->fn_80047C7C(volume);
            }
        } else if (unkD8 != 0) {
            unkD8->fn_80047AB4(0.15f, false);
            unkD8 = 0;
        }
    } else if (unkD8 != 0) {
        unkD8->fn_80047AB4(0.15f, false);
        unkD8 = 0;
    }
    if (0.0f != vel.x) {
        float x = vel.x - dt * (vel.x * obj->unkC8);
        vel.x = x < -unk88 ? -unk88 : (x > unk88 ? unk88 : x);
    }
    if (vel.y < 0.0f) {
        vel.y -= dt * (vel.y * obj->unkC8);
        vel.y = vel.y < lbl_804E6120 ? vel.y : lbl_804E6120;
    }
    if (vel.y > 0.0f) {
        vel.y -= dt * (vel.y * obj->unkC8);
        vel.y = vel.y > lbl_804E6124 ? vel.y : lbl_804E6124;
    }
    Struct_80007C74 pos = fn_worldPosition(Struct_80023F8C::unk4) + vel * dt;
    if (noY) {
        unk8C.x = vel.x;
    } else {
        unk8C = vel;
    }
    return pos;
}

// 0x8027B148
// Stops the sounds once there's no player, and plays the charging sound while it's loaded
void Struct_80276FC0::fn_8027B148() {
    Struct_80021F3C* obj = Struct_80023F8C::unk4;
    if (fn_partOf<Struct_802840BC>(unk6C) == 0) {
        if (unkD8 != 0) {
            unkD8->fn_80047AB4(0.2f, false);
            unkD8 = 0;
        }
    } else if (fn_8012586C(fn_currentState(*this), "PlayerLoaded")) {
        if (unkDC == 0) {
            unkDC = static_cast<Struct_80047DF8*>(obj->fn_80022EF4())
                        ->fn_80047F68(fn_partOf<Struct_802840BC>(unk6C)->unk40 + "charge", false, 0.0f);
        }
    } else if (unkDC != 0) {
        unkDC->fn_80047AB4(0.2f, false);
        unkDC = 0;
    }
}

// 0x8027B304
// A player's getting on: it drops under their weight
void Struct_80276FC0::fn_8027B304() {
    // NON-MATCHING: first draft
    Struct_802765C8* obj = fn_object();
    unkB4 = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280E8C(fn_8027A0E0(), unk54, true, 0, false, false);
    fn_80279FFC(unkB4);
    unkA8 = fn_partOf<Struct_802840BC>(unk6C)->fn_80286DF8();
    const Struct_802765C8_Fall* fall = unkA8 ? &obj->unk10C : &obj->unk124;
    Struct_80007C74 s = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280BA8(fn_8027A12C());
    float v;
    if (s.y > 0.5f) {
        float over = 2.0f * (s.y - 0.5f);
        unkAC = 1.0f - over;
        v = fn_max(fall->unk0[0] * unkAC, fall->unk0[1]);
    } else {
        v = fall->unk0[0];
    }
    unk8C = Struct_80007C74(0.0f, -v, 0.0f);
    unk98 = unk8C;
    unkC0 = false;
}

// 0x8027B61C
// It drops, then swings back up; once it's back the player's on it
void Struct_80276FC0::fn_8027B61C(float dt) {
    // NON-MATCHING: first draft
    Struct_802765C8* obj = fn_object();
    const Struct_802765C8_Fall* fall = unkA8 ? &obj->unk10C : &obj->unk124;
    Struct_80007C74 q = fn_8027A6AC(dt, true);
    if (unkC0) {
        if (q.y >= unkB0) {
            unk8C.y = fn_max(unk8C.y - dt * (unk8C.y * fall->unk0[5]), lbl_804E6128);
        } else {
            unk8C.y += fall->unk0[4] * dt;
        }
    } else {
        unk8C.y += fall->unk0[2] * dt;
    }
    if (unk8C.y > 0.0f && unk98.y <= 0.0f) {
        if (unkAC == 0.0f || unkAC > 0.5f) {
            unkB0 = q.y + fall->unk0[3];
        } else {
            unkB0 = q.y + 0.5f * fall->unk0[3];
        }
        Struct_80007C74 s = fn_partOf<Struct_8027FFDC>(unk44)->fn_802812A4();
        unkB0 = fn_min(unkB0, s.y);
        unkC0 = true;
    }
    q.y += unk8C.y * dt;
    q = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280DBC(unkA4, q, &obj->unk14C);
    q = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280E8C(q, unk54, true, &unk8C, false, false);
    fn_80279FFC(q);
    fn_partOf<Struct_802840BC>(unk6C)->fn_80286C3C(fn_8027A12C());
    if (unkC0 && q.y >= unkB0 && unk8C.y < 1.5f) {
        fn_changeState("PlayerAttached");
        fn_partOf<Struct_802840BC>(unk6C)->fn_machine().fn_vt0C("LineAttached", true, 0.0f);
    }
}

// 0x8027BB28
void Struct_80276FC0::fn_8027BB28() {
}

// 0x8027BB2C
// Steered by the player
void Struct_80276FC0::fn_8027BB2C(float dt) {
    Struct_802765C8* obj = fn_object();
    Struct_80007C74 p = fn_8027A6AC(dt, false);
    p = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280DBC(unkA4, p, &obj->unk14C);
    p = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280E8C(p, unk54, true, &unk8C, false, false);
    fn_80279FFC(p);
    fn_partOf<Struct_802840BC>(unk6C)->fn_80286C3C(fn_8027A12C());
}

// 0x8027BDC0
void Struct_80276FC0::fn_8027BDC0() {
    unk8C.y = fn_object()->unk174.unk0[0];
    unkB4 = fn_8027A0E0();
}

// 0x8027BE18
// Loading: up a unit, slowing at the top
void Struct_80276FC0::fn_8027BE18(float dt) {
    // NON-MATCHING: first draft
    Struct_802765C8* obj = fn_object();
    if (fn_partOf<Struct_802840BC>(unk6C)->fn_80286828()) {
        fn_changeState("PlayerLoadingMoveDown");
    }
    Struct_80007C74 q = fn_8027A6AC(dt, true);
    if (q.y < 1.0f + unkB4.y) {
        unk8C.y += obj->unk174.unk0[1] * dt;
    } else {
        unk8C.y = fn_max(unk8C.y - dt * (obj->unk174.unk0[2] * fabsf(unk8C.y)), lbl_804E612C);
    }
    q.y += unk8C.y * dt;
    q = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280DBC(unkA4, q, &obj->unk14C);
    q = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280E8C(q, unk54, true, &unk8C, false, false);
    fn_80279FFC(q);
    fn_partOf<Struct_802840BC>(unk6C)->fn_80286C3C(fn_8027A12C());
}

// 0x8027C1BC
void Struct_80276FC0::fn_8027C1BC() {
    unk8C.y = 0.0f;
}

// 0x8027C1C8
// Waiting to load: steered sideways
void Struct_80276FC0::fn_8027C1C8(float dt) {
    // NON-MATCHING: first draft
    Struct_802765C8* obj = fn_object();
    if (fn_partOf<Struct_802840BC>(unk6C)->fn_80286828()) {
        fn_changeState("PlayerLoadingMoveDown");
    }
    Struct_80007C74 p = fn_8027A6AC(dt, true);
    p = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280DBC(unkA4, p, &obj->unk14C);
    p = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280E8C(p, unk54, true, &unk8C, true, false);
    fn_80279FFC(p);
    fn_partOf<Struct_802840BC>(unk6C)->fn_80286C3C(fn_8027A12C());
}

// 0x8027C504
void Struct_80276FC0::fn_8027C504() {
    unk8C.y = fn_object()->unk180.unk0[0];
    unkB4 = fn_8027A0E0();
}

// 0x8027C55C
// Loading: down a unit, until it stops
void Struct_80276FC0::fn_8027C55C(float dt) {
    // NON-MATCHING: first draft
    Struct_802765C8* obj = fn_object();
    Struct_80007C74 q = fn_8027A6AC(dt, true);
    if (q.y > unkB4.y - 1.0f) {
        unk8C.y -= obj->unk180.unk0[1] * dt;
    } else {
        unk8C.y = fn_min(unk8C.y + dt * (obj->unk180.unk0[2] * fabsf(unk8C.y)), lbl_804E6130);
    }
    q.y += unk8C.y * dt;
    q = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280DBC(unkA4, q, &obj->unk14C);
    q = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280E8C(q, unk54, true, &unk8C, false, false);
    fn_80279FFC(q);
    fn_partOf<Struct_802840BC>(unk6C)->fn_80286C3C(fn_8027A12C());
    if (fabsf(unk8C.y) < 0.05f) {
        fn_changeState("PlayerLoaded");
        fn_partOf<Struct_802840BC>(unk6C)->fn_machine().fn_vt0C("LineLoaded", true, 0.0f);
    }
}

// 0x8027C948
void Struct_80276FC0::fn_8027C948() {
}

// 0x8027C94C
// Loaded: steered by the player while it charges
void Struct_80276FC0::fn_8027C94C(float dt) {
    Struct_802765C8* obj = fn_object();
    Struct_80007C74 p = fn_8027A6AC(dt, false);
    p = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280DBC(unkA4, p, &obj->unk14C);
    p = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280E8C(p, unk54, true, &unk8C, false, false);
    fn_80279FFC(p);
    fn_partOf<Struct_802840BC>(unk6C)->fn_80286C3C(fn_8027A12C());
}

// 0x8027CBE0
void Struct_80276FC0::fn_8027CBE0() {
    unk8C = lbl_804C0F60;
}

// 0x8027CC00
// Released: it shoots up, faster the longer it was charged
void Struct_80276FC0::fn_8027CC00(float dt) {
    // NON-MATCHING: first draft
    Struct_802765C8* obj = fn_object();
    float accel = fn_lerp(obj->unk84.unk0[0], obj->unk8C.unk0[0], unkC4);
    float maxSpeed = fn_lerp(obj->unk84.unk0[1], obj->unk8C.unk0[1], unkC4);
    unk8C += Struct_80007C74(0.0f, accel, 0.0f) * dt;
    if (fn_length(unk8C) > maxSpeed) {
        fn_normalize(unk8C);
        unk8C *= maxSpeed;
    }
    fn_80279FFC(fn_worldPosition(Struct_80023F8C::unk4) + unk8C * dt);
}

// 0x8027D084
void Struct_80276FC0::fn_8027D084() {
    unk8C = lbl_804C0F60;
}

// 0x8027D0A4
// Without a player: up and off the screen, then freed
void Struct_80276FC0::fn_8027D0A4(float dt) {
    Struct_802765C8* obj = fn_object();
    float accel = obj->unk94.unk0[0];
    float maxSpeed = obj->unk94.unk0[1];
    unk8C += Struct_80007C74(0.0f, accel, 0.0f) * dt;
    if (fn_length(unk8C) > maxSpeed) {
        fn_normalize(unk8C);
        unk8C *= maxSpeed;
    }
    Struct_80007C74 p = fn_worldPosition(Struct_80023F8C::unk4) + unk8C * dt;
    p = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280DBC(unkA4, p, &obj->unk13C);
    p = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280E8C(p, unk54, true, 0, true, true);
    fn_80279FFC(p);
    if (fn_80279230()) {
        Struct_8005DF84* world = obj->unk50;
        Struct_80026CAC h(obj);
        if (world->unk100.fn_find(h) == -1) {
            world->unk100.fn_80009A94(h);
        }
    }
}

// 0x8027D73C
void Struct_80276FC0::fn_8027D73C() {
}

// 0x8027D740
// Bringing a player back: up to the top of the screen, then the player's on it
void Struct_80276FC0::fn_8027D740(float dt) {
    // NON-MATCHING: first draft
    Struct_802765C8* obj = fn_object();
    float accel = obj->unk9C.unk0[0];
    float maxSpeed = obj->unk9C.unk0[1];
    float drag = obj->unk9C.unk0[2];
    bool out = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280FCC(
        fn_8027A12C(), fn_partOf<Struct_802840BC>(unk6C)->fn_80286DD0());
    if (out) {
        unk8C += Struct_80007C74(0.0f, accel, 0.0f) * dt;
        if (fn_length(unk8C) > maxSpeed) {
            fn_normalize(unk8C);
            unk8C *= maxSpeed;
        }
    } else {
        unk8C.y = fn_max(unk8C.y - dt * (unk8C.y * drag), lbl_804E6134);
    }
    Struct_80007C74 p = fn_worldPosition(Struct_80023F8C::unk4) + unk8C * dt;
    p = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280DBC(unkA4, p, &obj->unk14C);
    p = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280E8C(p, unk54, true, 0, true, true);
    fn_80279FFC(p);
    fn_partOf<Struct_802840BC>(unk6C)->fn_80286C3C(fn_8027A12C());
    if (!out) {
        fn_changeState("PlayerAttached");
        fn_partOf<Struct_802840BC>(unk6C)->fn_802859BC("OnRespawnPlayerReady", 0, 0);
        fn_partOf<Struct_802840BC>(unk6C)->fn_machine().fn_vt0C("LineAttached", true, 0.0f);
    }
}

// 0x8027DFC0
void Struct_80276FC0::fn_8027DFC0() {
    unk8C = lbl_804C0F60;
    unkCC = 0.0f;
}

// 0x8027DFE8
// Fades out, then it's freed
void Struct_80276FC0::fn_8027DFE8(float dt) {
    // NON-MATCHING: first draft
    Struct_802765C8* obj = fn_object();
    unkCC = fn_clamp(unkCC + dt, lbl_804E6138, lbl_804E613C);
    RwRGBA c;
    c.red = c.green = c.blue = 255;
    c.alpha = (unsigned char)(255.0f * (1.0f - unkCC));
    obj->unk38->fn_vt4C(true, (const unsigned char*)&c);
    if (unkCC == 1.0f) {
        fn_changeState("None");
        Struct_8005DF84* world = obj->unk50;
        Struct_80026CAC h(obj);
        if (world->unk100.fn_find(h) == -1) {
            world->unk100.fn_80009A94(h);
        }
    }
}

// 0x8027E18C
void Struct_80276FC0::fn_8027E18C() {
    unkCC = 0.0f;
}

// 0x8027E198
// Fades in, then moves into position
void Struct_80276FC0::fn_8027E198(float dt) {
    Struct_802765C8* obj = fn_object();
    unkCC = fn_clamp(unkCC + dt, lbl_804E6140, lbl_804E6144);
    RwRGBA c;
    c.red = c.green = c.blue = 255;
    c.alpha = (unsigned char)(255.0f * unkCC);
    obj->unk38->fn_vt4C(true, (const unsigned char*)&c);
    if (unkCC == 1.0f) {
        obj->unk38->fn_vt4C(false, (const unsigned char*)&c);
        fn_changeState("SafetyPosition");
    }
}

// 0x8027E2B0
void Struct_80276FC0::fn_8027E2B0() {
}

// 0x8027E2B4
// Moves up into the screen, then pauses
void Struct_80276FC0::fn_8027E2B4(float dt) {
    Struct_802765C8* obj = fn_object();
    float accel = obj->unkA8.unk0[0];
    float maxSpeed = obj->unkA8.unk0[1];
    float drag = obj->unkA8.unk0[2];
    bool out = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280FCC(fn_8027A0E0(), lbl_804E68F0);
    if (out) {
        unk8C += Struct_80007C74(0.0f, accel, 0.0f) * dt;
        if (fn_length(unk8C) > maxSpeed) {
            fn_normalize(unk8C);
            unk8C *= maxSpeed;
        }
    } else {
        unk8C.y = fn_max(unk8C.y - dt * (unk8C.y * drag), lbl_804E6148);
    }
    Struct_80007C74 p = fn_worldPosition(Struct_80023F8C::unk4) + unk8C * dt;
    p = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280DBC(unkA4, p, &obj->unk13C);
    p = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280E8C(p, unk54, true, 0, true, true);
    fn_80279FFC(p);
    if (!out && unk8C.y <= 0.05f) {
        fn_changeState("SafetyPause");
    }
}

// 0x8027E964
void Struct_80276FC0::fn_8027E964() {
    unk8C = lbl_804C0F60;
    unkD0 = 0.0f;
}

// 0x8027E98C
// Sways in place for the time it was given
void Struct_80276FC0::fn_8027E98C(float dt) {
    Struct_802765C8* obj = fn_object();
    Struct_80007C74 p = fn_8027A0E0();
    p = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280DBC(unkA4, p, &obj->unk13C);
    fn_80279FFC(p);
    if (unkD0 >= unkD4) {
        fn_changeState("SafetyLeave");
    }
}

// 0x8027EB68
void Struct_80276FC0::fn_8027EB68() {
}

// 0x8027EB6C
// Up and off the screen again, then freed
void Struct_80276FC0::fn_8027EB6C(float dt) {
    Struct_802765C8* obj = fn_object();
    float accel = obj->unkB4.unk0[0];
    float maxSpeed = obj->unkB4.unk0[1];
    unk8C += Struct_80007C74(0.0f, accel, 0.0f) * dt;
    if (fn_length(unk8C) > maxSpeed) {
        fn_normalize(unk8C);
        unk8C *= maxSpeed;
    }
    Struct_80007C74 p = fn_worldPosition(Struct_80023F8C::unk4) + unk8C * dt;
    p = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280DBC(unkA4, p, &obj->unk13C);
    p = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280E8C(p, unk54, true, 0, true, true);
    fn_80279FFC(p);
    if (fn_80279230()) {
        Struct_8005DF84* world = obj->unk50;
        Struct_80026CAC h(obj);
        if (world->unk100.fn_find(h) == -1) {
            world->unk100.fn_80009A94(h);
        }
    }
}

// 0x8027F204
void Struct_80276FC0::fn_8027F204() {
}

// 0x8027F208
void Struct_80276FC0::fn_8027F208(float dt) {
}

// 0x8027F20C
void Struct_80276FC0::fn_8027F20C() {
}

// 0x8027F210
// A cheese line sways where it is
void Struct_80276FC0::fn_8027F210(float dt) {
    Struct_802765C8* obj = fn_object();
    Struct_80007C74 p = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280DBC(unkA4, fn_8027A0E0(), &obj->unk13C);
    p = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280E8C(p, unk54, true, 0, false, false);
    fn_80279FFC(p);
}

// 0x8027F414
void Struct_80276FC0::fn_8027F414() {
    unkCC = 0.0f;
}

// 0x8027F420
// A gold line fades in, then comes up
void Struct_80276FC0::fn_8027F420(float dt) {
    Struct_802765C8* obj = fn_object();
    unkCC = fn_clamp(unkCC + dt, lbl_804E614C, lbl_804E6150);
    RwRGBA c;
    c.red = c.green = c.blue = 255;
    c.alpha = (unsigned char)(255.0f * unkCC);
    obj->unk38->fn_vt4C(true, (const unsigned char*)&c);
    if (unkCC == 1.0f) {
        obj->unk38->fn_vt4C(false, (const unsigned char*)&c);
        fn_changeState("GoldMoveUp");
    }
}

// 0x8027F538
void Struct_80276FC0::fn_8027F538() {
}

// 0x8027F53C
// A gold line rises, and is freed once it's left the top of the screen
void Struct_80276FC0::fn_8027F53C(float dt) {
    Struct_802765C8* obj = fn_object();
    float accel = obj->unkBC.unk0[0];
    float maxSpeed = obj->unkBC.unk0[1];
    unk8C += Struct_80007C74(0.0f, accel, 0.0f) * dt;
    if (fn_length(unk8C) > maxSpeed) {
        fn_normalize(unk8C);
        unk8C *= maxSpeed;
    }
    Struct_80007C74 p = fn_worldPosition(Struct_80023F8C::unk4) + unk8C * dt;
    p = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280DBC(unkA4, p, &obj->unk13C);
    p = fn_partOf<Struct_8027FFDC>(unk44)->fn_80280E8C(p, unk54, true, 0, true, true);
    fn_80279FFC(p);
    if (fn_partOf<Struct_8027FFDC>(unk44)->fn_80280BA8(p).y < 0.5f && fn_80279230()) {
        Struct_8005DF84* world = obj->unk50;
        Struct_80026CAC h(obj);
        if (world->unk100.fn_find(h) == -1) {
            world->unk100.fn_80009A94(h);
        }
    }
}

// 0x8027FC38
// HLC_Line_SetPositionXY(position): moves a line
int fn_8027FC38(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, v, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    if (o->fn_vt44() != 0x87) {
        return GM_EXCEPTION;
    }
    Struct_80276FC0* part = static_cast<Struct_80276FC0*>(o->unk34);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->fn_80279FFC(*v);
    return GM_OK;
}

// 0x8027FDD0
// HLC_Line_SetGizmoOffset(which, offset): sets where the player hangs from a line
int fn_8027FDD0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_INT_PARAM(which, 0);
    GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, v, 1);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    if (o->fn_vt44() != 0x87) {
        return GM_EXCEPTION;
    }
    Struct_80276FC0* part = static_cast<Struct_80276FC0*>(o->unk34);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (which == 0) {
        part->unk54 = *v;
    } else if (which == 1) {
        part->unk60 = *v;
    } else {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x8027FF10
// HLC_Line_BeginCheeseBehaviour(): a cheese line starts swaying
int fn_8027FF10(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    if (o->fn_vt44() != 0x87) {
        return GM_EXCEPTION;
    }
    Struct_80276FC0* part = static_cast<Struct_80276FC0*>(o->unk34);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->fn_changeState("CheeseIdle");
    return GM_OK;
}

// 0x8027FFDC
// HLC_Line_Pause(pause): stops a line and starts it again
int fn_8027FFDC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(pause, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    if (o->fn_vt44() != 0x87) {
        return GM_EXCEPTION;
    }
    Struct_80276FC0* part = static_cast<Struct_80276FC0*>(o->unk34);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->unkE0 = pause == 1;
    return GM_OK;
}

// A line's script functions
gmFunctionEntry lbl_803A12E8[] = {
    {"HLC_Line_SetPositionXY", fn_8027FC38},
    {"HLC_Line_SetGizmoOffset", fn_8027FDD0},
    {"HLC_Line_BeginCheeseBehaviour", fn_8027FF10},
    {"HLC_Line_Pause", fn_8027FFDC},
};

// 0x802800B4
// Registers the functions for objects
void fn_802800B4(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_803A12E8, 4);
}
