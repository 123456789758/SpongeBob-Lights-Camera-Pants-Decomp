// Flingin' & Swingin': The line the two players hang from. It swings between them like a pendulum
// when a player pushes, remembers who holds which anchor, flings both players when they let go, and
// runs the pair through its states (None, Frozen, RespawnDelay, Respawn, WaitingToAnchorAfter-
// Respawn, AnchorHold, AnchorHoldTwoPlayers, Freefall, SlingshotWait, Slingshot), telling the
// script as it goes. Also the script functions that freeze and respawn the pair. The file name and
// the names in it are made up.
// NON-MATCHING: 19 functions
#include "game/objects/unk_800DC2D4.h"
#include "game/minigames/downtown/flinginandswingin/unk_80143C28.h"
#include "game/minigames/boatingschool/gooladiators/unk_8014DEFC.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/math/unk_80007C74.h"
#include "engine/system/unk_80020014.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_80039F30.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/sound/unk_80047788.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/world/unk_8006E550.h"
#include "engine/math/unk_80093884.h"
#include "engine/util/unk_8009C08C.h"
#include "engine/math/unk_8009D3A8.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>
#include "game/minigames/downtown/flinginandswingin/unk_8013A62C.h"

extern "C" {
RwMatrix* RwFrameGetLTM(RwFrame* frame);
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrix* m, int combine);
}

inline Struct_80007C74::Struct_80007C74() {}

// The matrix that doesn't move or turn anything
static inline const RwMatrix& fn_noMatrix() {
    return reinterpret_cast<const RwMatrix&>(lbl_804BFEA0);
}

// Moves m by v along its own axes
static inline void fn_moveBy(RwMatrix& m, const Struct_80007C74& v) {
    m.unk30.x += m.unk0.x * v.x + m.unk10.x * v.y + m.unk20.x * v.z;
    m.unk30.y += m.unk0.y * v.x + m.unk10.y * v.y + m.unk20.y * v.z;
    m.unk30.z += m.unk0.z * v.x + m.unk10.z * v.y + m.unk20.z * v.z;
}

// Puts m at p
static inline void fn_setPlace(RwMatrix& m, const Struct_80007C74& p) {
    m.unk30.x = p.x;
    m.unk30.y = p.y;
    m.unk30.z = p.z;
}

// The state a player was in before it switched
static inline Struct_80125D00_State* fn_lastState(Struct_8013B844* p) {
    Struct_80125D00_State* s = p->unkC;
    if (s == 0) {
        s = p->unk8->fn_801258F4("None");
    }
    return s;
}

// The player part a handle is for
static inline Struct_8013B844* fn_player(const Struct_80026CAC& h) {
    return static_cast<Struct_8013B844*>(Struct_8013B844::fn_partOf(h));
}

// Is this zone the first one?
static inline bool fn_isFirstZone(const Struct_8009A2A8& zone) {
    return strcmp(zone.fn_80069074(), "Zone1") == 0;
}

// The part of a player that holds the line (0 if it's gone)
inline Struct_8013B844* Struct_80143C28::fn_part(int i) {
    return fn_player(fn_handle(i));
}

// Which of the two players was the last to hold an anchor (1 if both are the same)
static inline int fn_lastHeld(Struct_80143C28* c) {
    float first = c->fn_part(0)->unk5A4;
    float second = c->fn_part(1)->unk5A4;
    return first < second ? 0 : 1;
}

// Which of the two players has been held the longest (1 if both are the same)
static inline int fn_lastFree(Struct_80143C28* c) {
    float first = c->fn_part(0)->unk5A8;
    float second = c->fn_part(1)->unk5A8;
    return first < second ? 0 : 1;
}

// 0x80143C28
// Sets it up: the states of the machine are made the first time (and shared by the connections)
Struct_80143C28::Struct_80143C28() : Struct_8002CE84(0, 4, 0) {
    unk44 = false;
    unk48 = 0;
    unk4C = true;
    unk50 = -1;
    unk68 = lbl_804E68F0.unk0;
    unk6C = lbl_804E68F0.unk4;
    unk70 = 0.0f;
    unk74 = 0.0f;
    unk78 = 0.0f;
    unk7C = false;
    unk7D = true;
    unk8C = 0.0f;
    unk90 = false;
    unk94 = 0.0f;
    unk98 = lbl_804C0F60;
    unkA4 = 0.01f;
    unkA8 = 0.0f;
    unkAC = 0.0f;
    unkB0 = false;
    unkB1 = false;
    unkB4 = 0.0f;
    unkB8 = 0.0f;
    unkBC = 0.0f;
    unkC0 = false;
    unkC1 = false;
    unkC4 = 0.0f;
    unkC8 = false;
    unkCC = lbl_804C0F60;
    unkD8 = 0.0f;
    unkDC = 0;
    unkE0 = 0.0f;
    unkE4 = 0.0f;
    unkE8 = false;
    unkE9 = false;
    unkFC = 0;
    unk100 = false;
    unk104 = 0.0f;
    unk108 = 0.0f;
    unk10C = 0.0f;
    unk110 = false;
    unk114 = lbl_804C0F60;
    unk120 = lbl_804C0F60;
    unk12C = false;
    unk130 = -1;
    unk54.unk0 = 0;
    unk58.unk0 = 0;
    unk64.unk0 = 0;
    unkEC.unk0 = 0;
    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def;
    bool made = !(def = table->fn_80125CB8("IThink_FS_PlayerConnection"));
    if (made) {
        def = table->fn_801259C8("IThink_FS_PlayerConnection", 0);
        typedef Struct_80143C28 Self;
        typedef Struct_80125D00_Begin Begin;
        typedef Struct_80125D00_Step Step;
        def->fn_801258C8("None", new Struct_80125D00_State("None", 0, 0, 0));
        def->fn_801258C8("Frozen",
                         new Struct_80125D00_State("Frozen", (Begin)&Self::fn_801482D8,
                                                   0, (Step)&Self::fn_801482DC));
        def->fn_801258C8("RespawnDelay",
                         new Struct_80125D00_State("RespawnDelay", (Begin)&Self::fn_801482E0,
                                                   0, (Step)&Self::fn_80148410));
        def->fn_801258C8("Respawn",
                         new Struct_80125D00_State("Respawn", (Begin)&Self::fn_80148414,
                                                   0, (Step)&Self::fn_80148ADC));
        def->fn_801258C8("WaitingToAnchorAfterRespawn",
                         new Struct_80125D00_State("WaitingToAnchorAfterRespawn", (Begin)&Self::fn_80148B64,
                                                   0, (Step)&Self::fn_80148C28));
        def->fn_801258C8("AnchorHold",
                         new Struct_80125D00_State("AnchorHold", (Begin)&Self::fn_80148C2C,
                                                   (Begin)&Self::fn_80148D5C,
                                                   (Step)&Self::fn_80148DB4));
        def->fn_801258C8("AnchorHoldTwoPlayers",
                         new Struct_80125D00_State("AnchorHoldTwoPlayers", (Begin)&Self::fn_801491A4,
                                                   0, (Step)&Self::fn_801491A8));
        def->fn_801258C8("Freefall",
                         new Struct_80125D00_State("Freefall", (Begin)&Self::fn_801491AC,
                                                   (Begin)&Self::fn_80149214,
                                                   (Step)&Self::fn_8014926C));
        def->fn_801258C8("SlingshotWait",
                         new Struct_80125D00_State("SlingshotWait", (Begin)&Self::fn_801498B8,
                                                   (Begin)&Self::fn_80149958,
                                                   (Step)&Self::fn_8014995C));
        def->fn_801258C8("Slingshot",
                         new Struct_80125D00_State("Slingshot", (Begin)&Self::fn_80149CF8,
                                                   (Begin)&Self::fn_80149DCC,
                                                   (Step)&Self::fn_80149E24));
    } else {
        def->unk4++;
    }
    fn_80125D78(def);
}

