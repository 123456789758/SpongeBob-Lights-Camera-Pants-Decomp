// The Bouncers: The tray players: the part of the two players who carry trays along a path. They're
// steered by the pad or by the computer, watch the next object coming and hop between the path's
// points. Also the last of the object spawner's script functions. The file name and the names in it
// are made up.
#include "game/minigames/krustykrab/thebouncers/unk_801DDCD0.h"
#include "game/minigames/krustykrab/thebouncers/unk_801DC55C.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/minigames/krustykrab/thebouncers/unk_801D7BC4.h"
#include "game/minigames/krustykrab/thebouncers/unk_801DFF1C.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/world/unk_8006E550.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/input/unk_80029550.h"
#include "engine/system/unk_8002096C.h"
#include "engine/memory/unk_8009597C.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <stdlib.h>

// The part of the path (0 if it's gone)
static inline Struct_801E00A8* fn_pathPart(const Struct_80026CAC& h)
{
    Struct_80021F3C* o = fn_getObject(h);
    return o != 0 ? static_cast<Struct_801E00A8*>(o->unk34) : 0;
}

// The part of a piece of falling food
static inline Struct_801D8004* fn_foodPart(const Struct_80026CAC& h)
{
    Struct_80021F3C* o = fn_getObject(h);
    return o != 0 ? static_cast<Struct_801D8004*>(o->unk34) : 0;
}

// Which bounce a piece of falling food is on
static inline int fn_foodBounce(const Struct_80026CAC& h)
{
    return fn_foodPart(h)->unk208;
}

// 0x801DDCD0
Struct_801DDCD0::Struct_801DDCD0()
{
    unk448 = -1;
    unk454 = 0;
    unk458 = -1;
    unk45C = 0;
    unk460 = 0;
    unk464 = 0;
    unk468 = true;
    unk470 = false;
    unk474 = 0.0f;
    unk478 = 0.0f;
    unk44C.unk0 = 0;
    unk46C.unk0 = 0;
    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def;
    if ((def = table->fn_80125CB8("IThink_TB_Player")) == 0) {
        def = table->fn_801259C8("IThink_TB_Player", 0);
        def->fn_801258C8("None", new Struct_80125D00_State("None", 0, 0, 0));
        def->fn_801258C8(
            "Idle",
            new Struct_80125D00_State("Idle",
                                      static_cast<Struct_80125D00_Begin>(&Struct_801DDCD0::fn_801DF318), 0,
                                      static_cast<Struct_80125D00_Step>(&Struct_801DDCD0::fn_801DF32C)));
        def->fn_801258C8(
            "Move",
            new Struct_80125D00_State("Move",
                                      static_cast<Struct_80125D00_Begin>(&Struct_801DDCD0::fn_801DF944), 0,
                                      static_cast<Struct_80125D00_Step>(&Struct_801DDCD0::fn_801DFB04)));
    } else {
        def->unk4++;
    }
    fn_80125D78(def);
}

// 0x801DE0FC
// Lets go of the state machine's definition
Struct_801DDCD0::~Struct_801DDCD0()
{
    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def = table->fn_80125CB8("IThink_TB_Player");
    if (--def->unk4 <= 0) {
        table->fn_80125BC0("IThink_TB_Player");
    }
}

// 0x801DE214
// Makes a tray player's part and registers its script function
Struct_801DDCD0* fn_801DE214(Struct_80021F3C* o, Struct_80022270* data)
{
    Struct_801DDCD0* p = static_cast<Struct_801DDCD0*>(fn_800959F4(sizeof(Struct_801DDCD0), 0));
    new (p) Struct_801DDCD0;
    p->fn_vt10(o);
    p->fn_800BEBE8(reinterpret_cast<Struct_800BEBE8_Data*>(data), true);
    p->Struct_8002CE84::unk24 = 0x10;
    fn_801DFD0C(lbl_804E6770);
    return p;
}

// 0x801DE2A4
// Releases it
void Struct_801DDCD0::fn_vt0C()
{
    this->~Struct_801DDCD0();
    fn_80095A24(this);
}

// 0x801DE2E8
// Lets the stick be used again once it's been let go, and steps the states and effects on
void Struct_801DDCD0::fn_vt2C(float dt)
{
    if (fn_vt48() && !unk468) {
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            float x = (float)pad->fn_80029FFC(0) / 127.0f;
            if (x > -0.2f && x < 0.2f) {
                unk468 = true;
            }
        }
    }
    fn_80125EE0(dt);
    fn_vt70(dt);
}

