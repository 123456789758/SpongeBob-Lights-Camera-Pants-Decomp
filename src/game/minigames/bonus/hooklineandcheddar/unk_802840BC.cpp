// Hook, Line & Cheddar: The fishing-line players: the part of the players who ride fishing lines, a
// state machine for being attached to a line, loading it, being hooked, swimming and being blown
// away, and the computer players' choices. The file name and the names in it are made up.
// NON-MATCHING: 24 functions
#include "game/minigames/bonus/hooklineandcheddar/unk_802840BC.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_802B41DC.h"
#include "engine/math/unk_80007C74.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/sound/unk_80047788.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/world/unk_8006E550.h"
#include "engine/input/unk_80029550.h"
#include "engine/system/unk_80020014.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_8009D3A8.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <stdlib.h>

// defined in unk_8028010C.cpp: the manager's script functions
extern gmFunctionEntry lbl_803A1360[];

inline Struct_80007C74::Struct_80007C74() {}

float lbl_804E6168 = -1.0f;
float lbl_804E616C = 1.0f;
#pragma explicit_zero_data on
float lbl_804E6170 = 0.0f;
float lbl_804E6174 = 0.0f;
float lbl_804E6178 = 0.0f;
#pragma explicit_zero_data reset

// RenderWare's vectors subtracted from the game's
static inline Struct_80007C74 operator-(const Struct_80007C74& a, const RwV3d& b)
{
    return Struct_80007C74(a.x - b.x, a.y - b.y, a.z - b.z);
}

// The smaller and the larger of two
static inline float fn_min(float a, float b)
{
    return a < b ? a : b;
}
static inline float fn_max(float a, float b)
{
    return a > b ? a : b;
}

// Whether the pad's button (through its map) is held, and was pressed this frame
static inline int fn_held(Struct_80029550* pad, int button)
{
    return pad->unk18 & (1 << (pad->unkC != 0 ? pad->unkC[button] : button));
}
static inline bool fn_pressed(Struct_80029550* pad, unsigned char button)
{
    unsigned int bit = 1 << (pad->unkC != 0 ? pad->unkC[button] : button);
    bool pressed = (pad->unk18 & bit) != 0;
    if (pressed) {
        pressed = !(pad->unk14 & bit);
    }
    return pressed;
}

// Runs o's sound part's sound
static inline void fn_playSound(Struct_80021F3C* o, const Struct_8009A2A8& name)
{
    static_cast<Struct_80047DF8*>(o->fn_80022EF4())->fn_80047F68(name, false, 0.0f);
}

// 0x802840BC
Struct_802840BC::Struct_802840BC()
{
    unk53C = 0;
    unk540 = 0.0f;
    unk544 = 0.0f;
    unk54C = lbl_804C0F60;
    unk558 = 0.0f;
    unk55C = false;
    unk560 = 0.0f;
    unk570 = 0;
    unk574 = lbl_804C0F60;
    unk580 = 0.0f;
    unk584 = false;
    unk588 = 0.0f;
    unk58C = false;
    unk594 = false;
    unk598 = -1;
    unk59C = 0.0f;
    unk5A0 = 0.0f;
    unk5B0 = 0.0f;
    unk5B4 = lbl_804C0F60;
    unk5C0 = false;
    unk538.unk0 = 0;
    unk568.unk0 = 0;
    unk56C.unk0 = 0;
    unk590.unk0 = 0;
    unk5A4.unk0 = 0;
    unk5A8.unk0 = 0;
    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def;
    if ((def = table->fn_80125CB8("IThinkHLCPlayer")) == 0) {
        def = table->fn_801259C8("IThinkHLCPlayer", 0);
        def->fn_801258C8("None", new Struct_80125D00_State("None", 0, 0, 0));
        def->fn_801258C8(
            "LineAttaching",
            new Struct_80125D00_State(
                "LineAttaching", static_cast<Struct_80125D00_Begin>(&Struct_802840BC::fn_8028831C), 0,
                static_cast<Struct_80125D00_Step>(&Struct_802840BC::fn_80288320)));
        def->fn_801258C8(
            "LineAttached",
            new Struct_80125D00_State(
                "LineAttached", static_cast<Struct_80125D00_Begin>(&Struct_802840BC::fn_80288368), 0,
                static_cast<Struct_80125D00_Step>(&Struct_802840BC::fn_8028836C)));
        def->fn_801258C8(
            "LineLoading",
            new Struct_80125D00_State(
                "LineLoading", static_cast<Struct_80125D00_Begin>(&Struct_802840BC::fn_8028840C), 0,
                static_cast<Struct_80125D00_Step>(&Struct_802840BC::fn_80288474)));
        def->fn_801258C8(
            "LineLoadingIdle",
            new Struct_80125D00_State(
                "LineLoadingIdle", static_cast<Struct_80125D00_Begin>(&Struct_802840BC::fn_8028852C), 0,
                static_cast<Struct_80125D00_Step>(&Struct_802840BC::fn_80288594)));
        def->fn_801258C8(
            "LineLoaded",
            new Struct_80125D00_State(
                "LineLoaded", static_cast<Struct_80125D00_Begin>(&Struct_802840BC::fn_802885DC), 0,
                static_cast<Struct_80125D00_Step>(&Struct_802840BC::fn_802885E0)));
        def->fn_801258C8(
            "LineHookedPause",
            new Struct_80125D00_State(
                "LineHookedPause", static_cast<Struct_80125D00_Begin>(&Struct_802840BC::fn_80288A24), 0,
                static_cast<Struct_80125D00_Step>(&Struct_802840BC::fn_80288B18)));
        def->fn_801258C8(
            "LineHookedForceUp",
            new Struct_80125D00_State(
                "LineHookedForceUp", static_cast<Struct_80125D00_Begin>(&Struct_802840BC::fn_80288D90),
                0, static_cast<Struct_80125D00_Step>(&Struct_802840BC::fn_80288E3C)));
        def->fn_801258C8(
            "LineRespawn",
            new Struct_80125D00_State(
                "LineRespawn", static_cast<Struct_80125D00_Begin>(&Struct_802840BC::fn_80289064), 0,
                static_cast<Struct_80125D00_Step>(&Struct_802840BC::fn_80289068)));
        def->fn_801258C8(
            "TreadWater",
            new Struct_80125D00_State(
                "TreadWater", static_cast<Struct_80125D00_Begin>(&Struct_802840BC::fn_802890B0), 0,
                static_cast<Struct_80125D00_Step>(&Struct_802840BC::fn_802890E4)));
        def->fn_801258C8(
            "BlowAway",
            new Struct_80125D00_State(
                "BlowAway", static_cast<Struct_80125D00_Begin>(&Struct_802840BC::fn_80289714), 0,
                static_cast<Struct_80125D00_Step>(&Struct_802840BC::fn_80289718)));
        def->fn_801258C8(
            "AILineWanderingDumb",
            new Struct_80125D00_State(
                "AILineWanderingDumb",
                static_cast<Struct_80125D00_Begin>(&Struct_802840BC::fn_802898FC), 0,
                static_cast<Struct_80125D00_Step>(&Struct_802840BC::fn_80289AE8)));
        def->fn_801258C8(
            "AILineWanderingPersuingCheese",
            new Struct_80125D00_State(
                "AILineWanderingPersuingCheese",
                static_cast<Struct_80125D00_Begin>(&Struct_802840BC::fn_80289D88), 0,
                static_cast<Struct_80125D00_Step>(&Struct_802840BC::fn_80289F74)));
        def->fn_801258C8(
            "AILineCheeseReaction",
            new Struct_80125D00_State(
                "AILineCheeseReaction",
                static_cast<Struct_80125D00_Begin>(&Struct_802840BC::fn_8028A214), 0,
                static_cast<Struct_80125D00_Step>(&Struct_802840BC::fn_8028A29C)));
        def->fn_801258C8(
            "AILineCheeseMovement",
            new Struct_80125D00_State(
                "AILineCheeseMovement",
                static_cast<Struct_80125D00_Begin>(&Struct_802840BC::fn_8028A2A0), 0,
                static_cast<Struct_80125D00_Step>(&Struct_802840BC::fn_8028A2A4)));
        def->fn_801258C8(
            "AILineEvadeSeaMines",
            new Struct_80125D00_State(
                "AILineEvadeSeaMines",
                static_cast<Struct_80125D00_Begin>(&Struct_802840BC::fn_8028A3DC), 0,
                static_cast<Struct_80125D00_Step>(&Struct_802840BC::fn_8028A3E8)));
        def->fn_801258C8(
            "AILineEvadeHooking",
            new Struct_80125D00_State(
                "AILineEvadeHooking",
                static_cast<Struct_80125D00_Begin>(&Struct_802840BC::fn_8028A6F4), 0,
                static_cast<Struct_80125D00_Step>(&Struct_802840BC::fn_8028A700)));
    } else {
        def->unk4++;
    }
    fn_80125D78(def);
}