// 0x8014485C
// Frees its share of the states (the last connection's frees them)
Struct_80143C28::~Struct_80143C28() {
    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def = table->fn_80125CB8("IThink_FS_PlayerConnection");
    if (--def->unk4 <= 0) {
        table->fn_80125BC0("IThink_FS_PlayerConnection");
    }
}

// 0x8014495C
// Makes the connection object's part
Struct_8002CE84* fn_8014495C(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_80143C28* part = (Struct_80143C28*)fn_800959F4(sizeof(Struct_80143C28), 0);
    new (part) Struct_80143C28;
    part->fn_vt10(o);
    fn_8014A830(lbl_804E6770);
    return part;
}

// 0x801449C8
// Releases it
void Struct_80143C28::fn_vt0C() {
    this->~Struct_80143C28();
    fn_80095A24(this);
}

// 0x80144A0C
// Steps it on by dt: once both players are there it respawns them, then it runs its state and
// theirs
void Struct_80143C28::fn_vt2C(float dt) {
    Struct_80143C28_Object* o = fn_object();
    if (!unk44) {
        if (fn_80145268(0) != 0 && fn_80145268(1) != 0) {
            unk44 = true;
            unk64 = o->unk50->fn_8005E4E0(o->unkE8);
            fn_vt0C("Respawn", true, 0.0f);
            fn_80125EE0(dt);
            fn_801452B4(0)->fn_vt2C(dt);
            fn_801452B4(1)->fn_vt2C(dt);
        }
    } else {
        unkB8 = unkB4;
        unkE4 += dt;
        unkD8 += dt;
        fn_80125EE0(dt);
        fn_801452B4(0)->fn_vt2C(dt);
        fn_801452B4(1)->fn_vt2C(dt);
    }
}

// 0x80144B9C
// Goes to the state with that name, and tells the script
void Struct_80143C28::fn_vt0C(const Struct_8009A2A8& name, bool b, float delay) {
    Struct_80125D00::fn_vt0C(name, b, delay);
    fn_80144CA0("On" + name, 0, 0, true);
}

// 0x80144C14
// Reads where the objects the line stays between are
bool Struct_80143C28::fn_vt14() {
    Struct_80143C28_Object* o = fn_object();
    RwFrame* a = o->unk50->fn_8005E4E0(o->unkF8)->unk6C;
    unk114.x = a->unk10.unk30.x;
    unk114.y = a->unk10.unk30.y;
    unk114.z = a->unk10.unk30.z;
    RwFrame* b = o->unk50->fn_8005E4E0(o->unkFC)->unk6C;
    unk120.x = b->unk10.unk30.x;
    unk120.y = b->unk10.unk30.y;
    unk120.z = b->unk10.unk30.z;
    return true;
}

// 0x80144C9C
void Struct_80143C28::fn_vt18() {
}

// 0x80144CA0
// Calls the script's function (On...) of its object, with up to two objects
void Struct_80143C28::fn_80144CA0(const Struct_8009A2A8& name, Struct_80021F3C* a, Struct_80021F3C* b, bool delay) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(fn_object()->fn_80022D64());
    if (gmCallScript::BeginObject(name.fn_80069074(), &script->unk18, script->fn_8004724C(), delay)) {
        if (a != 0) {
            gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(a->fn_80022D64())->fn_8004724C());
        }
        if (b != 0) {
            gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(b->fn_80022D64())->fn_8004724C());
        }
        gmCallScript::Thread()->m_user = (int)fn_object();
        gmCallScript::End();
    }
}

// 0x80144F84
// Makes o the object of player i
void Struct_80143C28::fn_80144F84(int i, Struct_80021F3C* o) {
    if (i == 0) {
        unk54 = o;
    } else {
        unk58 = o;
    }
}

// 0x80144FC4
// Where the line ends for player i: half the line's length from the middle, along the line
Struct_80007C74 Struct_80143C28::fn_80144FC4(int i) {
    Struct_80007C74 dir = unkC0 ? -fn_80146000() : fn_80146000();
    fn_normalize(dir);
    dir *= 0.5f * fn_801461F0();
    return fn_80146474() + (i == 0 ? -dir : dir);
}

