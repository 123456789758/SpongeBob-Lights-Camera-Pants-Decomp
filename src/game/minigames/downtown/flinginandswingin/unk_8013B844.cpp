// Flingin' & Swingin': The players. Each player hangs from anchors on a line it shares with the
// other player, swings and slings itself from anchor to anchor, falls and respawns, run by a state
// machine (None, Frozen, HangNoAction, AnchorRespawn, AnchorHoldWaiting, AnchorHoldContemplating-
// NextTarget, AnchorHold, Swinging, Freefall, Slingshot); it keeps its effects (the line's glow and
// ends) where they should be, calls the script's On... functions as it changes state and picks the
// anchor to go to. Also the script function that turns the players' input off and on. The file name
// and the names in it are made up.
#include "game/minigames/downtown/flinginandswingin/unk_8013B844.h"
#include "game/minigames/downtown/flinginandswingin/unk_80143C28.h"
#include "game/minigames/downtown/flinginandswingin/unk_8013A62C.h"
#include "game/minigames/downtown/flinginandswingin/unk_80138D50.h"
#include "game/minigames/bonus/tetheredandweathered/unk_801257B8.h"
#include "engine/system/unk_8002096C.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/math/unk_80093884.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8006E550.h"
#include "engine/math/unk_8009D3A8.h"
#include "engine/world/unk_800604C0.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/parts/unk_80039F30.h"
#include "engine/physics/unk_80007BC8.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <stdlib.h>
#include <new>
#include <math.h>
#include "engine/sound/unk_80047788.h"
#include "engine/util/unk_8009C08C.h"

// unk_8009D394.cpp
extern Struct_8009D394 lbl_804E68F0;

extern "C" {
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag* m, int combine);
}

// A matrix by its rows (what RwMatrixTag is, copied a member at a time)
struct Struct_80142BD8_Matrix {
    // Where it puts things
    Struct_80007C74 fn_place() const { return unk30; }

    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ unsigned int unkC;
    /* 0x10 */ Struct_80007C74 unk10;
    /* 0x1C */ unsigned int unk1C;
    /* 0x20 */ Struct_80007C74 unk20;
    /* 0x2C */ unsigned int unk2C;
    /* 0x30 */ Struct_80007C74 unk30;
    /* 0x3C */ unsigned int unk3C;
};

inline Struct_80007C74::Struct_80007C74() {}

// Makes v's length 1 (if it has any), and gives what it was
static inline float fn_normalize(Struct_80007C74* v) {
    float lengthSq = v->fn_lengthSq();
    float len = sqrtf(lengthSq);
    if (len == 0.0f) {
        v->x = v->y = v->z = 0.0f;
    } else {
        float s = 1.0f / len;
        v->x *= s;
        v->y *= s;
        v->z *= s;
    }
    return len;
}

// v made a length of 1 (0 if it has none)
static inline Struct_80007C74 fn_normalized(const Struct_80007C74& v) {
    float lengthSq = v.fn_lengthSq();
    float len = sqrtf(lengthSq);
    Struct_80007C74 r = v;
    if (len == 0.0f) {
        r.x = r.y = r.z = 0.0f;
    } else {
        r *= 1.0f / len;
    }
    return r;
}

// Moves what a collision part checks away from its object
static inline void fn_setOffset(Struct_800331EC* c, const Struct_80007C74& v) {
    c->fn_vt118(&v, false);
}

// The connection's part
inline Struct_80143C28* Struct_8013B844::fn_connection() const {
    Struct_80021F3C* o = fn_getObject(unk574);
    if (o != 0) {
        return static_cast<Struct_80143C28*>(o->unk34);
    }
    return 0;
}

// The other player's part
inline Struct_8013B844* Struct_8013B844::fn_other() {
    Struct_80143C28* conn = fn_connection();
    return conn->fn_801452B4(conn->fn_80145238(fn_object()) == 0);
}

// Where it is
inline Struct_80007C74 Struct_8013B844::fn_place() const {
    const RwMatrixTag* m = RwFrameGetLTM(fn_object()->unk6C);
    return Struct_80007C74(m->pos.x, m->pos.y, m->pos.z);
}

// Where its hand is: above its place by how high the line is held
inline Struct_80007C74 Struct_8013B844::fn_hand() const {
    float lift = fn_lineObject()->unkF0;
    return fn_place() + Struct_80007C74(0.0f, lift, 0.0f);
}

// Where all of frame is in the world
static inline Struct_80142BD8_Matrix fn_matrixOf(RwFrame* frame) {
    return *reinterpret_cast<const Struct_80142BD8_Matrix*>(RwFrameGetLTM(frame));
}

// Where all of frame's matrix puts things
static inline Struct_80007C74 fn_placeOf(RwFrame* frame) {
    return Struct_80007C74(fn_matrixOf(frame).fn_place());
}

// The same, from all of where its object is
inline Struct_80007C74 Struct_8013B844::fn_handNow() const {
    float lift = fn_lineObject()->unkF0;
    return fn_placeOf(fn_object()->unk6C) + Struct_80007C74(0.0f, lift, 0.0f);
}

// n kept between lo and hi
static inline int fn_limit(int n, int lo, int hi) {
    if (n < lo) {
        return lo;
    }
    if (n > hi) {
        return hi;
    }
    return n;
}

// Whether the pair have held on to so many anchors that it's time to think about the next one
inline bool Struct_8013B844::fn_thinks() {
    Struct_8013B6E4_Object* o = fn_object();
    Struct_80143C28* conn = fn_connection();
    int lo = o->unkA0;
    int hi = o->unkA4;
    int n = lo + (int)(unk150 * ((float)hi - (float)lo));
    if (conn->unkDC >= fn_limit(n, lo, hi)) {
        conn->unkDC = 0;
        return true;
    }
    return false;
}

// Whether the line points at the anchor it's going to (a bad player's guess is wide of it)
inline bool Struct_8013B844::fn_linedUp() {
    Struct_80143C28* conn = static_cast<Struct_80143C28*>(fn_partOf(unk574));
    float chance = 1.0f;
    if (!fn_other()->fn_vt48()) {
        chance = fn_800BF968(2, true, unk150);
    }
    float angle = conn->fn_80145D58(Struct_80026CAC(unk5B4.unk0));
    if (fn_randRange(0.0f, 1.0f) < chance) {
        if (conn->unkB4 < angle + 0.1f && conn->unkB4 > angle - 0.1f) {
            return true;
        }
    } else {
        float wide = fn_randRange(0.0f, 1.5707964f);
        if (conn->unkB4 < angle + wide && conn->unkB4 > angle - wide) {
            return true;
        }
    }
    return false;
}

// How far through an animation is (0 if it isn't playing)
static inline float fn_phaseOf(const Struct_8001C9D4& a) {
    if (a.unk4 != 0) {
        return a.unk4->fn_phase();
    }
    return 0.0f;
}

// The toon effects of o
static inline Struct_80047DF8* fn_effects(Struct_80021F3C* o) {
    return o->fn_80022EF4();
}

// Its grab found nothing: the grabbing animation plays, and once it's over it misses
inline void Struct_8013B844::fn_missed(Struct_80021F3C* o) {
    unk68.fn_8001CE00(o->unk30);
    unk3B8[6].unkC = 1.0f;
    unk68.fn_8001CE54();
    if (fn_phaseOf(unk3B8[6]) > 0.95f) {
        unk5AC = 2;
        fn_effects(o)->fn_80047F68(unk40 + "miss_peg", false, 0.0f);
    }
}

// The missing animation plays, and once it's over it can grab again
inline void Struct_8013B844::fn_recover(Struct_80021F3C* o) {
    unk68.fn_8001CE00(o->unk30);
    unk3B8[7].unkC = 1.0f;
    unk68.fn_8001CE54();
    if (fn_phaseOf(unk3B8[7]) > 0.95f) {
        unk5AC = 0;
    }
}