// 0x801DE3E0
// Finds its path, joins it, makes its tray and starts Idle
bool Struct_801DDCD0::fn_vt14()
{
    Struct_801D8218* o = fn_player();
    Struct_800BE874::fn_vt14();
    unk44C = o->unk50->fn_8005E4E0(o->unk80.unk0);
    unk454 = unk338[1] != '1';
    fn_801DEA98()->fn_801E0630(o);
    fn_801DEE60();
    fn_801DEAE4(unk454);
    fn_machine().fn_vt0C("Idle", true, 0.0f);
    return true;
}

// 0x801DE4B4
void Struct_801DDCD0::fn_vt18()
{
    Struct_800BE874::fn_vt18();
}

// 0x801DE4D4
// Keeps a player's tray on it before it's drawn
void fn_801DE4D4(Struct_80042090* p)
{
    static_cast<Struct_801DDCD0*>(p->Struct_80023F8C::unk4->unk34)->fn_801DEF70();
}

// 0x801DE4FC
// Names its animations
void Struct_801DDCD0::fn_vt58()
{
    unk3B8[0].unk14 = 2;
    unk3B8[0].unk28 = "Idle";
    unk3B8[1].unk14 = 8;
    unk3B8[1].unk28 = "BounceObject";
    unk3B8[1].unk1C = 0.25f;
    unk3B8[2].unk14 = 8;
    unk3B8[2].unk28 = "ObjectFallOffTray";
    unk3B8[2].unk1C = 0.25f;
}

// 0x801DE588
// Runs the object's script function with the given name, with a number
void Struct_801DDCD0::fn_801DE588(const Struct_8009A2A8& name, int i)
{
    Struct_8004729C* script = Struct_80023F8C::unk4->unk24;
    if (gmCallScript::BeginObject(name.unk0, &script->unk18, script->fn_8004724C())) {
        gmCallScript::AddParamInt(i);
        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
        gmCallScript::End();
    }
}

// 0x801DE7E0
// The same, with an object and a number
void Struct_801DDCD0::fn_801DE7E0(const Struct_8009A2A8& name, Struct_80021F3C* o, int i)
{
    Struct_8004729C* script = Struct_80023F8C::unk4->unk24;
    if (gmCallScript::BeginObject(name.unk0, &script->unk18, script->fn_8004724C())) {
        gmCallScript::AddParamUser(o->fn_80022D64()->fn_8004724C());
        gmCallScript::AddParamInt(i);
        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
        gmCallScript::End();
    }
}

// 0x801DEA98
// The part of the path it's on (0 if it's gone)
Struct_801E00A8* Struct_801DDCD0::fn_801DEA98() const
{
    Struct_80021F3C* path = fn_getObject(unk44C);
    if (path == 0) {
        return 0;
    }
    return static_cast<Struct_801E00A8*>(path->unk34);
}

// 0x801DEAE4
// Goes to the i'th point
void Struct_801DDCD0::fn_801DEAE4(int i)
{
    fn_801DEB88(&fn_pathPart(unk44C)->fn_801E066C(i));
    unk45C = unk460;
    unk460 = i;
    unk464 = -1;
}

// 0x801DEB88
// Puts the player at p
void Struct_801DDCD0::fn_801DEB88(const Struct_80007C74* p)
{
    Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->fn_matrix();
    m.pos.x = p->x;
    m.pos.y = p->y;
    m.pos.z = p->z;
    m.flags &= ~0x20000;
    RwFrameTransform(Struct_80023F8C::unk4->unk6C, &m, 0);
}

// 0x801DEC6C
// Where the player is
Struct_80007C74 Struct_801DDCD0::fn_801DEC6C()
{
    Struct_80007C74 p(RwFrameGetLTM(Struct_80023F8C::unk4->unk6C)->pos);
    return p;
}