// 0x80145238
// Which player o is (0 or 1)
int Struct_80143C28::fn_80145238(Struct_80021F3C* o) {
    return unk54 == o ? 0 : 1;
}

// 0x80145268
// The object of player i
Struct_80021F3C* Struct_80143C28::fn_80145268(int i) {
    return fn_getObject(fn_handle(i));
}

// 0x801452B4
// The part of player i
Struct_8013B844* Struct_80143C28::fn_801452B4(int i) {
    Struct_80021F3C* o = fn_getObject(fn_handle(i));
    if (o == 0) {
        return 0;
    }
    return static_cast<Struct_8013B844*>(o->unk34);
}

// 0x80145314
// Sets where the players push (the stick)
void Struct_80143C28::fn_80145314(const float* stick) {
    unk68 = stick[0];
    unk6C = stick[1];
}

// 0x80145328
// A player takes hold of an anchor: the anchor is told, and the pair goes on by how many hold
void Struct_80143C28::fn_80145328(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    int i = fn_80145238(o);
    Struct_8013A62C* anchor = fn_player(fn_handle(i))->fn_8013CEA4(1);
    anchor->fn_8013AF08("OnPlayerAttachment", fn_getObject(fn_handle(i)), false, true);
    if (!anchor->fn_8013B250()) {
        unkD8 = 0.0f;
        unkDC++;
        anchor->fn_8013B238();
    } else {
        unkDC = 0;
    }
    int held = 0;
    if (fn_player(unk54)->fn_8013CF78()) {
        held = 1;
    }
    if (fn_player(unk58)->fn_8013CF78()) {
        held += 1;
    }
    if (held == 1) {
        if (fn_8012586C(fn_lastState(fn_player(fn_handle(i))), "AnchorRespawn")) {
            unk98 = lbl_804C0F60;
        }
        fn_80146660(i);
        fn_player(fn_handle(i != 0 ? 0 : 1))->fn_vt0C("Swinging", true, 0.0f);
        fn_vt0C("AnchorHold", true, 0.0f);
    } else if (held == 2) {
        fn_vt0C("AnchorHoldTwoPlayers", true, 0.0f);
    }
}

// 0x80145750
// A player lets go of an anchor: if none is held any more the pair falls (or is slung), else the
// one still holding swings
void Struct_80143C28::fn_80145750(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    int i = fn_80145238(o);
    int held = 0;
    if (fn_player(unk54)->fn_8013CF78()) {
        held = 1;
    }
    if (fn_player(unk58)->fn_8013CF78()) {
        held += 1;
    }
    if (held == 0) {
        if (fn_player(fn_handle(i))->fn_8013D0B8()) {
            fn_part(0)->fn_vt0C("Slingshot", true, 0.0f);
            fn_part(1)->fn_vt0C("Slingshot", true, 0.0f);
            fn_vt0C("Slingshot", true, 0.0f);
        } else {
            fn_80147260();
            fn_part(0)->fn_vt0C("Freefall", true, 0.0f);
            fn_part(1)->fn_vt0C("Freefall", true, 0.0f);
            fn_vt0C("Freefall", true, 0.0f);
        }
    } else if (held == 1) {
        fn_80146968(i);
        fn_player(fn_handle(i))->fn_vt0C("Swinging", true, 0.0f);
        fn_vt0C("AnchorHold", true, 0.0f);
    }
}

// 0x80145C4C
// Starts the swing towards the anchor the player of o goes to
void Struct_80143C28::fn_80145C4C(Struct_80021F3C* o) {
    int i = fn_80145238(o);
    Struct_8013B844* p = fn_player(fn_handle(fn_80145238(o)));
    unk90 = true;
    unk94 = fn_80145D58(Struct_80026CAC(p->fn_8013CDDC(2)));
}

// 0x80145D24
// Whether the line is where it was to swing to
bool Struct_80143C28::fn_80145D24() {
    if (unkB4 < unk94 + 0.05f && unkB4 > unk94 - 0.05f) {
        return true;
    }
    return false;
}

// 0x80145D58
// The angle the line must have to point from the anchor held to the one h is
float Struct_80143C28::fn_80145D58(const Struct_80026CAC& h) {
    // NON-MATCHING: first draft
    int i = fn_player(unk54)->fn_8013CF78() ? 0 : 1;
    Struct_8013A62C* target = static_cast<Struct_8013A62C*>(fn_getObject(h)->unk34);
    Struct_80007C74 dir = fn_normalized(target->fn_8013B1EC() -
                          fn_player(fn_handle(i))->fn_8013CEA4(1)->fn_8013B1EC());
    if (dir.x < 0.0f) {
        return -(float)acos(fn_dot(dir, Struct_80007C74(0.0f, -1.0f, 0.0f)));
    }
    return acos(fn_dot(dir, Struct_80007C74(0.0f, -1.0f, 0.0f)));
}

// 0x80146000
// Which way the line points (down, turned by its angle)
Struct_80007C74 Struct_80143C28::fn_80146000() {
    // NON-MATCHING: first draft
    Struct_80007C74 dir = lbl_804C0F60;
    float s = sin(unkB4);
    float c = cos(unkB4);
    dir.x = s;
    dir.y = -c;
    fn_normalize(dir);
    return dir;
}

// 0x80146198
// Whether the stick is pushed far enough
bool Struct_80143C28::fn_80146198(const float* v) {
    Struct_80143C28_Object* o = fn_object();
    return v[0] >= o->unkAC || v[0] <= -o->unkAC || v[1] >= o->unkB0 || v[1] <= -o->unkB0;
}

// 0x801461F0
// The length of the line
float Struct_80143C28::fn_801461F0() {
    return 3.0f;
}

// 0x801461F8
// The box's corners
Struct_80007C74 Struct_80143C28::fn_801461F8() {
    return unk114;
}

// 0x80146214
Struct_80007C74 Struct_80143C28::fn_80146214() {
    return unk120;
}

// 0x80146230
// Whether a slingshot is on
bool Struct_80143C28::fn_80146230() {
    return unk12C;
}