// Takes hold of the anchor it was going to (the connection is told)
inline void Struct_8013B844::fn_take() {
    Struct_8013B6E4_Object* o = fn_object();
    unk578 = unk57C;
    unk57C = unk580;
    unk580.unk0 = 0;
    unk612 = static_cast<Struct_8014A890*>(fn_objectOf(unk57C))->unk74;
    fn_connection()->fn_80145328(o);
    unk5A4 = 0.0f;
}

// Lets go of the anchor it's holding (the connection is told) and starts falling
inline void Struct_8013B844::fn_letGo() {
    Struct_8013B6E4_Object* o = fn_object();
    unk578 = unk57C;
    unk57C.unk0 = 0;
    unk580.unk0 = 0;
    fn_connection()->fn_80145750(o);
    unk594.fn_start(1.0f);
    unk5A8 = 0.0f;
    unk612 = false;
}

// The state a machine has been put in (0 before the first)
static inline Struct_80125D00_State* fn_stateNow(const Struct_8013B844* p) {
    return p->unk10;
}

// The state a machine is in
static inline Struct_80125D00_State* fn_currentState(Struct_8013B844* p) {
    Struct_80125D00_State* s = fn_stateNow(p);
    if (s == 0) {
        s = p->unk8->fn_801258F4("None");
    }
    return s;
}

// The state a machine was in before it switched
static inline Struct_80125D00_State* fn_lastState(Struct_8013B844* p) {
    Struct_80125D00_State* s = p->unkC;
    if (s == 0) {
        s = p->unk8->fn_801258F4("None");
    }
    return s;
}

// 0x8013B844
// Sets it up: the state machine's states are made the first time (and shared by every player)
Struct_8013B844::Struct_8013B844() {
    unk56C = 0;
    unk5A0 = 0.0f;
    unk5A4 = 0.0f;
    unk5A8 = 0.0f;
    unk5AC = 0;
    unk5B0 = false;
    unk5C0 = false;
    unk5C4 = 0.0f;
    unk5D0 = 0.0f;
    unk5D4 = false;
    unk5D8 = lbl_804C0F60;
    unk5E4 = 0.0f;
    unk5E8 = 0;
    unk5F8 = false;
    unk608 = false;
    unk609 = false;
    unk60A = false;
    unk60C = 0;
    unk610 = false;
    unk611 = false;
    unk612 = false;
    unk570.unk0 = 0;
    unk574.unk0 = 0;
    unk578.unk0 = 0;
    unk57C.unk0 = 0;
    unk580.unk0 = 0;
    unk584.unk0 = 0;
    unk588.unk0 = 0;
    unk58C.unk0 = 0;
    unk590.unk0 = 0;
    unk5BC.unk0 = 0;
    unk5C8.unk0 = 0;
    unk5CC.unk0 = 0;
    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def;
    bool made = !(def = table->fn_80125CB8("IThink_FS_Player"));
    if (made) {
        def = table->fn_801259C8("IThink_FS_Player", 0);
        typedef Struct_8013B844 Self;
        typedef Struct_80125D00_Begin Begin;
        typedef Struct_80125D00_Step Step;
        def->fn_801258C8("None", new Struct_80125D00_State("None", 0, 0, 0));
        def->fn_801258C8("Frozen",
                         new Struct_80125D00_State("Frozen", (Begin)&Self::fn_8013F820,
                                                   0, (Step)&Self::fn_8013F824));
        def->fn_801258C8("HangNoAction",
                         new Struct_80125D00_State("HangNoAction", (Begin)&Self::fn_8013F828,
                                                   0, (Step)&Self::fn_8013F82C));
        def->fn_801258C8("AnchorRespawn",
                         new Struct_80125D00_State("AnchorRespawn", (Begin)&Self::fn_8013F874,
                                                   0, (Step)&Self::fn_8013F884));
        def->fn_801258C8("AnchorHoldWaiting",
                         new Struct_80125D00_State("AnchorHoldWaiting", (Begin)&Self::fn_8013FD2C,
                                                   0, (Step)&Self::fn_8013FD94));
        def->fn_801258C8("AnchorHoldContemplatingNextTarget",
                         new Struct_80125D00_State("AnchorHoldContemplatingNextTarget",
                                                   (Begin)&Self::fn_8014003C, 0,
                                                   (Step)&Self::fn_8014017C));
        def->fn_801258C8("AnchorHold",
                         new Struct_80125D00_State("AnchorHold", (Begin)&Self::fn_80140318,
                                                   (Begin)&Self::fn_801407AC,
                                                   (Step)&Self::fn_80140968));
        def->fn_801258C8("Swinging",
                         new Struct_80125D00_State("Swinging", (Begin)&Self::fn_801411C4,
                                                   (Begin)&Self::fn_80141284,
                                                   (Step)&Self::fn_80141290));
        def->fn_801258C8("Freefall",
                         new Struct_80125D00_State("Freefall", (Begin)&Self::fn_80142A9C,
                                                   (Begin)&Self::fn_80142B38,
                                                   (Step)&Self::fn_80142BD8));
        def->fn_801258C8("Slingshot",
                         new Struct_80125D00_State("Slingshot", (Begin)&Self::fn_801439B4,
                                                   (Begin)&Self::fn_80143A48,
                                                   (Step)&Self::fn_80143AE8));
    } else {
        def->unk4++;
    }
    fn_80125D78(def);
}

// 0x8013C448
// Frees its share of the states (the last player's frees them)
Struct_8013B844::~Struct_8013B844() {
    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def = table->fn_80125CB8("IThink_FS_Player");
    if (--def->unk4 <= 0) {
        table->fn_80125BC0("IThink_FS_Player");
    }
}

// 0x8013C56C
// Makes the player's part for o from data
Struct_8002CE84* fn_8013C56C(Struct_80021F3C* o, Struct_800BEBE8_Data* data) {
    Struct_8013B844* part = (Struct_8013B844*)fn_800959F4(sizeof(Struct_8013B844), 0);
    new (part) Struct_8013B844;
    part->fn_vt10(o);
    part->fn_800BEBE8(data, true);
    part->Struct_8002CE84::unk24 = 0x10;
    fn_80143BBC(lbl_804E6770);
    return part;
}

// 0x8013C5FC
// Releases it
void Struct_8013B844::fn_vt0C() {
    this->~Struct_8013B844();
    fn_80095A24(this);
}

// 0x8013C640
// Steps it on by dt: the line's end is put where it is, the effects are kept where they should
// be and the state machine runs
void Struct_8013B844::fn_vt2C(float dt) {
    Struct_8013B6E4_Object* o = fn_object();
    unk5A4 += dt;
    unk5A8 += dt;
    unk594.unk0 += dt;
    fn_8013CF8C(fn_8013CD90()->fn_80144FC4(o->unk88));
    fn_8013D164();
    fn_8013D684();
    fn_8013DDC0();
    Struct_80125D00::fn_80125EE0(dt);
    fn_vt70(dt);
}

// 0x8013C708
// Switches it on: finds the line and the connection, tells the connection which player it is,
// turns the object round and makes the effects
bool Struct_8013B844::fn_vt14() {
    Struct_8013B6E4_Object* o = fn_object();
    Struct_800BE874::fn_vt14();
    unk574 = o->unk50->fn_8005E4E0(o->unk84);
    unk570 = o->unk50->fn_8005E4E0(o->unk80);
    fn_8013CD90()->fn_80144F84(o->unk88, o);
    RwMatrixTag m = lbl_804BFEA0;
    fn_identity(&m);
    float s = sin(3.1415927f);
    float c = cos(3.1415927f);
    m.at.x = s;
    m.right.x = c;
    m.at.z = c;
    m.right.z = -s;
    m.flags &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
    fn_8013D0C0();
    fn_8013D620();
    fn_8013DD5C();
    fn_8013E894();
    static_cast<Struct_800331EC*>(o->unk28)->fn_vt114(false);
    return true;
}

// 0x8013C8E0
void Struct_8013B844::fn_vt18() {
    Struct_800BE874::fn_vt18();
}