// 0x801DECB8
// Swaps sides
void Struct_801DDCD0::fn_801DECB8()
{
    if (unk454 % 2 == 0) {
        unk454 = 1;
    } else {
        unk454 = 0;
    }
    int i = unk454;
    Struct_80007C74 p = fn_pathPart(unk44C)->fn_801E066C(i);
    Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->fn_matrix();
    m.pos.x = p.x;
    m.pos.y = p.y;
    m.pos.z = p.z;
    m.flags &= ~0x20000;
    RwFrameTransform(Struct_80023F8C::unk4->unk6C, &m, 0);
    unk45C = unk460;
    unk460 = i;
    unk464 = -1;
}

// 0x801DEE48
void Struct_801DDCD0::fn_801DEE48()
{
    unk448 = 2;
}

// 0x801DEE54
void Struct_801DDCD0::fn_801DEE54()
{
    unk448 = 3;
}

// 0x801DEE60
// Makes its tray and puts it on the player
void Struct_801DDCD0::fn_801DEE60()
{
    Struct_801D8218* o = fn_player();
    Struct_80021F3C* tray =
        o->unk50->fn_vt48(o->unk88.unk0, 0, o->unk60[0]->unk2C->unk8, true);
    o->fn_80022E30()->fn_8002D240(tray->fn_80022E30(), 0);
    Struct_80104D88_Matrix m(1.0f);
    m.unk0.flags &= ~0x20000;
    RwFrameTransform(tray->unk6C, &m.unk0, 0);
    unk450 = tray;
}

// 0x801DEF70
// Keeps the tray on the bone
void Struct_801DDCD0::fn_801DEF70()
{
    Struct_801D8218* o = fn_player();
    int bone = o->fn_80022E30()->fn_8002D820(o->unk8C.unk0);
    Struct_80021F3C* tray = fn_findObject(unk450);
    RwFrameTransform(tray->unk6C, o->unk30->fn_8002B2E4(bone, true).fn_changed(), 0);
}

// How many points the path has
static inline int fn_count(const Struct_801E00A8* path) {
    return path->unk3C.unk4;
}

// 0x801DF024
// Reads the pad, and starts a move along the path
void Struct_801DDCD0::fn_801DF024()
{
    Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
    if (pad != 0 && unk468) {
        float x = (float)pad->fn_80029FFC(0) / 127.0f;
        unk458 = -1;
        if (x > 0.3f) {
            if (fn_pathPart(unk44C)->fn_801E07A0()) {
                if (unk460 < fn_count(fn_pathPart(unk44C)) - 2) {
                    unk458 = 1;
                }
            } else if (unk460 > 1) {
                unk458 = 0;
            }
            if (unk458 != -1) {
                unk468 = false;
                fn_machine().fn_vt0C("Move", true, 0.0f);
            }
        } else if (x < -0.3f) {
            if (fn_pathPart(unk44C)->fn_801E07A0()) {
                if (unk460 > 1) {
                    unk458 = 0;
                }
            } else if (unk460 < fn_count(fn_pathPart(unk44C)) - 2) {
                unk458 = 1;
            }
            if (unk458 != -1) {
                unk468 = false;
                fn_machine().fn_vt0C("Move", true, 0.0f);
            }
        }
    }
}

// 0x801DF318
// Entering Idle
void Struct_801DDCD0::fn_801DF318()
{
    unk448 = 1;
    unk46C.unk0 = 0;
}

// How fast the path's food goes
static inline float fn_speed(const Struct_801E00A8* path) {
    return path->unk38;
}