// 0x80146238
// Starts a slingshot for player n: both stop acting, the script is told, and the pair waits
void Struct_80143C28::fn_80146238(int n) {
    fn_player(unk54)->fn_8013D0B0(true);
    fn_player(unk58)->fn_8013D0B0(true);
    fn_80144CA0("OnSlingshotStart", 0, 0, false);
    fn_vt0C("SlingshotWait", true, 0.0f);
    unk130 = n;
    unk12C = true;
}

// 0x8014638C
// Whether it hangs straight down
bool Struct_80143C28::fn_8014638C() {
    return fabsf(unkB4) <= 0.1f;
}

// 0x801463B0
// Starts the wait over
void Struct_80143C28::fn_801463B0() {
    unkE4 = 0.0f;
    unkE0 = 0.0f;
}

// 0x801463C0
// Whether the wait is over (the wait is picked the first time)
float Struct_80143C28::fn_801463C0() {
    Struct_80143C28_Object* o = fn_object();
    if (unkE0 == 0.0f) {
        unkE0 = fn_randRange(o->unkE0, o->unkE4);
    }
    if (unkE4 > unkE0) {
        return 1.0f;
    }
    return 0.0f;
}

// 0x80146474
// Where the line's middle is
Struct_80007C74 Struct_80143C28::fn_80146474() {
    // NON-MATCHING: first draft
    RwMatrix* ltm = RwFrameGetLTM(fn_object()->unk6C);
    return Struct_80007C74(ltm->unk30.x, ltm->unk30.y, ltm->unk30.z);
}

// 0x801464C0
// How far the middle is from the first player's end, and the line's reach
float Struct_80143C28::fn_801464C0() {
    // NON-MATCHING: first draft
    Struct_80143C28_Object* o = fn_object();
    RwMatrix* ltm = RwFrameGetLTM(o->unk6C);
    Struct_80007C74 p(ltm->unk30.x, ltm->unk30.y, ltm->unk30.z);
    return o->unkF4 + sqrtf((fn_80144FC4(0) - p).fn_lengthSq());
}

// 0x80146660
// Turns the line over when player i takes hold from the other side, and sets the swing up for
// the speed it comes in with
void Struct_80143C28::fn_80146660(int i) {
    // NON-MATCHING: first draft
    Struct_80143C28_Object* o = fn_object();
    if ((i == 0 && unkC0) || (i == 1 && !unkC0)) {
        unkC0 = !unkC0;
        if (unkB4 > 0.0f) {
            unkB4 -= 3.1415927f;
        } else if (unkB4 < 0.0f) {
            unkB4 += 3.1415927f;
        }
    }
    Struct_80007C74 dir = fn_80146000();
    Struct_80007C74 vel = unk98 + -fn_cross(dir, Struct_80007C74(0.0f, 0.0f, 1.0f)) * unkA4;
    fn_resetSwing();
    unkA4 = fn_dot(vel, -fn_cross(dir, Struct_80007C74(0.0f, 0.0f, 1.0f)));
    unkA4 = fn_clamp(unkA4, -o->unkB8, o->unkB8);
}

// 0x80146968
// Turns the line over when player i takes hold from the other side, and (a player's stick pushed
// right where the line is) sets the swing's speed
void Struct_80143C28::fn_80146968(int i) {
    // NON-MATCHING: first draft
    Struct_80143C28_Object* o = fn_object();
    if ((i == 0 && !unkC0) || (i == 1 && unkC0)) {
        unkC0 = !unkC0;
        if (unkB4 > 0.0f) {
            unkB4 -= 3.1415927f;
        } else if (unkB4 < 0.0f) {
            unkB4 += 3.1415927f;
        }
    }
    fn_resetSwing();
    if (fn_player(fn_handle(i))->fn_vt48()) {
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(fn_player(fn_handle(i))->unk148, 4);
        if (pad != 0 && pad->fn_80029FFC(0) / 127.0f <= o->unkBC && fabsf(unkB4) > o->unkC8 &&
            fabsf(unkB4) < o->unkCC) {
            float t = (fabsf(unkB4) - o->unkC8) / (o->unkCC - o->unkC8);
            if (unkB4 < 0.0f) {
                unkA4 = t * (o->unkC4 - o->unkC0) + o->unkC0;
            } else {
                unkA4 = -(t * (o->unkC4 - o->unkC0) + o->unkC0);
            }
        }
    }
}