// 0x80285338
// Lets go of the state machine's definition
Struct_802840BC::~Struct_802840BC()
{
    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def = table->fn_80125CB8("IThinkHLCPlayer");
    if (--def->unk4 <= 0) {
        table->fn_80125BC0("IThinkHLCPlayer");
    }
}

// 0x80285450
// Makes a player's part and registers its script functions
Struct_802840BC* fn_80285450(Struct_80021F3C* o, Struct_80022270* data)
{
    Struct_802840BC* p = (Struct_802840BC*)fn_800959F4(sizeof(Struct_802840BC), 0);
    new (p) Struct_802840BC();
    p->fn_vt10(o);
    p->fn_800BEBE8(reinterpret_cast<Struct_800BEBE8_Data*>(data), true);
    p->Struct_8002CE84::unk24 = 0x10;
    fn_8028AE20(lbl_804E6770);
    return p;
}

// 0x802854E0
// Releases it
void Struct_802840BC::fn_vt0C()
{
    this->~Struct_802840BC();
    fn_80095A24(this);
}

// 0x80285524
// Counts its timers on, reads the pad or runs the computer's choices, and steps the states and
// effects on (only animates it while it's paused)
void Struct_802840BC::fn_vt2C(float dt)
{
    Struct_80276CE4* o = fn_player();
    if (unk58C) {
        unk68.fn_8001CE00(o->unk30);
        if (fn_80285EDC()) {
            unk3B8[0].unkC = 1.0f;
        } else if (fn_8028630C()) {
            unk3B8[5].unkC = 1.0f;
        } else {
            unk3B8[6].unkC = 1.0f;
        }
        unk68.fn_8001CE54();
    } else {
        unk54C = lbl_804C0F60;
        unk55C = false;
        unk558 -= dt;
        unk564 = unk560;
        unk560 += dt;
        unk580 -= dt;
        unk588 += dt;
        unk59C -= dt;
        unk5B0 += dt;
        unk5A0 -= dt;
        unk5C4 -= dt;
        if (fn_vt48()) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            if (pad != 0) {
                unk54C.x = (float)pad->fn_80029FFC(0) / 127.0f;
                unk54C.y = -(float)pad->fn_80029FFC(1) / 127.0f;
                unk55C = fn_held(pad, 0x2D) > 0;
            }
        } else if (unk598 != -1) {
            if (unk59C <= 0.0f) {
                unk598 = -1;
            }
            if (unk598 == 2) {
                unk55C = true;
            }
        }
        if (!unk55C) {
            unk560 = 0.0f;
        }
        fn_800BEE7C(true, dt);
        fn_80125EE0(dt);
        fn_vt70(dt);
    }
}

// 0x802857C8
// Finds the manager, sets the computer's skill from the difficulty and joins the game
bool Struct_802840BC::fn_vt14()
{
    Struct_80276CE4* o = fn_player();
    Struct_800BE874::fn_vt14();
    unk538 = o->unk50->fn_8005E4E0(o->unk80.unk0);
    switch (fn_80285CA0()->fn_802808C8()) {
    case 0:
        unk548 = 0.2f;
        break;
    case 1:
        unk548 = 0.4f;
        break;
    case 2:
        unk548 = 0.6f;
        break;
    case 3:
        unk548 = 0.8f;
        break;
    }
    fn_80285CA0()->fn_80280808(o);
    return true;
}