// 0x8013C900
// Names the animations it plays
void Struct_8013B844::fn_vt58() {
    unk3B8[0].unk14 = 2;
    unk3B8[0].unk28 = "Hang";
    unk3B8[1].unk14 = 2;
    unk3B8[1].unk28 = "Fall";
    unk3B8[2].unk14 = 2;
    unk3B8[2].unk28 = "SwingLeft";
    unk3B8[3].unk14 = 2;
    unk3B8[3].unk28 = "SwingRight";
    unk3B8[4].unk14 = 2;
    unk3B8[4].unk28 = "SwingIdleLeft";
    unk3B8[5].unk14 = 2;
    unk3B8[5].unk28 = "SwingIdleRight";
    unk3B8[6].unk14 = 8;
    unk3B8[6].unk28 = "ClimbingHoldGrab";
    unk3B8[6].unk1C = 0.1f;
    unk3B8[7].unk14 = 8;
    unk3B8[7].unk28 = "ClimbingHoldMiss";
    unk3B8[7].unk1C = 0.1f;
    unk3B8[8].unk14 = 2;
    unk3B8[8].unk28 = "ClimbingHoldHang";
}

// 0x8013CA34
// Goes to the state with that name, and tells the script
void Struct_8013B844::fn_vt0C(const Struct_8009A2A8& name, bool b, float delay) {
    Struct_80125D00::fn_vt0C(name, b, delay);
    fn_8013CAAC("On" + name, 0, 0, true);
}

// 0x8013CAAC
// Calls the function with that name in its object's script, giving it up to two objects
void Struct_8013B844::fn_8013CAAC(const Struct_8009A2A8& name, Struct_80021F3C* a,
                                  Struct_80021F3C* b, bool delay) {
    Struct_8004729C* script = fn_object()->unk24;
    if (gmCallScript::BeginObject(name.fn_80069074(), &script->unk18,
                                  script->fn_8004724C(), delay)) {
        if (a != 0) {
            gmCallScript::AddParamUser(a->fn_80022D64()->fn_8004724C());
        }
        if (b != 0) {
            gmCallScript::AddParamUser(b->fn_80022D64()->fn_8004724C());
        }
        gmCallScript::Thread()->m_user = (int)fn_object();
        gmCallScript::End();
    }
}

// 0x8013CD90
// The connection part (0 if its object's gone)
Struct_80143C28* Struct_8013B844::fn_8013CD90() {
    Struct_80021F3C* o = fn_objectOf(unk574);
    if (o == 0) {
        return 0;
    }
    return static_cast<Struct_80143C28*>(o->unk34);
}

// 0x8013CDDC
// The object for an anchor (0 the one it had, 1 the one it has, 2 the one it goes to)
Struct_80021F3C* Struct_8013B844::fn_8013CDDC(int i) {
    if (i == 0) {
        return fn_objectOf(unk578);
    } else if (i == 1) {
        return fn_objectOf(unk57C);
    } else if (i == 2) {
        return fn_objectOf(unk580);
    }
    return 0;
}

// 0x8013CEA4
// The part of that anchor's object
Struct_8013A62C* Struct_8013B844::fn_8013CEA4(int i) {
    Struct_80021F3C* o;
    if (i == 0) {
        o = fn_objectOf(unk578);
    } else if (i == 1) {
        o = fn_objectOf(unk57C);
    } else if (i == 2) {
        o = fn_objectOf(unk580);
    }
    if (o != 0) {
        return static_cast<Struct_8013A62C*>(o->unk34);
    }
    return 0;
}

// 0x8013CF78
// Whether it has an anchor it's holding
bool Struct_8013B844::fn_8013CF78() {
    return unk57C.unk0 != 0;
}

// 0x8013CF8C
// Puts the line's end at p, relative to where the player is
void Struct_8013B844::fn_8013CF8C(const Struct_80007C74& p) {
    Struct_8013B6E4_Object* o = fn_object();
    Struct_800331EC* c = static_cast<Struct_800331EC*>(o->unk28);
    fn_setOffset(c, p - Struct_80007C74(o->unk6C->unk10.pos));
}

// 0x8013CFFC
// Holds the anchor it was going to, and puts the other player on the line's other side
void Struct_8013B844::fn_8013CFFC() {
    const Struct_80026CAC& held = unk57C;
    if (held.unk0 != 0) {
        unk578 = held;
    }
    unk57C.unk0 = 0;
    unk580.unk0 = 0;
    unk5B4.unk0.unk0 = 0;
    unk5B8.unk0.unk0 = 0;
    unk5B0 = false;
    Struct_8013B844* other = fn_other();
    other->unk5B4.unk0.unk0 = 0;
    other->unk5B8.unk0.unk0 = 0;
    other->unk5B0 = false;
}

// 0x8013D0B0
void Struct_8013B844::fn_8013D0B0(bool b) {
    unk60A = b;
}

// 0x8013D0B8
bool Struct_8013B844::fn_8013D0B8() {
    return unk612;
}

// 0x8013D0C0
// Makes the effect objects for the player's glow and the line's end
void Struct_8013B844::fn_8013D0C0() {
    Struct_8013B6E4_Object* o = fn_object();
    unk584 = o->unk50->fn_vt48(o->unk8C, 0, o->unk60[0]->unk2C->unk8, true);
    unk588 = o->unk50->fn_vt48(o->unk9C, 0, o->unk60[0]->unk2C->unk8, true);
}

// Whether the pad's button is held, and whether it was pressed this frame
static inline bool fn_held(Struct_80029550* pad, int button) {
    return (pad->unk18 & (1 << (pad->unkC != 0 ? pad->unkC[button] : button))) != 0;
}
static inline bool fn_pressed(Struct_80029550* pad, unsigned char button) {
    unsigned char mapped = pad->unkC != 0 ? pad->unkC[button] : button;
    int bit = 1 << mapped;
    return (pad->unk18 & bit) && !(pad->unk14 & bit);
}

// Turns the x axis of m (and its z) about the y axis, and its x and y about the z
static inline void fn_scaleAxes(RwMatrixTag& m, float x, float y, float z) {
    m.right.x *= x;
    m.right.y *= x;
    m.right.z *= x;
    m.up.x *= y;
    m.up.y *= y;
    m.up.z *= y;
    m.at.x *= z;
    m.at.y *= z;
    m.at.z *= z;
}

// The part of the anchor a handle is for (0 if the object's gone)
static inline Struct_8013A62C* fn_anchorOf(const Struct_80026CAC& h) {
    return static_cast<Struct_8013A62C*>(Struct_8013B844::fn_partOf(h));
}

// The same, looked up the way the connection is
static inline Struct_8013A62C* fn_anchorAt(const Struct_80026CAC& h) {
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0) {
        return static_cast<Struct_8013A62C*>(o->unk34);
    }
    return 0;
}

// Turns m about its own y axis by a
static inline void fn_swingY(RwMatrixTag& m, float a) {
    float s = sinf(a);
    float c = cosf(a);
    float x = m.right.x;
    m.right.x = m.right.x * c + m.at.x * -s;
    m.at.x = x * s + m.at.x * c;
    float y = m.right.y;
    m.right.y = m.right.y * c + m.at.y * -s;
    m.at.y = y * s + m.at.y * c;
    float z = m.right.z;
    m.right.z = m.right.z * c + m.at.z * -s;
    m.at.z = z * s + m.at.z * c;
}

// How far round the line has swung
static inline float fn_swingOf(const Struct_80143C28* conn) {
    return conn->unkB4;
}

// The way the pair is going
static inline Struct_80007C74 fn_wayOf(Struct_80143C28* conn) {
    return conn->unk98;
}

// How fast it's going. The helper was inlined everywhere, its name is ours
static float fn_speedOf(Struct_80143C28* conn) {
    return sqrtf(fn_wayOf(conn).fn_lengthSq());
}