// 0x80146BE8
// The swing's physics: it speeds up where the stick pushes and slows down on its own, the
// damping stronger against the push and near the ends
void Struct_80143C28::fn_80146BE8(float dt) {
    // NON-MATCHING: first draft
    Struct_80143C28_Object* o = fn_object();
    bool pushed = false;
    unkC1 = false;
    unk70 += dt;
    unk78 = unk74;
    if (unk68 >= o->unkAC || unk68 <= -o->unkAC || unk6C >= o->unkB0 || unk6C <= -o->unkB0) {
        pushed = true;
    }
    if (pushed) {
        unk70 = 0.0f;
    }
    unk74 = pushed ? (float)atan2(unk68, unk6C) : 0.0f;
    Struct_80007C74 dir = fn_80146000();
    float pull = o->unk8C * fn_dot(dir, Struct_80007C74(1.0f, 0.0f, 0.0f));
    unkAC = unkA8;
    unkA8 = unkA4;
    if (unkAC == unkA8 || (unkAC < 0.0f && unkA8 < 0.0f) || (unkAC > 0.0f && unkA8 > 0.0f)) {
        unkB0 = false;
    } else {
        unk7D = true;
        unkB0 = true;
        unkB1 = false;
        unkBC = unkB4;
    }
    if (unk7C) {
        unk80.unk0 += dt;
        if (!pushed || unk80.fn_done() || fabsf(unk74) < fabsf(unk8C) - o->unkB4 ||
            fabsf(unk74) > o->unkB4 + fabsf(unk8C)) {
            unk7C = false;
        }
    } else {
        unkA4 += pull * dt;
        if (pushed) {
            if (unkA4 < 0.0f) {
                if (unk74 < 0.0f) {
                    unkA4 = -((o->unk90 * dt) - unkA4);
                } else if (unk74 > 0.0f) {
                    unkA4 = (o->unk94 * dt) + unkA4;
                    unkC1 = true;
                }
            } else if (unkA4 > 0.0f) {
                if (unk74 > 0.0f) {
                    unkA4 = (o->unk90 * dt) + unkA4;
                } else if (unk74 < 0.0f) {
                    unkA4 = -((o->unk94 * dt) - unkA4);
                    unkC1 = true;
                }
            }
        }
        if (unkB4 < -o->unkA4 || unkB4 > o->unkA4) {
            float v = unkA4;
            if (v > 0.01f) {
                unkA4 = -((dt * (v * o->unkA8)) - v);
                if (unkA4 < 0.01f) {
                    unkA4 = 0.01f;
                }
            } else if (v < -0.01f) {
                unkA4 = (dt * (o->unkA8 * fabsf(v))) + v;
                if (unkA4 > -0.01f) {
                    unkA4 = -0.01f;
                }
            }
        }
        if (unk70 > o->unk98 || unk74 == 0.0f) {
            float v = unkA4;
            if (v > 0.01f) {
                unkA4 = -((o->unk9C * dt) - v);
                float w = unkA4;
                unkA4 = -((dt * (w * o->unkA0)) - w);
                if (unkA4 < 0.01f) {
                    unkA4 = 0.01f;
                }
                unkC1 = true;
            } else if (v < -0.01f) {
                unkA4 = (o->unk9C * dt) + v;
                float w = unkA4;
                unkA4 = (dt * (o->unkA0 * fabsf(w))) + w;
                if (unkA4 > -0.01f) {
                    unkA4 = -0.01f;
                }
                unkC1 = true;
            }
        }
        if (pushed && unk7D && ((unkB4 < -o->unkB4 && unk74 < 0.0f) || (unkB4 > o->unkB4 && unk74 > 0.0f)) &&
            fabsf(unkA4) < 0.1f) {
            unk7C = true;
            unk7D = false;
            unk80.fn_start(0.2f);
            unk8C = unk74;
        }
    }
    unk68 = lbl_804E68F0.unk0;
    unk6C = lbl_804E68F0.unk4;
    if (unk90) {
        if (unkA4 < 0.0f && unkA4 * dt + unkB4 < unk94) {
            unkB4 = unk94;
        } else if (unkA4 > 0.0f && unkA4 * dt + unkB4 > unk94) {
            unkB4 = unk94;
        } else {
            unkB4 = unkA4 * dt + unkB4;
        }
    } else {
        unkB4 = unkA4 * dt + unkB4;
    }
    if (unkB4 > 3.1415927f) {
        unkB4 = -3.1415927f;
        unkB1 = true;
    } else if (unkB4 < -3.1415927f) {
        unkB4 = 3.1415927f;
        unkB1 = true;
    }
}

// 0x80147260
// The pair lets go: they fly off along the line with the speed the swing had (and a bit more),
// the speed kept in check for the lower player
void Struct_80143C28::fn_80147260() {
    // NON-MATCHING: first draft
    Struct_80007C74 dir = fn_80146000();
    unk98 = -fn_cross(dir, Struct_80007C74(0.0f, 0.0f, 1.0f)) * unkA4 * 1.5f;
    unk98 += dir * sqrtf(unk98.fn_lengthSq());
    Struct_8013B844* p = fn_part(fn_part(0)->unk5A4 >= fn_part(1)->unk5A4 ? 1 : 0);
    if (p->unk5A0 < 0.5f) {
        float speed = sqrtf(unk98.fn_lengthSq());
        if (speed > 10.0f) {
            unkA4 = 10.0f * (unkA4 / speed);
            fn_normalize(unk98);
            unk98 *= 10.0f;
        }
    }
    if (unk98.y > 0.0f) {
        unk98.y *= 1.5f;
    }
}

// 0x80147914
// The line falls and swings out its speed
void Struct_80143C28::fn_80147914(float dt) {
    Struct_80143C28_Object* o = fn_object();
    if (unkA4 > 0.01f) {
        unkA4 = unkA4 - o->unk9C * dt;
        unkA4 = unkA4 * o->unkA0;
        if (unkA4 < 0.01f) {
            unkA4 = 0.01f;
        }
    } else if (unkA4 < -0.01f) {
        unkA4 = unkA4 + o->unk9C * dt;
        unkA4 = unkA4 * o->unkA0;
        if (unkA4 > -0.01f) {
            unkA4 = -0.01f;
        }
    }
    unkB4 = unkA4 * dt + unkB4;
    if (unkB4 > 3.1415927f) {
        unkB4 = -3.1415927f;
    } else if (unkB4 < -3.1415927f) {
        unkB4 = 3.1415927f;
    }
    unk98.y -= 9.8f * dt;
    Struct_80007C74 pos = fn_80146474();
    Struct_80007C74 step = unk98 * dt;
    pos += step;
    o = fn_object();
    Struct_80031DC8_Matrix m = o->fn_matrix();
    fn_setPlace(m, pos);
    m.unkC &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
}

// 0x80147B10
// The swing in the slingshot's wait
void Struct_80143C28::fn_80147B10(float dt) {
    // NON-MATCHING: first draft
    Struct_80143C28_Object* const o = fn_object();
    unkC1 = false;
    unkAC = unkA8;
    unkA8 = unkA4;
    if (unkAC == unkA8 || (unkAC < 0.0f && unkA8 < 0.0f) || (unkAC > 0.0f && unkA8 > 0.0f)) {
        unkB0 = false;
    } else {
        unk7D = true;
        unkB0 = true;
        unkB1 = false;
        unkBC = unkB4;
    }
    Struct_80007C74 dir = fn_80146000();
    unkA4 += o->unk8C * fn_dot(dir, Struct_80007C74(1.0f, 0.0f, 0.0f)) * dt;
    if (unkA4 > 0.01f) {
        unkA4 = -((o->unk9C * dt) - unkA4);
        unkA4 *= o->unkA0;
        if (unkA4 < 0.01f) {
            unkA4 = 0.01f;
        }
        unkC1 = true;
    } else if (unkA4 < -0.01f) {
        unkA4 = (o->unk9C * dt) + unkA4;
        unkA4 *= o->unkA0;
        if (unkA4 > -0.01f) {
            unkA4 = -0.01f;
        }
        unkC1 = true;
    }
    unkB4 += unkA4 * dt;
    if (unkB4 > 3.1415927f) {
        unkB4 = -3.1415927f;
    } else if (unkB4 < -3.1415927f) {
        unkB4 = 3.1415927f;
    }
}