// 0x801DF32C
// The Idle step: the computer watches the next object and moves when its partner can't, the pad is
// read for a player, and the animation is kept going
void Struct_801DDCD0::fn_801DF32C(float dt)
{
    Struct_801D8218* o = fn_player();
    unk478 -= dt;
    if (unk448 == 1) {
        if (!unk470) {
            if (fn_vt48()) {
                fn_801DF024();
            } else {
                unk474 -= dt;
                bool other = unk454 % 2 == 0;
                Struct_80026CAC next =
                    static_cast<Struct_801D7BC4*>(fn_pathPart(unk44C)->fn_801E0500())->fn_801D80C4(other);
                Struct_80021F3C* found = fn_findObject(next);
                if (found != fn_getObject(unk46C)) {
                    unk46C = next;
                    if (fn_getObject(unk46C) != 0) {
                        int point = fn_foodBounce(unk46C);
                        if (point != unk460) {
                            unk474 = 1.0f - fn_800BF968(0, true, unk150);
                            float r = fn_randRange(1.0f, 2.0f);
                            unk474 = unk474 * r * fn_speed(fn_pathPart(unk44C));
                        }
                    }
                }
                if (fn_getObject(unk46C) != 0) {
                    int point = fn_foodBounce(unk46C);
                    if ((unk454 % 2 == 0 && point % 2 == 1) || (unk454 % 2 != 0 && point % 2 == 0)) {
                        unk46C.unk0 = 0;
                    } else if (point != unk460) {
                        Struct_801DDCD0* p0 = fn_pathPart(unk44C)->fn_801E05D0(0);
                        Struct_801DDCD0* p1 = fn_pathPart(unk44C)->fn_801E05D0(1);
                        bool computer = this == p0 ? !p1->fn_vt48() : !p0->fn_vt48();
                        if (!computer) {
                            fn_machine().fn_vt0C("Move", true, 0.0f);
                        } else if (unk474 <= 0.0f && unk478 <= 0.0f) {
                            fn_machine().fn_vt0C("Move", true, 0.0f);
                        }
                    }
                }
            }
        }
        unk68.fn_8001CE00(o->unk30);
        unk3B8[0].unkC = 1.0f;
        unk68.fn_8001CE54();
    } else if (unk448 == 2) {
        if (!unk470) {
            if (fn_vt48()) {
                fn_801DF024();
            }
            float phase = unk3B8[1].unk4 != 0 ? unk3B8[1].unk4->fn_phase() : 0.0f;
            if (phase > 0.95f) {
                unk448 = 1;
            } else {
                unk68.fn_8001CE00(o->unk30);
                unk3B8[1].unkC = 1.0f;
                unk68.fn_8001CE54();
            }
        }
    } else if (unk448 == 3) {
        float phase = unk3B8[2].unk4 != 0 ? unk3B8[2].unk4->fn_phase() : 0.0f;
        if (phase > 0.95f) {
            unk448 = 1;
        } else {
            unk68.fn_8001CE00(o->unk30);
            unk3B8[2].unkC = 1.0f;
            unk68.fn_8001CE54();
        }
    }
}

// 0x801DF944
// Entering Move: picks the point to hop to, tells the script and starts the hop
void Struct_801DDCD0::fn_801DF944()
{
    Struct_801D8218* o = fn_player();
    if (fn_vt48()) {
        if (unk458 == 1) {
            unk464 = unk460 + 2;
        } else {
            unk464 = unk460 - 2;
        }
    } else {
        int point = fn_foodPart(unk46C)->unk208;
        unk464 = point < unk460 ? unk460 - 2 : unk460 + 2;
        if (point < unk460) {
            unk458 = 0;
        } else {
            unk458 = 1;
        }
    }
    RwMatrixTag* m = RwFrameGetLTM(Struct_80023F8C::unk4->unk6C);
    float x = m->pos.x;
    float y = m->pos.y;
    float z = m->pos.z;
    Struct_80007C74 from(x, y, z);
    fn_800C21E4(&from, &fn_pathPart(unk44C)->fn_801E066C(unk464), o->unk98, o->unk9C, 0.0f);
    fn_801DE588("OnMove", unk464);
}

// 0x801DFB04
// The Move step: hops along, and goes back to Idle at the end
void Struct_801DDCD0::fn_801DFB04(float dt)
{
    Struct_801D8218* o = fn_player();
    if (fn_800C222C(dt)) {
        unk45C = unk460;
        unk460 = unk464;
        unk464 = -1;
        if (fn_vt48()) {
            fn_machine().fn_vt0C("Idle", true, 0.0f);
        } else {
            fn_machine().fn_vt0C("Idle", true, 0.0f);
            float k = 1.0f - fn_800BF968(0, true, unk150);
            unk478 = k * fn_randRange(0.4f, 0.8f);
            return;
        }
    }
    unk68.fn_8001CE00(o->unk30);
    unk3B8[0].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x801DFC80
// TB_Player_Freeze: freezes the players or lets them go
int fn_801DFC80(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(freeze, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_801DDCD0* player = static_cast<Struct_801DDCD0*>(o->unk34);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    player->unk470 = freeze == 1;
    return GM_OK;
}

gmFunctionEntry lbl_804E5DE0[] = {
    {"TB_Player_Freeze", fn_801DFC80},
};

// 0x801DFD0C
// Registers the players' script function
void fn_801DFD0C(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_804E5DE0, 1);
}