// 0x8013D164
// Keeps the glow of the line where the player is: while it's swinging it's seen at the player's
// side, turned to follow the line, and tinted by how fast it's going
void Struct_8013B844::fn_8013D164() {
    Struct_8013B6E4_Object* o = fn_object();
    Struct_80021F3C* glow = fn_objectOf(unk584);
    Struct_80021F3C* end = fn_objectOf(unk588);
    if (fn_8012586C(fn_currentState(this), "Swinging")) {
        Struct_80143C28* conn = fn_connection();
        RwMatrixTag m;
        fn_identity(&m);
        if (conn->unkA4 > 0.0f) {
            fn_swingY(m, 3.1415927f);
            fn_turnZ(m, -fn_swingOf(conn));
        } else {
            fn_turnZ(m, fn_swingOf(conn));
        }
        Struct_80007C74 p = conn->fn_80144FC4(conn->fn_80145238(o));
        m.pos.x = p.x;
        m.pos.y = p.y;
        m.pos.z = p.z;
        if (!conn->unkC1 || (conn->unkC1 && conn->unkC4 < 0.5f)) {
            static_cast<Struct_80044C10*>(end->unk38)->fn_800454D4(false);
            unsigned char rgba[4];
            rgba[0] = o->unk90;
            rgba[1] = o->unk94;
            rgba[2] = o->unk98;
            rgba[3] = (unsigned char)(255.0f * fn_clamp(fabsf(conn->unkA4) / 6.0f, 0.0f, 1.0f));
            glow->unk38->fn_80023FD4(true);
            glow->unk38->fn_vt4C(true, rgba);
            m.flags &= ~0x20000;
            RwFrameTransform(glow->unk6C, &m, 0);
            return;
        }
        glow->unk38->fn_80023FD4(false);
        static_cast<Struct_80044C10*>(end->unk38)->fn_800454D4(true);
        m.flags &= ~0x20000;
        RwFrameTransform(end->unk6C, &m, 0);
        return;
    }
    glow->unk38->fn_80023FD4(false);
    static_cast<Struct_80044C10*>(end->unk38)->fn_800454D4(false);
}

// 0x8013D620
// Makes the effect object for the line's far end
void Struct_8013B844::fn_8013D620() {
    Struct_8013B6E4_Object* o = fn_object();
    unk58C = o->unk50->fn_vt48(o->unkB8, 0, o->unk60[0]->unk2C->unk8, true);
}

// Its angle, from straight down
static inline float fn_angleOf(const Struct_80007C74& way) {
    return atan2(way.x, -way.y);
}

// 0x8013D684
// While it's in the air (falling or slung) the trail effect is put at its place, turned the way
// it's going, stretched by how fast it goes and tinted by it
void Struct_8013B844::fn_8013D684() {
    Struct_8013B6E4_Object* o = fn_object();
    Struct_80021F3C* trail = fn_objectOf(unk58C);
    if (fn_8012586C(fn_currentState(this), "Freefall") ||
        fn_8012586C(fn_currentState(this), "Slingshot")) {
        Struct_80143C28* conn = fn_connection();
        RwMatrixTag m;
        fn_identity(&m);
        float angle = 1.5707964f - fn_angleOf(fn_wayOf(conn));
        fn_swingY(m, 3.1415927f);
        fn_turnZ(m, angle);
        const RwMatrixTag* ltm = RwFrameGetLTM(fn_object()->unk6C);
        Struct_80007C74 at(ltm->pos);
        m.pos.x = at.x;
        m.pos.y = at.y;
        m.pos.z = at.z;
        float s = fn_clamp(fn_speedOf(conn) / 30.0f, 0.0f, 1.0f);
        float stretch = fn_clamp(2.5f * s + 0.1f, 0.1f, 2.5f);
        fn_scaleAxes(m, stretch, 1.0f, 1.0f);
        unsigned char rgba[4];
        rgba[0] = o->unk90;
        rgba[1] = o->unk94;
        rgba[2] = o->unk98;
        rgba[3] = (unsigned char)(255.0f * fn_clamp(fn_speedOf(conn) / 16.0f, 0.0f, 1.0f));
        trail->unk38->fn_80023FD4(true);
        trail->unk38->fn_vt4C(true, rgba);
        m.flags &= ~0x20000;
        RwFrameTransform(trail->unk6C, &m, 0);
    } else {
        trail->unk38->fn_80023FD4(false);
    }
}

// 0x8013DD5C
// Makes the effect object for the line's glow
void Struct_8013B844::fn_8013DD5C() {
    Struct_8013B6E4_Object* o = fn_object();
    unk590 = o->unk50->fn_vt48(o->unkB4, 0, o->unk60[0]->unk2C->unk8, true);
}

// 0x8013DDC0
// The marker effect is put where the player is while it's inside the box the connection keeps, and
// hidden when it isn't
void Struct_8013B844::fn_8013DDC0() {
    Struct_8013B6E4_Object* const o = fn_object();
    Struct_80021F3C* self = o;  // (the original keeps a second copy of the pointer)
    Struct_80021F3C* const marker = fn_objectOf(unk590);
    Struct_80143C28* conn = static_cast<Struct_80143C28*>(fn_partOf(unk574));
    const RwMatrixTag* ltm = RwFrameGetLTM(o->unk6C);
    Struct_80007C74 at(ltm->pos);
    Struct_80007C74 topLeft = conn->fn_801461F8();
    Struct_80007C74 bottomRight = conn->fn_80146214();
    if (at.x > topLeft.x && at.x < bottomRight.x && at.y > bottomRight.y && at.y < topLeft.y) {
        marker->unk38->fn_80023FD4(true);
        RwMatrixTag m;
        fn_identity(&m);
        Struct_80007C74 p = conn->fn_80144FC4(conn->fn_80145238(self));
        m.pos.x = p.x;
        m.pos.y = p.y;
        m.pos.z = p.z;
        m.flags &= ~0x20000;
        RwFrameTransform(marker->unk6C, &m, 0);
        return;
    }
    marker->unk38->fn_80023FD4(false);
}

// 0x8013DFC8
// Finds the anchor the player goes to next. When the computer plays both, one of them picks an
// anchor for the pair to end up at, and they take the way there an anchor at a time; with a pad's
// player it goes on in the direction it came from
Struct_80026CAC Struct_8013B844::fn_8013DFC8() {
    Struct_8013B6E4_Object* o = fn_object();
    Struct_8013B844* other = fn_other();
    Struct_8013A62C* held = fn_anchorAt(other->unk57C);
    Struct_80138D74* line = fn_line();
    if (!fn_other()->fn_vt48()) {
        Struct_80062440_node path;
        path.unk8 = held->fn_8013B258();
        if (fn_8013E88C() || other->fn_8013E88C()) {
            if (fn_8013E88C()) {
                path.unkC = static_cast<Struct_8013A62C*>(fn_partOf(unk5B8.unk0))->fn_8013B258();
            } else if (other->fn_8013E88C()) {
                path.unkC = static_cast<Struct_8013A62C*>(fn_partOf(other->unk5B8.unk0))->fn_8013B258();
            }
            o->unk50->unk5C->fn_80062FC4(&path, true);
            if (path.unk10->unk4 >= 2) {
                Struct_80026CAC next = line->fn_80139DFC(path.unk10->unk0[1]);
                o->unk50->unk5C->fn_8006307C(&path);
                return next;
            }
            other->unk5B0 = false;
        }
        Struct_80026CAC goal = fn_8013E61C();
        if (goal.unk0 == 0) {
            return Struct_80026CAC();
        }
        unk5B8.unk0 = Struct_80026CAC(goal);
        unk5B0 = true;
        path.unkC = static_cast<Struct_8013A62C*>(fn_objectOf(goal)->unk34)
                         ->fn_8013B258();
        o->unk50->unk5C->fn_80062FC4(&path, true);
        if (path.unk10->unk4 < 2) {
            o->unk50->unk5C->fn_8006307C(&path);
            return Struct_80026CAC();
        }
        Struct_80026CAC next = line->fn_80139DFC(path.unk10->unk0[1]);
        o->unk50->unk5C->fn_8006307C(&path);
        return next;
    }
    Struct_80007C74 at = held->fn_8013B1EC();
    Struct_80007C74 way;
    Struct_8013A62C* last = fn_anchorOf(unk578);
    if (last != 0 && last != held) {
        way = at - last->fn_8013B1EC();
        fn_normalize(&way);
    } else {
        way = Struct_80007C74(0.0f, 1.0f, 0.0f);
    }
    return line->fn_80139244(held->fn_object(), at, way, true, false,
                                fn_connection()->fn_801461F0());
}