// 0x80147E14
// The line only falls
void Struct_80143C28::fn_80147E14(float dt) {
    unk98.y -= 9.8f * dt;
    Struct_80007C74 pos = fn_80146474();
    Struct_80007C74 step = unk98 * dt;
    pos += step;
    Struct_80143C28_Object* o = fn_object();
    Struct_80031DC8_Matrix m = o->fn_matrix();
    fn_setPlace(m, pos);
    m.unkC &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
}

// 0x80147F58
// Tells the script when the line is braked hard (and keeps the effect going while it is)
void Struct_80143C28::fn_80147F58(float dt) {
    Struct_80143C28_Object* o = fn_object();
    unkC4 += dt;
    if (unkC1 && fabsf(unkBC) > 0.62831855f) {
        if (unkC4 > 0.5f) {
            if (!unkC8) {
                Struct_8013B844* p = fn_part(fn_lastFree(this));
                p->fn_8013CAAC("OnBrakingStart", p->fn_object(), 0, false);
                unkC8 = true;
            }
            if (unkFC == 0) {
                unkFC = static_cast<Struct_80047DF8*>(o->fn_80022EF4())->fn_80047F68("linkage_brake_loop", false, 0.0f);
                Struct_800477D4* effect = unkFC;
                if (effect != 0) {
                    effect->fn_whenDone(fn_80047788, &unkFC);
                }
            }
        }
    } else {
        if (unkC8) {
            Struct_8013B844* p = fn_part(fn_lastFree(this));
            p->fn_8013CAAC("OnBrakingStop", p->fn_object(), 0, false);
            unkC8 = false;
        }
        unkC4 = 0.0f;
        Struct_800477D4* effect = unkFC;
        if (effect != 0) {
            effect->fn_whenDone(0, 0);
            unkFC->fn_80047AB4(0.25f, false);
            unkFC = 0;
        }
    }
}

// The effect of the line is let go of
static inline void fn_stopEffect(Struct_80143C28* c, float fade) {
    Struct_800477D4* effect = c->unkFC;
    if (effect != 0) {
        effect->fn_whenDone(0, 0);
        c->unkFC->fn_80047AB4(fade, false);
        c->unkFC = 0;
    }
}

// 0x801482D8
// The line is frozen: nothing happens
void Struct_80143C28::fn_801482D8() {
}

// 0x801482DC
void Struct_80143C28::fn_801482DC(float dt) {
}

// 0x801482E0
// Both players hang and wait
void Struct_80143C28::fn_801482E0() {
    fn_part(0)->fn_vt0C("HangNoAction", true, 0.0f);
    fn_part(1)->fn_vt0C("HangNoAction", true, 0.0f);
}

// 0x80148410
void Struct_80143C28::fn_80148410(float dt) {
}

// 0x80148414
// Puts the line where the pair respawns: at the anchor (the one the higher player had last, the
// other's if it had none, or the one the script gave), turned to hang from it
void Struct_80143C28::fn_80148414() {
    // NON-MATCHING: first draft
    Struct_80143C28_Object* o = fn_object();
    Struct_800DC534* mover = static_cast<Struct_800DC534*>(o->unk28);
    Struct_80021F3C* target;
    Struct_80007C74 pos;
    fn_resetSwing();
    unkB4 = 0.0f;
    if (unk4C) {
        target = fn_getObject(o->unk100);
        pos = static_cast<Struct_8013A62C*>(target->unk34)->fn_8013B1EC();
        unk50 = 0;
        unk4C = false;
    } else {
        int i = fn_lastHeld(this);
        if (unkE9) {
            target = fn_getObject(unkEC);
            unkE9 = false;
            unkEC.unk0 = 0;
        } else {
            target = fn_part(i)->fn_8013CDDC(0);
            if (target == 0) {
                target = fn_part(i != 0 ? 0 : 1)->fn_8013CDDC(0);
            }
        }
        pos = static_cast<Struct_8013A62C*>(target->unk34)->fn_8013B1EC();
        unk50 = i == 0;
        if ((unk50 == 0 && unkC0) || (unk50 == 1 && !unkC0)) {
            unkC0 = !unkC0;
        }
        Struct_80031DC8_Matrix turned = fn_noMatrix();
        fn_turnZ(turned, 1.5707963705062866f);
        turned.unkC &= ~0x20000;
        RwFrameTransform(o->unk6C, &turned, 0);
    }
    pos.y -= fn_801464C0();
    Struct_80143C28_Object* line = fn_object();
    float height = pos.y - o->unk84;
    Struct_80031DC8_Matrix m = line->fn_matrix();
    m.unk30.x = pos.x;
    m.unk30.y = height;
    m.unk30.z = pos.z;
    m.unkC &= ~0x20000;
    RwFrameTransform(line->unk6C, &m, 0);
    mover->fn_vt84(&pos);
    mover->fn_vt64(0x202);
    mover->fn_vt54(1);
    fn_part(0)->fn_vt0C("HangNoAction", true, 0.0f);
    fn_part(1)->fn_vt0C("HangNoAction", true, 0.0f);
    fn_camera()->fn_80025868();
    fn_camera()->fn_8002563C(target, 1.0f);
}

// 0x80148ADC
// Goes on to wait for the anchor when the line has landed (nothing moves it)
void Struct_80143C28::fn_80148ADC(float dt) {
    if (fn_object()->unk28->fn_vt50() == 0) {
        fn_vt0C("WaitingToAnchorAfterRespawn", true, 0.0f);
    }
}