// 0x8028588C
void Struct_802840BC::fn_vt18()
{
    Struct_800BE874::fn_vt18();
}

// 0x802858AC
// Names its animations
void Struct_802840BC::fn_vt58()
{
    unk3B8[0].unk14 = 2;
    unk3B8[0].unk28 = "LineIdle";
    unk3B8[1].unk14 = 2;
    unk3B8[1].unk28 = "LineUp";
    unk3B8[2].unk14 = 2;
    unk3B8[2].unk28 = "LineDown";
    unk3B8[3].unk14 = 8;
    unk3B8[3].unk28 = "LineLoad";
    unk3B8[3].unk1C = 0.1f;
    unk3B8[4].unk14 = 2;
    unk3B8[4].unk28 = "LineLoadIdle";
    unk3B8[5].unk14 = 2;
    unk3B8[5].unk28 = "LineHooked";
    unk3B8[6].unk14 = 2;
    unk3B8[6].unk28 = "SwimTreadWater";
    unk3B8[7].unk14 = 2;
    unk3B8[7].unk28 = "BlowAway";
}

// 0x802859BC
// Runs the object's script function with the given name, with up to two objects
void Struct_802840BC::fn_802859BC(const Struct_8009A2A8& name, Struct_80021F3C* a, Struct_80021F3C* b)
{
    Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
    if (gmCallScript::BeginObject(name.unk0, &script->unk18, script->fn_8004724C())) {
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

// 0x80285CA0
// The manager (0 if it's gone)
Struct_8027FFDC* Struct_802840BC::fn_80285CA0() const
{
    Struct_80021F3C* o = fn_getObject(unk538);
    if (o == 0) {
        return 0;
    }
    return static_cast<Struct_8027FFDC*>(o->unk34);
}

// 0x80285CEC
// Its line's object (0 if it's gone)
Struct_80021F3C* Struct_802840BC::fn_80285CEC() const
{
    return fn_getObject(unk568);
}

// 0x80285D24
// Its line (0 if it's gone)
Struct_80276FC0* Struct_802840BC::fn_80285D24() const
{
    Struct_80021F3C* o = fn_getObject(unk568);
    if (o == 0) {
        return 0;
    }
    return static_cast<Struct_80276FC0*>(o->unk34);
}

// 0x80285D70
// The line that hooked it (0 if it's gone)
Struct_80276FC0* Struct_802840BC::fn_80285D70() const
{
    Struct_80021F3C* o = fn_getObject(unk56C);
    if (o == 0) {
        return 0;
    }
    return static_cast<Struct_80276FC0*>(o->unk34);
}

// 0x80285DBC
// The object holding it (0 if it's gone)
Struct_80021F3C* Struct_802840BC::fn_80285DBC() const
{
    return fn_getObject(unk590);
}

// 0x80285DF4
// The part holding it (0 if it's gone)
Struct_802B426C* Struct_802840BC::fn_80285DF4() const
{
    Struct_80021F3C* o = fn_getObject(unk590);
    if (o == 0) {
        return 0;
    }
    return static_cast<Struct_802B426C*>(o->unk34);
}

// 0x80285E40
// Whether it's been off screen for a while
bool Struct_802840BC::fn_80285E40()
{
    // NON-MATCHING: first draft
    Struct_80042090* model = fn_player()->unk38;
    if (fn_player()->unk50->unk8 == (unsigned int)model->unk30 || !model->unk2C_80) {
        unk53C = 0;
        return false;
    }
    if (unk53C < 5) {
        unk53C++;
        return false;
    }
    unk53C = 0;
    return true;
}

// 0x80285EAC
// The stick
Struct_80007C74 Struct_802840BC::fn_80285EAC()
{
    return unk54C;
}

// 0x80285EC8
// Whether the button's held
bool Struct_802840BC::fn_80285EC8() const
{
    return unk55C != 0;
}

// 0x80285EDC
// Whether it's on a line
bool Struct_802840BC::fn_80285EDC() const
{
    return unk568.unk0 != 0;
}

// 0x80285EF0
// Whether another line can take it
bool Struct_802840BC::fn_80285EF0()
{
    if (unk568.unk0 != 0) {
        return false;
    }
    if (fn_8012586C(fn_state(), "BlowAway") || fn_8012586C(fn_nextState(), "BlowAway")) {
        return false;
    }
    return true;
}

// 0x80285FF0
// Puts it on a line (making it invincible for a while if it's respawning or the line's a special
// one)
void Struct_802840BC::fn_80285FF0(Struct_80021F3C* line, bool attached, bool respawn)
{
    Struct_80276CE4* o = fn_player();
    unk568 = line;
    unk540 = fn_partOf<Struct_80276FC0>(unk568)->fn_8027A19C(true);
    unk544 = fn_partOf<Struct_80276FC0>(unk568)->fn_8027A19C(false);
    unk558 = o->unkB4;
    if (static_cast<Struct_802765C8*>(fn_80285CEC())->unk78 == 2 || respawn) {
        if (respawn) {
            float t = fn_randRange(unk34, unk38);
            unk28 = 0.0f;
            unk30 = t;
        } else {
            unk28 = 0.0f;
            unk30 = 1000.0f;
        }
    }
    if (respawn) {
        fn_machine().fn_vt0C("LineRespawn", true, 0.0f);
    } else if (attached) {
        fn_machine().fn_vt0C("LineAttached", true, 0.0f);
    } else {
        fn_machine().fn_vt0C("LineAttaching", true, 0.0f);
    }
}

// 0x8028628C
// Drops it off its line into the water
void Struct_802840BC::fn_8028628C()
{
    unk568.unk0 = 0;
    unk28 = 0.0f;
    unk2C = 0.0f;
    unk30 = 0.0f;
    fn_machine().fn_vt0C("TreadWater", true, 0.0f);
}

// 0x8028630C
// Whether it's hooked
bool Struct_802840BC::fn_8028630C()
{
    if (fn_8012586C(fn_state(), "LineHookedPause") || fn_8012586C(fn_nextState(), "LineHookedPause") ||
        fn_8012586C(fn_state(), "LineHookedForceUp")) {
        return true;
    }
    return false;
}

// 0x80286450
// Gets hooked by a line: runs the script, makes the thing that holds it and pauses
void Struct_802840BC::fn_80286450(Struct_80021F3C* line)
{
    Struct_80276CE4* o = fn_player();
    unk56C = line;
    fn_802859BC("OnHooked", fn_partOf<Struct_80276FC0>(unk56C)->fn_80279184(false), 0);
    Struct_80021F3C* made = o->unk50->fn_vt48(o->unkC8.unk0, 0, o->unk60[0]->unk2C->unk8, true);
    unk590 = made;
    fn_machine().fn_vt0C("LineHookedPause", true, 0.0f);
}

// 0x8028658C
// Whether its line can load again
bool Struct_802840BC::fn_8028658C()
{
    if (unk558 > 0.0f) {
        return false;
    }
    if (fn_8012586C(fn_state(), "LineLoadingWait") ||
        fn_8012586C(fn_state(), "LineLoadingMoveDown") ||
        fn_8012586C(fn_state(), "LineLoaded") ||
        fn_8012586C(fn_state(), "LineRespawn")) {
        return false;
    }
    return true;
}

// 0x80286740
// Starts loading the line
void Struct_802840BC::fn_80286740()
{
    fn_machine().fn_vt0C("LineLoading", true, 0.0f);
}

// 0x802867A8
// Drops it into the water
void Struct_802840BC::fn_802867A8()
{
    unk568.unk0 = 0;
    unk28 = 0.0f;
    unk2C = 0.0f;
    unk30 = 0.0f;
    fn_machine().fn_vt0C("TreadWater", true, 0.0f);
}

// 0x80286828
// Whether it's loading its line and nearly done
bool Struct_802840BC::fn_80286828()
{
    if (fn_8012586C(fn_state(), "LineLoading") && fn_animPhase(3) > 0.8f) {
        return true;
    }
    return false;
}

// 0x802868EC
// How long the button's been held past the time for a full cast
float Struct_802840BC::fn_802868EC()
{
    Struct_80276CE4* o = fn_player();
    float held = unk560;
    float full = o->unkB8;
    if (held >= full) {
        return held - full;
    }
    if (held == 0.0f && unk564 >= full) {
        return unk564 - full;
    }
    return 0.0f;
}

// 0x80286938
// Whether it isn't about to be blown away
bool Struct_802840BC::fn_80286938()
{
    if (fn_80125898(fn_state(), "BlowAway") && fn_80125898(fn_nextState(), "BlowAway")) {
        return false;
    }
    return true;
}

// 0x80286A24
// Blows it away from o
void Struct_802840BC::fn_80286A24(Struct_80021F3C* o)
{
    RwMatrix* m = RwFrameGetLTM(o->unk6C);
    Struct_80007C74 d = fn_normalized(fn_80286D20() - m->unk30);
    unk574 = d * 20.0f;
    fn_802859BC("OnBlownAway", o, 0);
    fn_machine().fn_vt0C("BlowAway", true, 0.0f);
}

// 0x80286C3C
// Puts it at a point (keeping its depth on the line)
void Struct_802840BC::fn_80286C3C(const Struct_80007C74& p)
{
    // NON-MATCHING: first draft
    Struct_80031DC8_Matrix m = fn_player()->fn_matrix();
    m.unkC &= ~0x20000;
    float z = unk544;
    m.unk30.x = p.x;
    m.unk30.y = p.y;
    m.unk30.z = z;
    RwFrameTransform(fn_player()->unk6C, &m, 0);
}

// 0x80286D20
// Where it is
Struct_80007C74 Struct_802840BC::fn_80286D20()
{
    // NON-MATCHING: first draft
    Struct_80007BC8 m = *reinterpret_cast<const Struct_80007BC8*>(RwFrameGetLTM(fn_player()->unk6C));
    return Struct_80007C74(m.unk30.x, m.unk30.y, m.unk30.z);
}

// 0x80286D6C
// Where one of its bones is
Struct_80007C74 Struct_802840BC::fn_80286D6C(const Struct_8009A2A8& bone)
{
    Struct_80276CE4* o = fn_player();
    return o->unk30->fn_8002B0CC(o->fn_80022E30()->fn_8002D820(bone.unk0), false);
}

// 0x80286DD0
// Its collision size
Struct_8009D394 Struct_802840BC::fn_80286DD0() const
{
    Struct_802840BC_Shape* s = reinterpret_cast<Struct_802840BC_Shape*>(fn_player()->unk2C->unk14);
    return Struct_8009D394(s->unk3C, s->unk40);
}

// 0x80286DF0
float Struct_802840BC::fn_80286DF0() const
{
    return unk548;
}

// 0x80286DF8
// Whether it's paddling
bool Struct_802840BC::fn_80286DF8() const
{
    return unk580 > 0.0f;
}

// 0x80286E10
// Maybe has the computer load its line when it becomes b
void Struct_802840BC::fn_80286E10(bool b)
{
    if (!unk594 && b) {
        unk594 = true;
        float chance = fn_800BF968(0, true, unk150);
        if (fn_randRange(0.0f, 1.0f) < chance) {
            unk598 = 3;
            unk59C = 1000.0f;
        }
    }
    if (unk594 && !b) {
        unk594 = false;
        if (unk598 == 3) {
            unk598 = -1;
        }
    }
}

// 0x80286F00
// Maybe has the computer go for another player
void Struct_802840BC::fn_80286F00(Struct_802840BC* other)
{
    if (unk5C4 > 0.0f) {
        return;
    }
    float chance = fn_800BF968(1, true, unk150);
    if (fn_randRange(0.0f, 1.0f) < chance) {
        unk5C8 = other->fn_player();
        unk598 = 4;
        unk59C = 1000.0f;
        unk5C4 = 2.0f;
    } else {
        unk5C4 = 1.5f;
    }
}

// 0x80286FD4
// Whether p is at about its x
bool Struct_802840BC::fn_80286FD4(const Struct_80007C74& p)
{
    if (p.x > fn_80286D20().x - 0.5f && p.x < 0.5f + fn_80286D20().x) {
        return true;
    }
    return false;
}

// 0x80287164
int Struct_802840BC::fn_80287164() const
{
    return unk598;
}

// 0x8028716C
// Has the computer choose what to do next on its line
int Struct_802840BC::fn_8028716C()
{
    Struct_80276CE4* o = fn_player();
    if (unk568.unk0 != 0) {
        float r = fn_randRange(0.0f, 1.0f);
        if (r < 0.2f) {
            unk598 = 0;
        } else if (r >= 0.2f && r < 0.75f) {
            unk598 = 1;
        } else {
            unk598 = 2;
        }
        unk59C = fn_randRange(o->unkD0[unk598].unk0[0], o->unkD0[unk598].unk0[1]);
    } else {
        unk598 = -1;
    }
    return unk598;
}

// 0x80287298
float Struct_802840BC::fn_80287298() const
{
    return unk5A0;
}

// 0x802872A0
void Struct_802840BC::fn_802872A0(const Struct_80026CAC& h)
{
    unk5A4 = h;
}

// 0x802872AC
// Whether the line it's going for is ready
bool Struct_802840BC::fn_802872AC()
{
    Struct_80276FC0* line = fn_802874A8();
    if (line == 0) {
        return false;
    }
    return line->fn_8027A1B4() != 0;
}

// 0x802872F0
// Whether it's reached the line it's going for
bool Struct_802840BC::fn_802872F0()
{
    // NON-MATCHING: first draft
    Struct_80007C74 line = fn_802874A8()->fn_8027A12C();
    Struct_80007C74 target(line.x, line.y, unk544);
    const Struct_80007C74& p = RwFrameGetLTM(fn_player()->unk6C)->unk30;
    return !(sqrtf((p - target).fn_lengthSq()) > 0.5f);
}

// 0x802874A8
// The line it's going for (0 if it's gone)
Struct_80276FC0* Struct_802840BC::fn_802874A8() const
{
    Struct_80021F3C* o = fn_getObject(unk5A4);
    if (o == 0) {
        return 0;
    }
    return static_cast<Struct_80276FC0*>(o->unk34);
}

// 0x802874F4
// Whether another player's high enough up to be worth going for
bool Struct_802840BC::fn_802874F4(Struct_802840BC* other)
{
    // NON-MATCHING: first draft
    if (other == 0) {
        return false;
    }
    if (this == other) {
        return false;
    }
    if (other->fn_8028630C()) {
        return false;
    }
    float y = RwFrameGetLTM(other->fn_player()->unk6C)->unk30.y;
    Struct_80007C74 a = fn_partOf<Struct_8027FFDC>(other->unk538)->fn_802812A4();
    Struct_80007C74 b = fn_partOf<Struct_8027FFDC>(other->unk538)->fn_802812C0();
    if (1.0f - (y - b.y) / (a.y - b.y) > 0.77f) {
        return false;
    }
    return true;
}

// 0x80287768
void Struct_802840BC::fn_80287768(const Struct_80026CAC& h)
{
    unk5A8 = h;
}

// 0x80287774
bool Struct_802840BC::fn_80287774()
{
    // NON-MATCHING: first draft
    return fn_802874F4(fn_80287AC0());
}

// 0x802877AC
// Whether it's casting and close to where it wants to strike the other player
bool Struct_802840BC::fn_802877AC()
{
    // NON-MATCHING: first draft
    fn_80287AC0();
    if (!fn_partOf<Struct_80276FC0>(unk568)->fn_802798E0()) {
        return false;
    }
    if (fn_802868EC() < 2.0f) {
        return false;
    }
    const Struct_80007C74& target = fn_802879E8();
    const Struct_80007C74& p = RwFrameGetLTM(fn_player()->unk6C)->unk30;
    return !(sqrtf((p - target).fn_lengthSq()) > 0.25f);
}

// 0x802879E8
// Where it wants to be to strike the other player
Struct_80007C74 Struct_802840BC::fn_802879E8() const
{
    // NON-MATCHING: first draft
    Struct_802840BC* other = fn_80287AC0();
    float x = RwFrameGetLTM(other->fn_player()->unk6C)->unk30.x;
    float z = unk544;
    return Struct_80007C74(x, fn_partOf<Struct_8027FFDC>(unk538)->fn_802812C0().y + 1.3f, z);
}

// 0x80287AC0
// The other player (0 if it's gone)
Struct_802840BC* Struct_802840BC::fn_80287AC0() const
{
    Struct_80021F3C* o = fn_getObject(unk5A8);
    if (o == 0) {
        return 0;
    }
    return static_cast<Struct_802840BC*>(o->unk34);
}

// 0x80287B0C
// Whether it can reach a line
bool Struct_802840BC::fn_80287B0C(Struct_80276FC0* line)
{
    // NON-MATCHING: first draft
    if (line == 0) {
        return false;
    }
    if (fn_partOf<Struct_8027FFDC>(unk538)->fn_80280FCC(line->fn_8027A12C(), lbl_804E68F0)) {
        return false;
    }
    if (line->fn_8027929C()) {
        return false;
    }
    if (!line->fn_802792B0()) {
        return false;
    }
    Struct_802765C8* o = static_cast<Struct_802765C8*>(line->Struct_80023F8C::unk4);
    const Struct_80007C74& p = fn_80286D20();
    if (line->fn_8027A12C().y - o->unk15C >= p.y) {
        return false;
    }
    return true;
}

// 0x80287CD8
void Struct_802840BC::fn_80287CD8(const Struct_80026CAC& h)
{
    unk5AC = h;
}

// 0x80287CE4
// Whether it can reach the other line
bool Struct_802840BC::fn_80287CE4()
{
    // NON-MATCHING: first draft
    return fn_80287B0C(fn_80287EB4());
}

// 0x80287EB4
// The other line (0 if it's gone)
Struct_80276FC0* Struct_802840BC::fn_80287EB4() const
{
    Struct_80021F3C* o = fn_getObject(unk5AC);
    if (o == 0) {
        return 0;
    }
    return static_cast<Struct_80276FC0*>(o->unk34);
}

// 0x80287F00
// Steers the stick toward target (wobbling by amp if wave): how far away it still is
float Struct_802840BC::fn_80287F00(const Struct_80007C74& target, const Struct_8009D394& limit,
                                   bool wave, const Struct_8009D394& amp)
{
    // NON-MATCHING: first draft
    RwMatrix* m = RwFrameGetLTM(fn_player()->unk6C);
    Struct_80007C74 d = fn_normalized(target - Struct_80007C74(m->unk30));
    float ax = wave ? fabsf(amp.unk0 * (float)sin(unk5B0)) : 1.0f;
    float ay = wave ? fabsf(amp.unk4 * (float)cos(unk5B0)) : 1.0f;
    unk54C.x = fn_clamp(d.x * ax, -limit.unk0, limit.unk0);
    unk54C.y = fn_clamp(d.y * ay, -limit.unk4, limit.unk4);
    const Struct_80007C74& p = fn_80286D20();
    return sqrtf((p - target).fn_lengthSq());
}

// 0x8028831C
// Entering LineAttaching
void Struct_802840BC::fn_8028831C()
{
}

// 0x80288320
// LineAttaching
void Struct_802840BC::fn_80288320(float dt)
{
    fn_play(0);
}

// 0x80288368
// Entering LineAttached
void Struct_802840BC::fn_80288368()
{
}

// 0x8028836C
// LineAttached: blends the idle, up and down animations by the stick
void Struct_802840BC::fn_8028836C(float dt)
{
    unk68.fn_8001CE00(fn_player()->unk30);
    unk3B8[0].unkC = 1.0f;
    if (unk54C.y < 0.0f) {
        unk3B8[0].unkC = 1.0f - fabsf(unk54C.y);
        unk3B8[1].unkC = -1.0f;
        unk3B8[2].unkC = fabsf(unk54C.y);
    } else if (unk54C.y > 0.0f) {
        unk3B8[0].unkC = 1.0f - unk54C.y;
        unk3B8[2].unkC = -1.0f;
        unk3B8[1].unkC = unk54C.y;
    }
    unk68.fn_8001CE54();
}

// 0x8028840C
// Entering LineLoading: the jump sound
void Struct_802840BC::fn_8028840C()
{
    Struct_80276CE4* o = fn_player();
    fn_playSound(o, unk40 + "jump");
}

// 0x80288474
// LineLoading: waits for the animation to finish
void Struct_802840BC::fn_80288474(float dt)
{
    fn_play(3);
    if (fn_animPhase(3) > 0.95f) {
        fn_machine().fn_vt0C("LineLoadingIdle", true, 0.0f);
    }
}

// 0x8028852C
// Entering LineLoadingIdle: the pound sound
void Struct_802840BC::fn_8028852C()
{
    Struct_80276CE4* o = fn_player();
    fn_playSound(o, unk40 + "pound");
}

// 0x80288594
// LineLoadingIdle
void Struct_802840BC::fn_80288594(float dt)
{
    fn_play(4);
}

// 0x802885DC
// Entering LineLoaded
void Struct_802840BC::fn_802885DC()
{
}

// 0x802885E0
// LineLoaded: the computer wanders, or lines up on the other player
void Struct_802840BC::fn_802885E0(float dt)
{
    // NON-MATCHING: first draft
    Struct_80276CE4* o = fn_player();
    if (!fn_vt48()) {
        if (fn_partOf<Struct_802840BC>(unk5A8) != 0) {
            const Struct_80007C74& target = fn_802879E8();
            const Struct_80007C74& p = RwFrameGetLTM(fn_player()->unk6C)->unk30;
            if (sqrtf((p - target).fn_lengthSq()) > 0.25f) {
                Struct_8009D394 amp(1.0f, 1.0f);
                Struct_8009D394 limit(1.0f, 1.0f);
                fn_80287F00(fn_802879E8(), limit, true, amp);
            }
        } else {
            Struct_8009D394 amp(0.3f, 0.3f);
            Struct_8009D394 limit(0.5f, 0.5f);
            if (fn_80287F00(unk5B4, limit, true, amp) < 0.2f) {
                fn_pickTarget();
            }
        }
    }
    unk68.fn_8001CE00(o->unk30);
    unk3B8[4].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x80288A24
// Entering LineHookedPause: tells what's holding it and stops
void Struct_802840BC::fn_80288A24()
{
    // NON-MATCHING: first draft
    Struct_80276CE4* o = fn_player();
    float y = RwFrameGetLTM(o->unk6C)->unk30.y;
    fn_partOf<Struct_802B426C>(unk590)->fn_802B4774(o, y);
    unk574 = lbl_804C0F60;
    unk588 = 0.0f;
    fn_playSound(o, "pants_stretch");
}

// 0x80288B18
// LineHookedPause: rises faster and faster until it's pulled up
void Struct_802840BC::fn_80288B18(float dt)
{
    // NON-MATCHING: first draft
    Struct_80276CE4* o = fn_player();
    float v = unk588 * (unk588 * 0.5f * 2.5f + 2.5f);
    v = v * v;
    unk574 = Struct_80007C74(0.0f, fn_max(unk574.y, v), 0.0f);
    fn_80286C3C(fn_80286D20() + unk574 * dt);
    unk68.fn_8001CE00(o->unk30);
    unk3B8[5].unkC = 1.0f;
    unk68.fn_8001CE54();
    if (unk588 > o->unkCC) {
        fn_machine().fn_vt0C("LineHookedForceUp", true, 0.0f);
    }
}

// 0x80288D90
// Entering LineHookedForceUp
void Struct_802840BC::fn_80288D90()
{
    Struct_80276CE4* o = fn_player();
    fn_partOf<Struct_802B426C>(unk590)->fn_802B48EC();
    fn_playSound(o, "pants_retract");
}

// 0x80288E3C
// LineHookedForceUp: rises faster and faster
void Struct_802840BC::fn_80288E3C(float dt)
{
    // NON-MATCHING: first draft
    Struct_80276CE4* o = fn_player();
    float v = unk588 * ((unk588 / 0.75f) * 2.5f + 2.5f);
    v = v * v;
    unk574 = Struct_80007C74(0.0f, fn_max(unk574.y, v), 0.0f);
    fn_80286C3C(fn_80286D20() + unk574 * dt);
    unk68.fn_8001CE00(o->unk30);
    unk3B8[5].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x80289064
// Entering LineRespawn
void Struct_802840BC::fn_80289064()
{
}

// 0x80289068
// LineRespawn
void Struct_802840BC::fn_80289068(float dt)
{
    fn_play(0);
}

// 0x802890B0
// Entering TreadWater: stops and starts paddling
void Struct_802840BC::fn_802890B0()
{
    Struct_80276CE4* o = fn_player();
    unk574 = lbl_804C0F60;
    unk580 = o->unk88;
    unk584 = false;
}

// 0x802890E4
// TreadWater: paddles when the button's pressed (the computer paddles toward the other line) and
// swims, falling when it stops
void Struct_802840BC::fn_802890E4(float dt)
{
    // NON-MATCHING: first draft
    Struct_80276CE4* o = fn_player();
    if (fn_vt48()) {
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0 && fn_pressed(pad, 0x2D) > 0) {
            unk580 = o->unk84;
        }
    } else {
        Struct_80276FC0* line = fn_partOf<Struct_80276FC0>(unk5AC);
        if (line != 0) {
            unk580 = o->unk84;
            RwMatrix* m = RwFrameGetLTM(fn_player()->unk6C);
            unk54C.x = fn_clamp(line->fn_8027A0E0().x - m->unk30.x, lbl_804E6168, lbl_804E616C);
        }
    }
    bool swimming = unk580 > 0.0f;
    if (swimming && !unk584) {
        fn_802859BC("OnTreadWater", 0, 0);
        unk584 = true;
    }
    if (!swimming && unk584) {
        fn_802859BC("OnFreeFall", 0, 0);
        unk584 = false;
    }
    if (unk54C.x == 0.0f || (unk54C.x > 0.0f && unk574.x < 0.0f) ||
        (unk54C.x < 0.0f && unk574.x > 0.0f)) {
        if (unk574.x < 0.0f) {
            unk574.x = fn_min(unk574.x - dt * (unk574.x * o->unk8C), lbl_804E6170);
        }
        if (unk574.x > 0.0f) {
            unk574.x = fn_max(unk574.x - dt * (unk574.x * o->unk8C), lbl_804E6174);
        }
    }
    if (0.0f != unk54C.x) {
        float max;
        float accel;
        if (swimming) {
            max = o->unk9C;
            accel = o->unk98;
        } else {
            max = o->unkAC;
            accel = o->unkA8;
        }
        unk574.x = fn_clamp(dt * (accel * unk54C.x) + unk574.x, -max, max);
    }
    if (swimming) {
        unk574.y = fn_min(unk574.y - dt * (unk574.y * o->unk94), -o->unk90);
    } else {
        unk574.y = fn_clamp(unk574.y - o->unkA4 * dt, -o->unkA0, lbl_804E6178);
    }
    Struct_80007C74 next = fn_80286D20() + unk574 * dt;
    next = fn_partOf<Struct_8027FFDC>(unk538)->fn_80280E8C(next, lbl_804C0F60, true, &unk574, true, true);
    fn_80286C3C(next);
    unk68.fn_8001CE00(o->unk30);
    if (unk3B8[3].unk10 > 0.0f) {
        unk68.fn_8001D09C(0.01f);
    }
    unk3B8[6].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x80289714
// Entering BlowAway
void Struct_802840BC::fn_80289714()
{
}

// 0x80289718
// BlowAway: flies off
void Struct_802840BC::fn_80289718(float dt)
{
    // NON-MATCHING: first draft
    Struct_80276CE4* o = fn_player();
    fn_80286C3C(fn_80286D20() + unk574 * dt);
    unk68.fn_8001CE00(o->unk30);
    unk3B8[7].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x802898FC
// Entering AILineWanderingDumb
void Struct_802840BC::fn_802898FC()
{
    // NON-MATCHING: first draft
    fn_pickTarget();
}

// 0x80289AE8
// AILineWanderingDumb: wanders from point to point
void Struct_802840BC::fn_80289AE8(float dt)
{
    // NON-MATCHING: first draft
    Struct_8009D394 amp(0.3f, 0.3f);
    Struct_8009D394 limit(0.5f, 0.5f);
    if (fn_80287F00(unk5B4, limit, true, amp) < 0.2f) {
        fn_pickTarget();
    }
    fn_8028836C(dt);
}

// 0x80289D88
// Entering AILineWanderingPersuingCheese
void Struct_802840BC::fn_80289D88()
{
    // NON-MATCHING: first draft
    fn_pickTarget();
}

// 0x80289F74
// AILineWanderingPersuingCheese: the same as wandering
void Struct_802840BC::fn_80289F74(float dt)
{
    // NON-MATCHING: first draft
    Struct_8009D394 amp(0.3f, 0.3f);
    Struct_8009D394 limit(0.5f, 0.5f);
    if (fn_80287F00(unk5B4, limit, true, amp) < 0.2f) {
        fn_pickTarget();
    }
    fn_8028836C(dt);
}

// 0x8028A214
// Entering AILineCheeseReaction: how long it takes to react
void Struct_802840BC::fn_8028A214()
{
    unk5A0 = fn_randRange(fn_player()->unkE8.unk0[0], fn_player()->unkE8.unk0[1]);
}

// 0x8028A29C
// AILineCheeseReaction
void Struct_802840BC::fn_8028A29C(float dt)
{
}

// 0x8028A2A0
// Entering AILineCheeseMovement
void Struct_802840BC::fn_8028A2A0()
{
}

// 0x8028A2A4
// AILineCheeseMovement: goes to the line
void Struct_802840BC::fn_8028A2A4(float dt)
{
    // NON-MATCHING: first draft
    Struct_80007C74 p = fn_partOf<Struct_80276FC0>(unk5A4)->fn_8027A12C();
    Struct_80007C74 target = p;
    target.z = unk544;
    Struct_8009D394 amp(1.0f, 1.0f);
    Struct_8009D394 limit(1.0f, 1.0f);
    fn_80287F00(target, limit, true, amp);
    fn_8028836C(dt);
}

// 0x8028A3DC
// Entering AILineEvadeSeaMines
void Struct_802840BC::fn_8028A3DC()
{
    unk5C0 = false;
}

// 0x8028A3E8
// AILineEvadeSeaMines: moves to another lane when a sea mine's coming
void Struct_802840BC::fn_8028A3E8(float dt)
{
    // NON-MATCHING: first draft
    Struct_80276CE4* o = fn_player();
    Struct_802769A0* managerObject = static_cast<Struct_802769A0*>(fn_getObject(unk538));
    Struct_8027FFDC* manager = fn_partOf<Struct_8027FFDC>(unk538);
    if (!unk5C0) {
        float reach = managerObject->unkE4;
        Struct_80007C74 p = fn_80286D6C(o->unkBC.unk4);
        float top = 5.0f + p.y;
        for (int i = 0; i < manager->fn_80281688(); i++) {
            Struct_80007C74 mine = manager->fn_80281690(i);
            if (mine.x - reach < p.x && p.x < mine.x + reach && p.y < mine.y && mine.y < top) {
                for (int j = 0; j < manager->fn_80281714(); j++) {
                    float lane = manager->fn_8028171C(j);
                    if (lane - 0.2f < mine.x && mine.x < 0.2f + lane) {
                        if (j - 1 >= 0) {
                            unk5B4 = Struct_80007C74(manager->fn_8028171C(j - 1), p.y, unk544);
                            break;
                        }
                        if (j + 1 < manager->fn_80281714()) {
                            unk5B4 = Struct_80007C74(manager->fn_8028171C(j + 1), p.y, unk544);
                            break;
                        }
                    }
                }
                unk5C0 = true;
            }
        }
    }
    if (unk5C0) {
        Struct_8009D394 amp(1.0f, 1.0f);
        Struct_8009D394 limit(1.0f, 1.0f);
        if (fn_80287F00(unk5B4, limit, true, amp) < 0.2f) {
            unk5C0 = false;
        }
    }
    fn_8028836C(dt);
}

// 0x8028A6F4
// Entering AILineEvadeHooking
void Struct_802840BC::fn_8028A6F4()
{
    unk5CC = false;
}

// 0x8028A700
// AILineEvadeHooking: moves to the far side from the player that's loaded its line over it
void Struct_802840BC::fn_8028A700(float dt)
{
    // NON-MATCHING: first draft
    Struct_802840BC* other = static_cast<Struct_802840BC*>(fn_getObject(unk5C8)->unk34);
    if (fn_8012586C(other->fn_state(), "LineLoaded")) {
        if (!unk5CC && fn_80286FD4(other->fn_80286D20())) {
            RwMatrix* m = RwFrameGetLTM(fn_player()->unk6C);
            unk5B4 = Struct_80007C74(m->unk30);
            Struct_80007C74 a = fn_partOf<Struct_8027FFDC>(unk538)->fn_802812A4();
            Struct_80007C74 b = fn_partOf<Struct_8027FFDC>(unk538)->fn_802812C0();
            const Struct_80007C74& q = other->fn_80286D20();
            if ((q.x - a.x) / (b.x - a.x) < 0.5f) {
                unk5B4.x = b.x;
            } else {
                unk5B4.x = a.x;
            }
            unk5CC = true;
        }
    } else {
        unk59C = 0.0f;
    }
    if (unk5CC) {
        Struct_8009D394 amp(1.0f, 1.0f);
        Struct_8009D394 limit(1.0f, 1.0f);
        if (fn_80287F00(unk5B4, limit, true, amp) < 0.2f) {
            unk59C = 0.0f;
            unk5CC = false;
        }
    }
    fn_8028836C(dt);
}

// 0x8028AB08
// HLC_Player_IsAttachedToLine
int fn_8028AB08(gmThread* a_thread)
{
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_802840BC* p = static_cast<Struct_802840BC*>(o->unk34);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(p->unk568.unk0 != 0);
    return GM_OK;
}

// 0x8028AB8C
// HLC_Player_GetCheesePoints
int fn_8028AB8C(gmThread* a_thread)
{
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_802840BC* p = static_cast<Struct_802840BC*>(o->unk34);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(p->unk570);
    return GM_OK;
}

// 0x8028AC04
// HLC_Player_SetCheesePoints
int fn_8028AC04(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(points, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_802840BC* p = static_cast<Struct_802840BC*>(o->unk34);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    p->unk570 = points;
    return GM_OK;
}

// 0x8028AC84
// HLC_Player_Pause
int fn_8028AC84(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(pause, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_802840BC* p = static_cast<Struct_802840BC*>(o->unk34);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    p->unk58C = pause == 1;
    return GM_OK;
}

// 0x8028AD10
// HLC_Player_GetAttachedLine
int fn_8028AD10(gmThread* a_thread)
{
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_802840BC* p = static_cast<Struct_802840BC*>(o->unk34);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    if (fn_getObject(p->unk568) != 0) {
        Struct_80021F3C* line = fn_getObject(p->unk568);
        a_thread->PushUser(static_cast<Struct_8004729C*>(line->unk24)->fn_8004724C());
    }
    return GM_OK;
}

gmFunctionEntry lbl_803A1540[] = {
    {"HLC_Player_IsAttachedToLine", fn_8028AB08},
    {"HLC_Player_GetCheesePoints", fn_8028AB8C},
    {"HLC_Player_SetCheesePoints", fn_8028AC04},
    {"HLC_Player_Pause", fn_8028AC84},
    {"HLC_Player_GetAttachedLine", fn_8028AD10},
};

// 0x8028AE20
// Registers the players' script functions
void fn_8028AE20(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_803A1540, 5);
}