// 0x8013E61C
// Looks along the line for an anchor to go to, from where the other player holds on
Struct_80026CAC Struct_8013B844::fn_8013E61C() {
    Struct_8013A62C* held = fn_anchorOf(fn_other()->unk57C);
    Struct_80138D74* line = fn_line();
    Struct_80026CAC around[8];
    line->fn_80139718(held->fn_object(), around, static_cast<Struct_80143C28*>(fn_partOf(unk574))->fn_801461F0());
    if (around[3].unk0 != 0) {
        return around[3];
    }
    if (around[7].unk0 != 0) {
        return around[7];
    }
    if (around[2].unk0 != 0) {
        return around[2];
    }
    if (around[0].unk0 != 0) {
        return around[0];
    }
    float pick = fn_randRange(0.0f, 0.05f);
    Struct_80026CAC found = line->fn_80138F34(held->fn_object(), held->fn_8013B1EC(), true,
                                                 false, pick, 0.0f);
    return found;
}

// 0x8013E88C
bool Struct_8013B844::fn_8013E88C() {
    return unk5B0;
}

// 0x8013E894
// Makes the effect object for the line's far glow
void Struct_8013B844::fn_8013E894() {
    Struct_8013B6E4_Object* o = fn_object();
    unk5CC = o->unk50->fn_vt48(o->unkB0, 0, o->unk60[0]->unk2C->unk8, true);
}

// Moves o to at (it stays turned the way it is)
static inline void fn_moveTo(Struct_80021F3C* o, const Struct_80007C74& at) {
    RwMatrixTag m = o->fn_matrix();
    m.pos.x = at.x;
    m.pos.y = at.y;
    m.pos.z = at.z;
    m.flags &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
}

// Shows the marker at the anchor
static inline void fn_mark(Struct_80021F3C* marker, Struct_80021F3C* anchor) {
    fn_moveTo(marker, Struct_80007C74(anchor->unk6C->unk10.pos));
    marker->unk38->fn_80023FD4(true);
}

// Whether h is for another object than o
static inline bool fn_isOther(const Struct_80026CAC& h, const Struct_80026CAC& o) {
    return h.unk0 != o.unk0;
}

// 0x8013E8F8
// Looks for the anchor to aim at from the stick's direction aim (the other player's current anchor
// is looked at first): when one's picked it's marked on the other player and the marker is put on
// it, and it's chosen once it's stayed picked long enough
void Struct_8013B844::fn_8013E8F8(const Struct_8009D394& aim, float dt) {
    Struct_80143C28* conn = fn_connection();
    Struct_8013B844* other = fn_other();
    if (conn->fn_80146198(&aim.unk0)) {
        Struct_80007C74 way(aim.unk0, aim.unk4, 0.0f);
        fn_normalize(&way);
        Struct_80138D74* line = fn_line();
        Struct_80021F3C* held = fn_getObject(unk57C);
        Struct_8013A62C* heldPart = fn_anchorOf(unk57C);
        const Struct_80026CAC picked = line->fn_80139244(held, heldPart->fn_8013B1EC(), way, false, false,
                                                   conn->fn_801461F0());
        if (picked.unk0 != 0) {
            unk5C4 += dt;
            if (other->unk57C.unk0 != 0) {
                unk5C0 = false;
                if (fn_isOther(picked, fn_objectOf(other->unk57C)) &&
                    picked.unk0 != unk5C8.unk0) {
                    unk5C4 = 0.0f;
                    unk5C8 = picked;
                    fn_mark(fn_objectOf(other->unk5CC), fn_objectOf(picked));
                }
                if (unk5C8.unk0 != 0 && unk5C4 > 0.5f) {
                    if (fn_isOther(unk5C8, fn_objectOf(other->unk57C))) {
                        other->fn_goTo(Struct_80026CAC(unk5C8));
                        other->fn_letGo();
                        unk5C4 = 0.0f;
                        unk5C8.unk0 = 0;
                        unk5C0 = true;
                    }
                }
            } else if (fn_8012586C(fn_currentState(other), "Swinging") && unk5C0 &&
                       other->unk5B4.unk0.unk0 != picked.unk0 && unk5C4 > 0.2f) {
                fn_mark(fn_objectOf(other->unk5CC), fn_objectOf(picked));
                other->fn_goTo(Struct_80026CAC(picked));
            }
        }
    } else {
        unk5C4 = 0.0f;
        unk5C8.unk0 = 0;
        if (other->unk57C.unk0 != 0) {
            Struct_80021F3C* marker = fn_objectOf(other->unk5CC);
            marker->unk38->fn_80023FD4(false);
        }
    }
}

// How fast the line swings
static inline float fn_swingSpeedOf(const Struct_80143C28* conn) {
    return conn->unkA4;
}

// The angle between a and b (of length 1)
static inline float fn_angleBetween(const Struct_80007C74& a, const Struct_80007C74& b) {
    return acos(fn_dot(a, b));
}

// The way from b to a (the original works out z first)
static inline void fn_between(Struct_80007C74& d, const Struct_80007C74& a, const Struct_80007C74& b) {
    d.z = a.z - b.z;
    d.y = a.y - b.y;
    d.x = a.x - b.x;
}

// 0x8013F0C8
// Whether the other player has just let go and this one should drop its hold: it watches the stick
// (and how the line swings) and when it's been pushed against the swing it throws itself off
bool Struct_8013B844::fn_8013F0C8(float dt) {
    if (fn_8012586C(fn_lastState(this), "AnchorRespawn") ||
        fn_8012586C(fn_lastState(this), "HangNoAction")) {
        return false;
    }
    Struct_80143C28* conn = fn_connection();
    Struct_8013B844* other = fn_other();
    float swing = fn_swingSpeedOf(conn);
    const Struct_80026CAC* goal = 0;
    if (unk5B0) {
        goal = &unk5B8.unk0;
    } else if (other->unk5B0) {
        goal = &other->unk5B8.unk0;
    }
    if (goal != 0 && fn_isSet(*goal)) {
        Struct_80007C74 way;
        fn_between(way, static_cast<Struct_8013A62C*>(fn_partOf(*goal))->fn_8013B1EC(),
                   fn_handNow());
        if (!unk5D4) {
            if (sqrtf(way.fn_lengthSq()) > 6.0f && way.y > -1.0f && conn->fn_801463C0()) {
                unk5D0 += dt;
                if (unk5D0 > 0.2f) {
                    float chance = fn_800BF968(0, true, unk150);
                    if (fn_randRange(0.0f, 1.0f) < chance) {
                        unk5D8 = way;
                        unk5D4 = true;
                    }
                    unk5D0 = 0.0f;
                }
            }
        } else {
            Struct_80007C74 throwWay(unk5D8);
            float len = fn_normalize(&throwWay);
            float angle = fn_angleBetween(throwWay, conn->fn_80146000());
            float limit = fn_clamp(0.25f * len, 0.0f, 5.0f);
            if (angle > 0.3f && angle < 0.5f &&
                ((throwWay.x > 0.0f && swing > limit) || (throwWay.x < 0.0f && swing < -limit))) {
                unk5D4 = false;
                conn->fn_801463B0();
                return true;
            }
        }
    }
    return false;
}

// 0x8013F820
void Struct_8013B844::fn_8013F820() {
}

// 0x8013F824
void Struct_8013B844::fn_8013F824(float dt) {
}

// 0x8013F828
void Struct_8013B844::fn_8013F828() {
}