// 0x80148B64
// The player that respawned goes to its anchor
void Struct_80143C28::fn_80148B64() {
    fn_part(unk50)->fn_vt0C("AnchorRespawn", true, 0.0f);
}

// 0x80148C28
void Struct_80143C28::fn_80148C28(float dt) {
}

// 0x80148C2C
// The camera follows both players
void Struct_80143C28::fn_80148C2C() {
    fn_camera()->fn_80025868();
    fn_camera()->fn_800256D0(fn_getObject(unk54), 0.5f);
    fn_camera()->fn_800256D0(fn_getObject(unk58), 0.5f);
    unkC4 = 0.0f;
    unkC8 = false;
    unkFC = 0;
}

// 0x80148D5C
// Lets the braking effect go
void Struct_80143C28::fn_80148D5C() {
    fn_stopEffect(this, 0.0f);
}

// 0x80148DB4
// One player holds an anchor: the line swings from it and hangs the other player
void Struct_80143C28::fn_80148DB4(float dt) {
    // NON-MATCHING: first draft
    Struct_80143C28_Object* o = fn_object();
    fn_80146BE8(dt);
    int i = fn_player(unk54)->fn_8013CF78() ? 0 : 1;
    Struct_80007C74 end = fn_80144FC4(i);
    Struct_80007C74 middle = fn_80146474();
    Struct_80007C74 d = middle - end;
    Struct_80031DC8_Matrix local = fn_noMatrix();
    fn_moveBy(local, d - Struct_80007C74(0.0f, o->unkF4, 0.0f));
    fn_turnZ(local, 1.5707964f + unkB4);
    Struct_80031DC8_Matrix m = fn_noMatrix();
    Struct_80007C74 anchor = fn_player(fn_handle(i))->fn_8013CEA4(1)->fn_8013B1EC();
    fn_setPlace(m, anchor);
    fn_800953D0(&m, &local);
    m.unkC &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
    fn_80147F58(dt);
}

// 0x801491A4
void Struct_80143C28::fn_801491A4() {
}

// 0x801491A8
void Struct_80143C28::fn_801491A8(float dt) {
}

// 0x801491AC
// Remembers where the fall begins
void Struct_80143C28::fn_801491AC() {
    RwMatrix* ltm = RwFrameGetLTM(fn_object()->unk6C);
    unkCC = Struct_80007C74(ltm->unk30);
    unk104 = unk98.y;
    unk10C = 8.0f;
    unk108 = 8.0f;
    unk110 = false;
}

// 0x80149214
// Lets the effect of the fall go
void Struct_80143C28::fn_80149214() {
    fn_stopEffect(this, 0.0f);
}

// 0x8014926C
// The line falls and swings out; the effect of the fling is kept in step with the speed up and
// down, and when the pair has left the box (or fallen far enough, or is out of sight) they crash
void Struct_80143C28::fn_8014926C(float dt) {
    // NON-MATCHING: first draft
    Struct_80143C28_Object* o = fn_object();
    fn_80147914(dt);
    RwMatrix* ltm = RwFrameGetLTM(o->unk6C);
    float x = ltm->unk30.x;
    float y = ltm->unk30.y;
    float z = ltm->unk30.z;
    Struct_80031DC8_Matrix m = fn_noMatrix();
    fn_turnZ(m, 1.5707964f + unkB4);
    m.unk30.x = x;
    m.unk30.y = y;
    m.unk30.z = z;
    m.unkC &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
    if (unk98.y >= 1.5f) {
        float t = fn_clamp(unk98.y / unk104, 0.0f, 1.0f);
        unk10C = (1.0f - t) * (24.0f - unk108) + unk108;
        unk110 = true;
        unk100 = true;
    } else if (unk98.y <= -1.5f || !unk110) {
        if (unk110) {
            unk108 = unk10C;
            unk110 = false;
        }
        float t = fn_clamp(fabsf(unk98.y) / 30.0f, 0.0f, 1.0f);
        float low = 0.0f;
        unk10C = t * (low - unk108) + unk108;
        unk100 = true;
    } else {
        unk100 = false;
        fn_stopEffect(this, 0.25f);
    }
    if (unk100 && unk10C != 0.0f) {
        if (unkFC == 0) {
            unkFC = static_cast<Struct_80047DF8*>(o->fn_80022EF4())->fn_80047F68("linkage_fling_loop", false, 0.0f);
            Struct_800477D4* effect = unkFC;
            if (effect != 0) {
                effect->fn_whenDone(fn_80047788, &unkFC);
            }
        }
        if (unkFC != 0) {
            unkFC->fn_80047C2C(unk10C);
        }
    } else {
        fn_stopEffect(this, 0.0f);
    }
    float fall = sqrtf((Struct_80007C74(0.0f, unkCC.y, 0.0f) - Struct_80007C74(0.0f, y, 0.0f)).fn_lengthSq());
    if (x < o->unkD8 || x > o->unkDC || y < o->unkD4 || (y < unkCC.y && fall > o->unkD0)) {
        fn_camera()->fn_80025868();
    }
    if (!fn_seen()) {
        fn_80144CA0("OnPlayersCrashed", 0, 0, false);
        fn_vt0C("RespawnDelay", true, 0.0f);
    }
}

// 0x801498B8
// Starts the stretch of the peg's animation (its name depends on the zone)
void Struct_80143C28::fn_801498B8() {
    // NON-MATCHING: first draft
    Struct_80143C28_Object* o = fn_object();
    Struct_8009A2A8 zone(o->unk60[0]->unk2C->unk8);
    Struct_8009A2A8 anim(fn_isFirstZone(zone) ? "peg_stretch1" : "peg_stretch2");
    o->unk50->unk64->fn_80048FD4(anim, false, 0.0f);
}

// 0x80149958
void Struct_80143C28::fn_80149958() {
}

// 0x8014995C
// The slingshot's wait: the line swings from the player that pulls, the other hangs from it
void Struct_80143C28::fn_8014995C(float dt) {
    // NON-MATCHING: first draft
    Struct_80143C28_Object* o = fn_object();
    fn_80147B10(dt);
    Struct_80007C74 end = fn_80144FC4(unk130);
    Struct_80007C74 middle = fn_80146474();
    Struct_80007C74 d = middle - end;
    Struct_80031DC8_Matrix local = fn_noMatrix();
    fn_moveBy(local, d - Struct_80007C74(0.0f, o->unkF4, 0.0f));
    fn_turnZ(local, 1.5707964f + unkB4);
    Struct_80031DC8_Matrix m = fn_noMatrix();
    Struct_80007C74 anchor = fn_player(fn_handle(unk130))->fn_8013CEA4(1)->fn_8013B468();
    fn_setPlace(m, anchor);
    fn_800953D0(&m, &local);
    m.unkC &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
    fn_80147F58(dt);
}

// 0x80149CF8
// Sets the speed the pair is slung with, and starts the peg's animation (it retracts)
void Struct_80143C28::fn_80149CF8() {
    // NON-MATCHING: first draft
    Struct_80143C28_Object* o = fn_object();
    unk98 = Struct_80007C74(0.0f, 30.585f, 0.0f);
    unkA4 = 0.0f;
    unkB4 = -0.01f;
    unk104 = unk98.y;
    unk10C = 8.0f;
    unk108 = 8.0f;
    Struct_8009A2A8 zone(o->unk60[0]->unk2C->unk8);
    Struct_8009A2A8 anim(fn_isFirstZone(zone) ? "peg_retract1" : "peg_retract2");
    o->unk50->unk64->fn_80048FD4(anim, false, 0.0f);
}

// 0x80149DCC
// Lets the effect of the sling go
void Struct_80143C28::fn_80149DCC() {
    fn_stopEffect(this, 0.0f);
}

// 0x80149E24
// The pair is slung up: it falls with the speed it has, the effect following the speed, until it
// has stopped rising; then it's over and both wait for an anchor again
void Struct_80143C28::fn_80149E24(float dt) {
    // NON-MATCHING: first draft
    Struct_80143C28_Object* o = fn_object();
    fn_80147E14(dt);
    RwMatrix* ltm = RwFrameGetLTM(o->unk6C);
    float x = ltm->unk30.x;
    float y = ltm->unk30.y;
    float z = ltm->unk30.z;
    Struct_80031DC8_Matrix m = fn_noMatrix();
    fn_turnZ(m, 1.5707964f + unkB4);
    m.unk30.x = x;
    m.unk30.y = y;
    m.unk30.z = z;
    m.unkC &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
    if (unk98.y >= 1.5f) {
        float t = fn_clamp(unk98.y / unk104, 0.0f, 1.0f);
        unk10C = (1.0f - t) * (24.0f - unk108) + unk108;
        unk100 = true;
    } else {
        unk100 = false;
        fn_stopEffect(this, 0.25f);
    }
    if (unk100 && unk10C != 0.0f) {
        if (unkFC == 0) {
            unkFC = static_cast<Struct_80047DF8*>(o->fn_80022EF4())->fn_80047F68("linkage_fling_loop", false, 0.0f);
            Struct_800477D4* effect = unkFC;
            if (effect != 0) {
                effect->fn_whenDone(fn_80047788, &unkFC);
            }
        }
        if (unkFC != 0) {
            unkFC->fn_80047C2C(unk10C);
        }
    } else {
        fn_stopEffect(this, 0.0f);
    }
    if (unk98.y <= 0.0f) {
        fn_80144CA0("OnSlingshotFinish", 0, 0, false);
        fn_part(0)->fn_8013D0B0(false);
        fn_part(1)->fn_8013D0B0(false);
        fn_part(0)->fn_8013CFFC();
        fn_part(1)->fn_8013CFFC();
        unk50 = unk130;
        fn_part(unk130)->fn_8013CEA4(0)->fn_8013B400();
        unk12C = false;
        unk130 = -1;
        fn_vt0C("WaitingToAnchorAfterRespawn", true, 0.0f);
    }
}

// 0x8014A3B4
// The script function that freezes the pair
int fn_8014A3B4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_80143C28* c = static_cast<Struct_80143C28*>(o->unk34);
    if (c == 0) {
        return GM_EXCEPTION;
    }
    c->fn_vt0C("Frozen", true, 0.0f);
    c->fn_part(0)->fn_vt0C("Frozen", true, 0.0f);
    c->fn_part(1)->fn_vt0C("Frozen", true, 0.0f);
    return GM_OK;
}

// 0x8014A564
// The script function that respawns the pair at an anchor object
int fn_8014A564(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, anchor, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_80143C28* c = static_cast<Struct_80143C28*>(o->unk34);
    if (c == 0) {
        return GM_EXCEPTION;
    }
    if (anchor->fn_vt44() != 0x42) {
        return GM_EXCEPTION;
    }
    c->fn_part(0)->fn_8013CFFC();
    c->fn_part(1)->fn_8013CFFC();
    c->unkE9 = true;
    c->unkEC = anchor;
    c->fn_vt0C("Respawn", true, 0.0f);
    return GM_OK;
}

// 0x8014A720
// The script function that ends the respawn delay
int fn_8014A720(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_80143C28* c = static_cast<Struct_80143C28*>(o->unk34);
    if (c == 0) {
        return GM_EXCEPTION;
    }
    Struct_80125D00_State* s = c->unk10;
    if (s == 0) {
        s = c->unk8->fn_801258F4("None");
    }
    if (fn_80125898(s, "RespawnDelay")) {
        return GM_EXCEPTION;
    }
    c->fn_vt0C("Respawn", true, 0.0f);
    return GM_OK;
}

gmFunctionEntry lbl_8039C860[] = {
    {"FS_PlayerConnection_Freeze", fn_8014A3B4},
    {"FS_PlayerConnection_Respawn", fn_8014A564},
    {"FS_PlayerConnection_FinishRespawnDelay", fn_8014A720},
};

// 0x8014A830
// Registers the connection's script functions
void fn_8014A830(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039C860, sizeof(lbl_8039C860) / sizeof(lbl_8039C860[0]));
}