// 0x8013F82C
// HangNoAction: the hanging animation plays
void Struct_8013B844::fn_8013F82C(float dt) {
    unk68.fn_8001CE00(fn_object()->unk30);
    unk3B8[0].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x8013F874
// AnchorRespawn: starts
void Struct_8013B844::fn_8013F874() {
    unk608 = false;
    unk5F8 = false;
}

// 0x8013F884
// AnchorRespawn: waits for the button to be held for a while (or for the pad's player to take
// hold), then climbs onto the anchor and lands in the hold
void Struct_8013B844::fn_8013F884(float dt) {
    Struct_8013B6E4_Object* o = fn_object();
    if (!unk608) {
        unk5FC.unk0 += dt;
        if (!unk5F8) {
            if (fn_vt48()) {
                Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
                if (pad != 0 && !unk60A) {
                    if (fn_held(pad, 0x20)) {
                        unk5FC.fn_start(
                            static_cast<Struct_80143C28_Object*>(fn_objectOf(unk574))->unk88);
                        unk5F8 = true;
                    }
                }
            } else if (!unk60A) {
                unk5FC.fn_start(static_cast<Struct_80143C28_Object*>(fn_objectOf(unk574))->unk88);
                unk5F8 = true;
            }
        } else if (unk5F8) {
            if (fn_vt48()) {
                Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
                if (pad != 0 && !unk60A) {
                    if (!fn_held(pad, 0x20)) {
                        unk5F8 = false;
                    }
                }
            }
            if (unk5FC.fn_done()) {
                unk608 = true;
            }
        }
        unk68.fn_8001CE00(o->unk30);
        unk3B8[0].unkC = 1.0f;
        unk68.fn_8001CE54();
        return;
    }
    unk68.fn_8001CE00(o->unk30);
    unk3B8[6].unkC = 1.0f;
    unk68.fn_8001CE54();
    if (fn_phaseOf(unk3B8[6]) > 0.95f) {
        unk580 = fn_objectOf(fn_line()->fn_80138F34(Struct_80026CAC(), fn_handNow(), false,
                                                    false, 0.0f, 0.0f));
        fn_vt0C("AnchorHold", true, 0.0f);
    }
}

// 0x8013FD2C
// AnchorHoldWaiting: lets the connection know
void Struct_8013B844::fn_8013FD2C() {
    Struct_8013B6E4_Object* o = fn_object();
    fn_connection()->fn_80145C4C(o);
}

// 0x8013FD94
// AnchorHoldWaiting: waits until the connection says it's time, or goes to the hold
void Struct_8013B844::fn_8013FD94(float dt) {
    Struct_8013B6E4_Object* o = fn_object();
    Struct_80143C28* conn = fn_connection();
    if (conn->fn_80145D24()) {
        if (!fn_vt48() && !fn_other()->fn_vt48() && fn_thinks()) {
            fn_vt0C("AnchorHoldContemplatingNextTarget", true, 0.0f);
            return;
        }
        fn_vt0C("AnchorHold", true, 0.0f);
        return;
    }
    unk68.fn_8001CE00(o->unk30);
    unk3B8[8].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x8014003C
// AnchorHoldContemplatingNextTarget: picks how long to think, and takes the anchor it's going to
void Struct_8013B844::fn_8014003C() {
    Struct_8013B6E4_Object* o = fn_object();
    if (unk580.unk0 != 0) {
        fn_take();
    }
    unk5EC.fn_start(fn_randRange(o->unkA8, o->unkAC));
}

// 0x8014017C
// AnchorHoldContemplatingNextTarget: once it's thought long enough it goes to the hold, and the
// other player lets go; the hold animation plays
void Struct_8013B844::fn_8014017C(float dt) {
    Struct_8013B6E4_Object* o = fn_object();
    unk5EC.unk0 += dt;
    if (unk5EC.fn_done()) {
        fn_vt0C("AnchorHold", true, 0.0f);
        fn_other()->fn_letGo();
    }
    unk68.fn_8001CE00(o->unk30);
    unk3B8[8].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x80140318
// AnchorHold: takes the anchor it was going to (the connection is told), and when the other player
// isn't steered by a pad starts waiting, or gives its own pad time
void Struct_8013B844::fn_80140318() {
    if (unk580.unk0 != 0) {
        fn_take();
    }
    if (!fn_other()->fn_vt48()) {
        if (!fn_vt48()) {
            unk5D0 = 0.0f;
            unk5D4 = false;
            unk5D8 = lbl_804C0F60;
        } else {
            unk5C0 = false;
            unk5C4 = 0.0f;
            unk5C8.unk0 = 0;
        }
    }
    if (fn_other()->unk57C.unk0 != 0) {
        unk5BC = fn_objectOf(fn_other()->unk57C);
    }
    if (unk612) {
        if (fn_other()->unk57C.unk0 != 0 || fn_other()->unk580.unk0 != 0) {
            fn_other()->fn_letGo();
        }
    }
    unk5A0 = 0.0f;
}

// 0x801407AC
// AnchorHold: plays the let go effect, and hides the other player's marker
void Struct_8013B844::fn_801407AC() {
    Struct_8013B6E4_Object* o = fn_object();
    unk5BC.unk0 = 0;
    o->fn_80022EF4()->fn_80047F68(unk40 + "let_go", false, 0.0f);
    if (fn_vt48()) {
        if (!fn_other()->fn_vt48()) {
            Struct_80021F3C* marker = fn_objectOf(fn_other()->unk5CC);
            marker->unk38->fn_80023FD4(false);
        }
    }
}

// 0x80140968
// AnchorHold: the player on its pad can let go (by letting go of the button) or aim for the next
// anchor with the stick; the other one lets go by itself when it's time. The connection takes the
// hold over when it has to.
void Struct_8013B844::fn_80140968(float dt) {
    Struct_8013B6E4_Object* o = fn_object();
    Struct_80029550* pad = fn_vt48() ? lbl_804E675C->fn_vt0C(unk148, 4) : 0;
    unk5A0 += dt;
    if (unk612 && fn_other()->unk57C.unk0 == 0) {
        if (!fn_connection()->fn_80146230()) {
            fn_connection()->fn_80146238(fn_connection()->fn_80145238(o));
            static_cast<Struct_8013A62C*>(fn_partOf(unk57C))->fn_8013B260();
        } else if (static_cast<Struct_8013A62C*>(fn_partOf(unk57C))->fn_8013B2C8() &&
                   fn_connection()->fn_8014638C()) {
            static_cast<Struct_8013A62C*>(fn_partOf(unk57C))->fn_8013B398();
            fn_letGo();
        }
    }
    if (fn_vt48()) {
        if (pad != 0 && !unk60A) {
            if (!fn_held(pad, 0x20)) {
                fn_letGo();
                return;
            }
            if (!fn_other()->fn_vt48()) {
                Struct_8009D394 aim;
                aim.unk0 = pad->fn_80029FFC(0) / 127.0f;
                aim.unk4 = -(float)pad->fn_80029FFC(1) / 127.0f;
                fn_8013E8F8(aim, dt);
            }
        }
    } else if (!unk60A) {
        Struct_8013B844* other = fn_other();
        if (other->unk57C.unk0 == 0) {
            unk5BC.unk0 = 0;
        }
        if (!fn_other()->fn_vt48() && fn_8013F0C8(dt)) {
            fn_letGo();
            return;
        }
        if (fn_80125898(fn_currentState(other), "AnchorHoldContemplatingNextTarget") &&
            other->unk57C.unk0 != 0) {
            Struct_80026CAC current(fn_objectOf(other->unk57C));
            if (unk5BC.unk0 != current.unk0) {
                fn_letGo();
                return;
            }
        }
    }
    unk68.fn_8001CE00(o->unk30);
    unk3B8[8].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x801411C4
// Swinging: picks the anchor to go to if it hasn't got one
void Struct_8013B844::fn_801411C4() {
    unk5AC = 0;
    if (!fn_vt48()) {
        if (!fn_isSet(unk5B4.unk0)) {
            unk5B4.unk0 = fn_8013DFC8();
        }
    }
    unk5E4 = 0.0f;
}

// 0x80141284
void Struct_8013B844::fn_80141284() {
    unk5B4.unk0.unk0 = 0;
}

// Whether the other player is played by a person
static inline bool fn_otherPlays(Struct_8013B844* p) {
    return p->fn_other()->fn_vt48();
}

// 0x80141290
// Swinging: steered by the stick (or by itself), it swings towards the anchor it's picked and lets
// go to slingshot there, or misses and falls
void Struct_8013B844::fn_80141290(float dt) {
    Struct_8013B6E4_Object* const o = fn_object();
    Struct_80143C28* conn = static_cast<Struct_80143C28*>(fn_partOf(unk574));
    Struct_8013B844* other = fn_other();
    Struct_80029550* pad = fn_vt48() ? lbl_804E675C->fn_vt0C(unk148, 4) : 0;
    Struct_8009D394 stick = lbl_804E68F0;
    if (!unk60A) {
        if (fn_vt48()) {
            if (pad != 0) {
                stick.unk0 = pad->fn_80029FFC(0) / 127.0f;
                stick.unk4 = pad->fn_80029FFC(1) / 127.0f;
                if (0.0f != stick.unk0 || 0.0f != stick.unk4) {
                    conn->fn_80145314(&stick.unk0);
                }
                // The other two buttons make the computer's player let go
                if (!fn_otherPlays(this) && fn_8012586C(fn_currentState(other), "AnchorHold") &&
                    (fn_pressed(pad, 0x21) || fn_pressed(pad, 0x22))) {
                    fn_other()->fn_letGo();
                    return;
                }
            }
        } else if (fn_isSet(unk5B4.unk0)) {
            float angle = conn->unkB4;
            unk5E4 += dt;
            // How it swings: 0 the way the line goes, 1 at random, 2 to the left
            int kind = 0;
            if (!fn_otherPlays(this) && unk5E4 < 4.0f && !unk5D4) {
                if (conn->unkB0) {
                    if ((float)(fn_randRange(0.0f, 1.0f) < fn_800BF968(1, true, unk150))) {
                        unk5E8 = 0;
                    } else {
                        switch (rand() % 2) {
                        case 0:
                            unk5E8 = 1;
                            break;
                        case 1:
                            unk5E8 = 2;
                            break;
                        }
                    }
                }
                kind = unk5E8;
            }
            if (kind == 0) {
                // It stops pushing while the other player waits for it to come back
                bool rest = false;
                if (other->unk5D4 && conn->unkB1 &&
                    ((other->unk5D8.x > 0.0f && conn->unkA4 < 0.0f) ||
                     (other->unk5D8.x < 0.0f && conn->unkA4 > 0.0f))) {
                    rest = true;
                }
                if (angle > -0.3f && angle < 0.3f) {
                    if (conn->unkA4 < 0.0f) {
                        stick.unk0 = rest ? 0.0f : -1.0f;
                    } else if (conn->unkA4 > 0.0f) {
                        stick.unk0 = rest ? 0.0f : 1.0f;
                    }
                } else {
                    if (conn->unkA4 < -0.1f) {
                        stick.unk0 = rest ? 0.0f : -1.0f;
                    } else if (conn->unkA4 > 0.1f) {
                        stick.unk0 = rest ? 0.0f : 1.0f;
                    }
                }
            } else if (kind == 1) {
                if (conn->unkA4 < 0.0f) {
                    stick.unk0 = fn_randRange(0.0f, 1.0f);
                } else if (conn->unkA4 > 0.0f) {
                    stick.unk0 = fn_randRange(0.0f, 0.5f);
                }
            } else if (kind == 2) {
                if (conn->unkA4 < 0.0f) {
                    stick.unk0 = -1.0f;
                } else if (conn->unkA4 > 0.0f) {
                    stick.unk0 = -1.0f;
                }
            }
            if (0.0f != stick.unk0 || 0.0f != stick.unk4) {
                conn->fn_80145314(&stick.unk0);
            }
        }
    }
    // The sounds of a swing, once each until it turns
    if (conn->unkB0 || conn->unkB1) {
        unk610 = false;
        unk611 = false;
    }
    if ((stick.unk0 < 0.0f && conn->unkA4 < 0.0f) || (stick.unk0 > 0.0f && conn->unkA4 > 0.0f)) {
        if (!unk610) {
            if (conn->unkB4 < -1.5707964f && conn->unkB8 > 1.5707964f) {
                fn_effects(o)->fn_80047F68(unk40 + "swing", false, 0.0f);
                unk610 = true;
            }
            if (conn->unkB4 > 1.5707964f && conn->unkB8 < -1.5707964f) {
                fn_effects(o)->fn_80047F68(unk40 + "swing", false, 0.0f);
                unk610 = true;
            }
        }
        if (!unk611) {
            if (conn->unkB4 < 0.0f && conn->unkB4 > -1.5707964f && conn->unkB8 >= 0.0f &&
                conn->unkB8 < 1.5707964f) {
                fn_effects(o)->fn_80047F68(unk40 + "left", false, 0.0f);
                unk611 = true;
            }
            if (conn->unkB4 >= 0.0f && conn->unkB4 < 1.5707964f && conn->unkB8 < 0.0f &&
                conn->unkB8 > -1.5707964f) {
                fn_effects(o)->fn_80047F68(unk40 + "left", false, 0.0f);
                unk611 = true;
            }
        }
    }
    if (unk5AC == 0) {
        if (fn_vt48()) {
            if (pad != 0 && fn_pressed(pad, 0x20) &&
                (unk594.fn_done() ||
                 (!unk594.fn_done() &&
                  !fn_line()->fn_80139C40(unk578, fn_hand(), fn_lineObject()->unkEC)))) {
                unk5AC = 1;
            }
        } else if (fn_otherPlays(this) || (!fn_otherPlays(this) && !other->unk5D4)) {
            if (fn_isSet(unk5B4.unk0) && fn_linedUp() &&
                (unk594.fn_done() ||
                 (!unk594.fn_done() &&
                  !fn_line()->fn_80139C40(unk578, fn_hand(), fn_lineObject()->unkEC)))) {
                unk5AC = 1;
            }
        }
        // The animation: a pull on the line while it's pushed near the bottom, or the lean of the
        // swing
        float speed = conn->unkA4;
        float angle = conn->unkB4;
        float swing = conn->unkBC;
        unk68.fn_8001CE00(o->unk30);
        if (unk609 && conn->unkB0) {
            unk609 = false;
        }
        // How far from the bottom it can push
        float side = 2.042035f;
        bool pullLeft = stick.unk0 < -0.001f && speed < -0.05f && (angle > -side && angle < side);
        bool leanLeft = speed < -0.05f && (angle < -side || angle > side);
        bool pullRight = stick.unk0 > 0.001f && speed > 0.05f && (angle > -side && angle < side);
        bool leanRight = speed > 0.05f && (angle < -side || angle > side);
        if (pullLeft) {
            unk3B8[2].unkC = 1.0f;
            unk609 = true;
        }
        if (leanLeft && unk609) {
            float f = fn_clamp(fabsf(speed) / 2.0f, 0.0f, 1.0f);
            unk3B8[4].unkC = f;
            unk3B8[0].unkC = 1.0f - f;
        }
        if (pullRight) {
            unk3B8[3].unkC = 1.0f;
            unk609 = true;
        }
        if (leanRight && unk609) {
            float f = fn_clamp(fabsf(speed) / 2.0f, 0.0f, 1.0f);
            unk3B8[5].unkC = f;
            unk3B8[0].unkC = 1.0f - f;
        }
        if (unk609 && !pullLeft && !leanLeft && !pullRight && !leanRight) {
            if (speed < 0.0f) {
                unk3B8[2].unkC = 1.0f;
            } else {
                unk3B8[3].unkC = 1.0f;
            }
        }
        if (!unk609) {
            // It hangs still near the bottom
            float still = 0.15f * 3.1415927f;
            if (swing > -still && swing < still && angle > -still && angle < still) {
                unk3B8[0].unkC = 1.0f;
            } else {
                float f = fn_clamp(fabsf(speed) / 5.0f, 0.0f, 1.0f);
                if (speed > 0.0f) {
                    unk3B8[4].unkC = f;
                    unk3B8[0].unkC = 1.0f - f;
                } else {
                    unk3B8[5].unkC = f;
                    unk3B8[0].unkC = 1.0f - f;
                }
            }
        }
        unk68.fn_8001CE54();
    } else if (unk5AC == 1) {
        Struct_80021F3C* const anchor = fn_objectOf(fn_line()->fn_80138F34(
            Struct_80026CAC(), fn_handNow(), false, true, 0.0f, fn_lineObject()->unkEC));
        if (anchor != 0) {
            if (!fn_vt48() && !fn_otherPlays(this)) {
                // The computer's only takes the one it was going to
                if (fn_isSet(unk5B4.unk0) && fn_objectOf(unk5B4.unk0) == anchor) {
                    unk580 = anchor;
                    fn_vt0C("AnchorHoldWaiting", true, 0.0f);
                    return;
                }
            } else {
                unk580 = anchor;
                fn_vt0C("AnchorHoldWaiting", true, 0.0f);
                return;
            }
        }
        unk68.fn_8001CE00(o->unk30);
        unk3B8[6].unkC = 1.0f;
        unk68.fn_8001CE54();
        if (fn_phaseOf(unk3B8[6]) > 0.95f) {
            unk5AC = 2;
            fn_effects(o)->fn_80047F68(unk40 + "miss_peg", false, 0.0f);
        }
    } else if (unk5AC == 2) {
        fn_recover(o);
    }
}

// 0x80142A9C
// Freefall: starts the falling animation's toon effect
void Struct_8013B844::fn_80142A9C() {
    Struct_8013B6E4_Object* o = fn_object();
    unk5AC = 0;
    unk60C = fn_effects(o)->fn_80047F68(unk40 + "fall_loop", false, 0.0f);
    Struct_800477D4* sound = unk60C;
    if (sound != 0) {
        sound->fn_whenDone(fn_80047788, &unk60C);
    }
}

// 0x80142B38
// Freefall: stops the effect and gives the connection its count back
void Struct_8013B844::fn_80142B38() {
    Struct_80143C28* conn = fn_connection();
    conn->unkDC = 0;
    Struct_800477D4* sound = unk60C;
    if (sound != 0) {
        sound->fn_whenDone(0, 0);
        unk60C->fn_80047AB4(0.25f, false);
        unk60C = 0;
    }
}

// Where p's hand is
static inline Struct_80007C74 fn_handOf(const Struct_8013B844* p) {
    return p->fn_hand();
}

// 0x80142BD8
// Freefall: the player falls, tries to catch the anchors that go by and lands in the hold, or the
// connection respawns it
void Struct_8013B844::fn_80142BD8(float dt) {
    Struct_8013B6E4_Object* o = fn_object();
    Struct_80029550* pad = fn_vt48() ? lbl_804E675C->fn_vt0C(unk148, 4) : 0;
    if (unk5AC == 0) {
        if (fn_vt48()) {
            if (pad != 0 && fn_held(pad, 0x20)) {
                if (unk594.fn_done() ||
                    (!unk594.fn_done() &&
                     !fn_line()->fn_80139C40(unk578, fn_hand(), fn_lineObject()->unkEC))) {
                    if (fn_line()
                            ->fn_80138F34(Struct_80026CAC(), fn_handOf(this), false, true, 0.0f,
                                          fn_lineObject()->unkEC)
                            .unk0 != 0) {
                        unk5AC = 1;
                    }
                }
            }
        } else {
            // The computer's reaches out when it's falling, or near the anchor the pair goes to
            Struct_8013B844* other = fn_other();
            const Struct_80026CAC* goal = 0;
            bool near = false;
            if (unk5B0) {
                goal = &unk5B8.unk0;
            } else if (other->unk5B0) {
                goal = &other->unk5B8.unk0;
            }
            if (goal != 0) {
                near = fn_line()->fn_80139C40(Struct_80026CAC(*goal), fn_hand(),
                                                fn_lineObject()->unkEC);
            }
            if (fn_connection()->unk98.y < 1.0f || near) {
                if (unk594.fn_done() ||
                    (!unk594.fn_done() &&
                     !fn_line()->fn_80139C40(unk578, fn_hand(), fn_lineObject()->unkEC))) {
                    if (fn_line()
                            ->fn_80138F34(Struct_80026CAC(), fn_handOf(this), false, true, 0.0f,
                                          fn_lineObject()->unkEC)
                            .unk0 != 0) {
                        unk5AC = 1;
                    }
                }
            }
        }
        // The animation follows the way it goes
        Struct_80143C28* conn = fn_connection();
        Struct_80007C74 way = fn_normalized(fn_wayOf(conn));
        unk68.fn_8001CE00(o->unk30);
        unk3B8[0].unkC = 1.0f;
        if (way.x < 0.0f) {
            unk3B8[5].unkC = fabsf(way.x);
            unk3B8[0].unkC = 1.0f - fabsf(way.x);
        } else if (way.x > 0.0f) {
            unk3B8[4].unkC = way.x;
            unk3B8[0].unkC = 1.0f - way.x;
        }
        if (way.y < 0.0f) {
            unk3B8[1].unkC = fabsf(way.y);
            unk3B8[0].unkC = 1.0f - fabsf(way.y);
        }
        unk68.fn_8001CE54();
    } else if (unk5AC == 1) {
        Struct_80021F3C* anchor = fn_objectOf(fn_line()->fn_80138F34(
            Struct_80026CAC(), fn_handNow(), false, true, 0.0f, fn_lineObject()->unkEC));
        if (anchor != 0) {
            unk580 = anchor;
            if (!fn_vt48() && !fn_other()->fn_vt48() && fn_thinks()) {
                fn_vt0C("AnchorHoldContemplatingNextTarget", true, 0.0f);
                return;
            }
            fn_vt0C("AnchorHold", true, 0.0f);
            return;
        }
        fn_missed(o);
    } else if (unk5AC == 2) {
        fn_recover(o);
    }
}

// 0x801439B4
// Slingshot: starts the falling animation's toon effect
void Struct_8013B844::fn_801439B4() {
    Struct_8013B6E4_Object* o = fn_object();
    unk60C = fn_effects(o)->fn_80047F68(unk40 + "fall_loop", false, 0.0f);
    Struct_800477D4* sound = unk60C;
    if (sound != 0) {
        sound->fn_whenDone(fn_80047788, &unk60C);
    }
}

// 0x80143A48
// Slingshot: stops the effect and gives the connection its count back
void Struct_8013B844::fn_80143A48() {
    Struct_80143C28* conn = fn_connection();
    conn->unkDC = 0;
    Struct_800477D4* sound = unk60C;
    if (sound != 0) {
        sound->fn_whenDone(0, 0);
        unk60C->fn_80047AB4(0.25f, false);
        unk60C = 0;
    }
}

// 0x80143AE8
// Slingshot: the animation plays
void Struct_8013B844::fn_80143AE8(float dt) {
    unk68.fn_8001CE00(fn_object()->unk30);
    unk3B8[0].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x80143B30
// The script function that sets whether the player can't act
int fn_80143B30(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(disable, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8013B844* p = static_cast<Struct_8013B844*>(o->unk34);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    p->unk60A = disable > 0;
    return GM_OK;
}

gmFunctionEntry lbl_804E5940[] = {
    {"FS_Player_DisableInput", fn_80143B30},
};

// 0x80143BBC
// Registers the player's script function
void fn_80143BBC(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_804E5940, sizeof(lbl_804E5940) / sizeof(lbl_804E5940[0]));
}
