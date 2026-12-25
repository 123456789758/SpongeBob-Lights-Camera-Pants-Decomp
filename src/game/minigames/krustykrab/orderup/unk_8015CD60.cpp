// Order Up: The kitchen hand's part: a character part with seventeen animations that walks between
// four places and runs one of nine states (idle, moving, serving the burger, fries and drink
// stations, serving and picking up the tray, waiting for the script). It reads the pad, puts the
// food on the tray it carries, and calls the object's script functions as it goes. Also the two
// script functions registered for it. The file name and the names in it are made up.
// NON-MATCHING: 13 functions
#include "game/minigames/krustykrab/orderup/unk_8015CD60.h"
#include "game/minigames/krustykrab/orderup/unk_80161FC4.h"
#include "game/unk_ids.h"
#include "engine/input/unk_80029550.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/system/unk_80020014.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/math/unk_80093884.h"
#include "engine/world/unk_8006E550.h"
#include "engine/files/unk_80097604.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/physics/unk_80007BC8.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <stdio.h>
#include <new>

extern "C" {
RwMatrix* RwMatrixOptimize(RwMatrix* m, const void* tolerance);
}

// The least the pad is shaken by when the kitchen hand starts, and the limits of the progress it
// tells the script
#pragma explicit_zero_data on
float lbl_804E5A10 = 1.0f;
float lbl_804E5A0C = 0.0f;
float lbl_804E5A08 = 0.0f;
#pragma explicit_zero_data reset

// The vector's default constructor, which leaves it unset
inline Struct_80007C74::Struct_80007C74() {}

// 0x8015CD60
Struct_8015CD60::~Struct_8015CD60() {
}

// Turns the two axes a and b round each other, by the angle whose sine is s and cosine is c
static inline void fn_turnAxes(RwV3d& a, RwV3d& b, float c, float s) {
    // NON-MATCHING: first draft
    float x = a.x;
    a.x = x * c + b.x * -s;
    b.x = x * s + b.x * c;
    float y = a.y;
    a.y = y * c + b.y * -s;
    b.y = y * s + b.y * c;
    float z = a.z;
    a.z = z * c + b.z * -s;
    b.z = z * s + b.z * c;
}

// 0x8015CDE4
// Makes the kitchen hand's part for o from data: its animations' weights, the names of its
// places (and their positions), the three stations' times, and the place the tray is held (a
// matrix made from the angles it's given)
Struct_8015CD60* fn_8015CDE4(Struct_80021F3C* o, Struct_8015CDE4_Data* data) {
    // NON-MATCHING: first draft
    Struct_8015CD60* p = (Struct_8015CD60*)fn_800959F4(sizeof(Struct_8015CD60), 0);
    new (p) Struct_8015CD60;
    p->fn_vt10(o);
    p->fn_800BEBE8(data, true);
    p->unk444 = data->unkC4;
    p->unk3D8 = data->unkC8;
    for (int i = 0; i < 4; i++) {
        p->unk3B4[i] = new Struct_8015CDE4_Point(data->unkCC[i]);
    }
    p->unk3DC = data->unkDC;
    p->unk3E0 = data->unkE0;
    p->unk3E4 = data->unkE4;
    p->unk458.unk0 = data->unkE8;
    p->unk468.unk0 = data->unkEC;
    p->unk478.unk0 = data->unkF0;
    p->unk3A0 = data->unkF4;
    p->unk3E8 = data->unkF8;
    // The matrix the tray is held in: turned about each axis in turn, and moved
    float a = 0.017453292f * data->unkFC;
    fn_setScale(p->unk3F0, 1.0f);
    float s = (float)sin(a);
    float c = (float)cos(a);
    p->unk3F0.unk10.y = c;
    p->unk3F0.unk20.z = c;
    p->unk3F0.unk10.z = s;
    p->unk3F0.unk20.y = -s;
    float b = 0.017453292f * data->unk100;
    s = (float)sin(b);
    c = (float)cos(b);
    fn_turnAxes(p->unk3F0.unk0, p->unk3F0.unk20, c, s);
    float d = 0.017453292f * data->unk104;
    s = (float)sin(d);
    c = (float)cos(d);
    fn_turnAxes(p->unk3F0.unk0, p->unk3F0.unk10, c, -s);
    p->unk3F0.unk30.x = data->unk108;
    p->unk3F0.unk30.y = data->unk10C;
    p->unk3F0.unk30.z = data->unk110;
    p->unk430.x = data->unk114;
    p->unk430.y = data->unk118;
    p->unk430.z = data->unk11C;
    p->unk43C = data->unk120;
    p->unk3C4 = data->unk124;
    p->unk3C8 = data->unk128;
    p->unk3CC = data->unk12C;
    p->unk48C = data->unk130;
    fn_80161AE0(lbl_804E6770);
    return p;
}

// 0x8015D1E0
// Releases it: its places, the tray it carries and the order it fills
void Struct_8015CD60::fn_vt0C() {
    for (int i = 0; i < 4; i++) {
        delete unk3B4[i];
    }
    if (unk3D4 != 0) {
        unk3D4->fn_8016203C();
        delete unk3D4;
    }
    if (unk3AC != 0) {
        delete unk3AC;
        unk3AC = 0;
    }
    this->~Struct_8015CD60();
    fn_80095A24(this);
}

// 0x8015D2AC
// Switches it on: finds the objects that mark its places, and where they are
bool Struct_8015CD60::fn_vt14() {
    // NON-MATCHING: first draft
    bool on = Struct_800BE874::fn_vt14();
    for (int i = 0; i < 4; i++) {
        Struct_8015CDE4_Point* pt = unk3B4[i];
        Struct_80021F3C* o = lbl_804E67C8->fn_8005E4E0(pt->unk0);
        if (o != 0) {
            const RwMatrix* ltm = RwFrameGetLTM(o->unk6C);
            Struct_80007BC8 m;
            fn_copyMatrix(&m, ltm);
            pt->unk10 = *reinterpret_cast<RwMatrix*>(&m);
        }
    }
    return on;
}

// The pad the kitchen hand is steered by (0 if it has none), and whether a button is held, or
// was pressed this frame
static inline bool fn_buttonHeld(Struct_80029550* pad, int button) {
    // NON-MATCHING: first draft
    return (pad->unk18 & (1 << (pad->unkC != 0 ? pad->unkC[button] : button))) != 0;
}

static inline bool fn_buttonPressed(Struct_80029550* pad, int button) {
    // NON-MATCHING: first draft
    unsigned char bit = pad->unkC != 0 ? pad->unkC[button] : button;
    unsigned int mask = 1 << bit;
    bool pressed = false;
    if ((pad->unk18 & mask) != 0 && (pad->unk14 & mask) == 0) {
        pressed = true;
    }
    return pressed;
}

// 0x8015D430
// State 8: waits at the start until the food manager has been found, and tells it which kitchen
// hand this is
void Struct_8015CD60::fn_8015D430() {
    unk68.fn_8001CE00(fn_object()->unk30);
    unk49C[0].fn_setWeight(1.0f);
    unk68.fn_8001CE54();
    Struct_80021F3C* t = fn_object()->unk50->fn_8005E4E0(unk444);
    if (t != 0 && t->fn_vt44() == 0x4D) {
        Struct_8016275C* mgr = static_cast<Struct_8016275C*>(t->unk34);
        if (mgr != 0 && mgr->unk48) {
            unk448 = t->unk58;
            Struct_80026CAC h = fn_object()->unk58;
            mgr->fn_80163070(&h);
            fn_800BF968(0, false, unk150);
            if (unk148 >= 0) {
                Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
                if (pad != 0) {
                    pad->unk8 = lbl_804E5A08 > -1.0f ? lbl_804E5A08 : -1.0f;
                }
            }
            unk3A4 = fn_800BF968(2, true, unk150);
            fn_8015D568(unk440, true);
        }
    }
}

// 0x8015D568
// Sets the state it's in; if it's still waiting at the start, it only remembers the state for later
void Struct_8015CD60::fn_8015D568(int state, bool now) {
    // NON-MATCHING: first draft
    if (state == 8) {
        state = 0;
    }
    if (!now && unk39C == 8) {
        unk440 = state;
        return;
    }
    Struct_80031DC8* mover = fn_object()->unk28;
    if (state != unk39C) {
        switch (state) {
        case 1: {
            mover->fn_vt64(0);
            mover->fn_vt54(0);
            Struct_80031DC8_Matrix m = fn_object()->unk6C->unk10;
            fn_80094B58((Struct_80007BC8*)&m, 0);
            RwMatrixOptimize(&m, 0);
            m.unkC &= ~0x20000;
            RwFrameTransform(fn_object()->unk6C, &m, 0);
            break;
        }
        case 2:
            mover->fn_vt64(0x408);
            break;
        case 4:
            fn_8015D77C(0, &unk458);
            break;
        case 3:
            fn_8015D77C(2, &unk468);
            break;
        case 5:
            fn_8015D77C(1, &unk478);
            break;
        case 0:
            break;
        default:
            unk44C = 0;
            break;
        }
        unk39C = state;
    }
}

// 0x8015D77C
// Starts a station: it hasn't started working, and the script is told
void Struct_8015CD60::fn_8015D77C(int kind, Struct_8015CDE4_Station* station) {
    unk44C = 0;
    station->unk4 = 0.0f;
    station->unk8 = true;
    station->unkC = 0;
    unk3A8 = 0.0f;
    unk494 = 0.0f;
    fn_80161134("Start", kind);
}

// 0x8015D7D4
// Steps it on by dt: runs the state it's in, then the character's effects
void Struct_8015CD60::fn_vt2C(float dt) {
    switch (unk39C) {
    case 0:
        fn_8015D888();
        break;
    case 1:
        fn_8015DBF0();
        break;
    case 2:
        fn_8015E0DC();
        break;
    case 3:
        fn_8015E3D4(dt);
        break;
    case 4:
        fn_8015EC28(dt);
        break;
    case 5:
        fn_8015F42C(dt);
        break;
    case 6:
        fn_8015FC7C();
        break;
    case 7:
        fn_801601DC();
        break;
    case 8:
        fn_8015D430();
        break;
    }
    fn_vt70(dt);
}

// 0x8015D888
// State 0: steered by the pad: left and right go to the next place, the button tries to use the
// station it's at; with no pad it works out by itself what to do
void Struct_8015CD60::fn_8015D888() {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anim = o->unk30;
    Struct_80031DC8* mover = o->unk28;
    if (unk148 >= 0) {
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            float axis = pad->fn_80029FFC(0) / 127.0f;
            float dir;
            if (fabsf(axis) > 0.5f) {
                if (!unk454) {
                    unk454 = true;
                    dir = axis < 0.0f ? -1.0f : 1.0f;
                } else {
                    dir = 0.0f;
                }
            } else {
                dir = 0.0f;
                unk454 = false;
            }
            if (fabsf(dir) > 0.5f) {
                if (dir > 0.0f) {
                    fn_80160DE4(false);
                } else {
                    fn_80160DE4(true);
                }
            }
            if (fn_buttonPressed(pad, 0x43)) {
                fn_80160820(unk450);
            }
        } else {
            mover->fn_vt54(0);
        }
    } else {
        fn_8015DA74();
    }
    unk68.fn_8001CE00(anim);
    unk49C[unk3D4 != 0].fn_setWeight(1.0f);
    unk68.fn_8001CE54();
}

// 0x8015DA74
// With no pad: decides where to go and what to do, from the order it's filling and the tray it has
void Struct_8015CD60::fn_8015DA74() {
    unk3B0 = -1;
    if (unk3AC != 0) {
        if (unk3D4 != 0 && unk3D4->fn_80161FC4(unk3AC) == 0) {
            if (unk450 != 3) {
                unk3B0 = 3;
                fn_80160DE4(false);
                return;
            }
            fn_80160820(unk450);
            return;
        }
        if (unk450 == 3) {
            fn_80160DE4(true);
            return;
        }
        int k = (unk450 + 2) % 3;
        int have = 0;
        if (unk3D4 != 0) {
            have = unk3D4->fn_count(k);
        }
        if (have < unk3AC->fn_count(k)) {
            fn_80160820(unk450);
            return;
        }
        fn_80160DE4(true);
        return;
    }
    Struct_8016275C* mgr = fn_80161B10();
    if (mgr != 0) {
        unk3AC = mgr->fn_80165520();
        if (unk3AC != 0 && fn_randRange(0.0f, 1.0f) < unk3A4) {
            mgr->fn_801655BC(unk3AC);
        }
    }
}

// 0x8015DBF0
// State 1: it's moving to the place it was told to go to (the first time)
void Struct_8015CD60::fn_8015DBF0() {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anim = o->unk30;
    if (unk44C == 0) {
        if (unk498) {
            unk498 = false;
            if (unk450 == 2) {
                unk44C++;
                {
                    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                    if (script != 0 &&
                        gmCallScript::BeginObject("OnScriptStateMoveDone", &script->unk18, script->fn_8004724C(), true)) {
                        gmCallScript::Thread()->m_user = (int)o;
                        gmCallScript::End();
                    }
                }
            } else {
                Struct_80007C74 from(o->unk6C->unk10.unk30);
                Struct_80007C74 to(unk3B4[2]->unk10.unk30);
                fn_800C21E4(&from, &to, unk3C4, unk3CC, unk3C8);
            }
        } else if (fn_800C222C(0.0f)) {
            RwMatrix* m = &unk3B4[2]->unk10;
            m->unkC &= ~0x20000;
            RwFrameTransform(o->unk6C, m, 0);
            unk44C++;
            {
                Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                if (script != 0 &&
                    gmCallScript::BeginObject("OnScriptStateMoveDone", &script->unk18, script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)o;
                    gmCallScript::End();
                }
            }
        }
    }
    unk68.fn_8001CE00(anim);
    unk49C[0].fn_setWeight(1.0f);
    unk68.fn_8001CE54();
}

// 0x8015E0DC
// State 2: it's moving between two places; when it gets there it tells the script
void Struct_8015CD60::fn_8015E0DC() {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anim = o->unk30;
    if (fn_800C222C(0.0f)) {
        Struct_8015CDE4_Point* place = unk3B4[unk450];
        place->unk10.unkC &= ~0x20000;
        RwFrameTransform(o->unk6C, &place->unk10, 0);
        {
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0 &&
                gmCallScript::BeginObject("OnFinishMove", &script->unk18, script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::AddParamInt(unk450);
                gmCallScript::End();
            }
        }
        if (unk39C != 1) {
            if (unk39C == 8) {
                unk440 = 0;
            } else if (unk39C != 0) {
                unk39C = 0;
            }
        }
    }
    unk68.fn_8001CE00(anim);
    unk49C[unk3D4 != 0].fn_setWeight(1.0f);
    unk68.fn_8001CE54();
}

// 0x8015E3D4
// State 3: the drink station
void Struct_8015CD60::fn_8015E3D4(float dt) {
    // NON-MATCHING: first draft
    Struct_8001C9D4* start = &unk49C[13];
    Struct_8001C9D4* idle = &unk49C[14];
    Struct_8001C9D4* action = &unk49C[15];
    Struct_8001C9D4* end = &unk49C[16];
    if (unk44C != 5) {
        if (unk148 >= 0) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            if (pad != 0) {
                if (fn_buttonHeld(pad, 0x43)) {
                    unk468.unk4 += dt;
                    if (!unk468.unk8) {
                        fn_80161134("Start", 2);
                    }
                    unk468.unk8 = true;
                }
                if (fn_buttonPressed(pad, 0x48)) {
                    if (unk468.unkC != 0) {
                        unk468.unkC->fn_vt20();
                        unk468.unkC = 0;
                    }
                    if (unk468.unk8) {
                        fn_80161134("End", 2);
                    }
                    fn_80161134("Cancel", 2);
                    fn_8015D568(0, false);
                    unk68.fn_8001CE00(fn_object()->unk30);
                    unk49C[1].fn_setWeight(1.0f);
                    unk68.fn_8001CE54();
                    return;
                }
            }
        } else {
            unk468.unk4 += dt;
            unk468.unk8 = true;
        }
        if (unk44C < 3) {
            fn_801613A0(unk468.unk4 / unk468.unk0);
        }
    }
    unk68.fn_8001CE00(fn_object()->unk30);
    switch (unk44C) {
    case 0:
        start->unkC = 1.0f;
        if (start->fn_phase() > 0.5f) {
            Struct_80021F3C* o = fn_object();
            unk468.unkC = o->unk50->fn_vt48(unk3E4, 0, o->unk60[0]->unk2C->unk8, true);
            Struct_80031DC8_Matrix m = unk468.unkC->unk6C->unk10;
            fn_object()->fn_80022E30()->fn_8002D88C(unk43C, &m);
            Struct_80007C74 offset(0.0f, 0.07f, 0.1f);
            Struct_80007C74 pos = offset + unk430;
            m.unk30.x = pos.x;
            m.unk30.y = pos.y;
            m.unkC &= ~0x20000;
            m.unk30.z = pos.z;
            RwFrameTransform(unk468.unkC->unk6C, &m, 0);
            fn_object()->fn_80022E30()->fn_8002D240(unk468.unkC->fn_80022E30(), unk43C);
            unk44C++;
        }
        break;
    case 1:
        start->unkC = 1.0f;
        if (start->fn_phase() > 0.9f) {
            action->unkC = 1.0f;
            unk44C++;
        }
        break;
    case 2:
        if (unk468.unk8) {
            action->unkC = 1.0f;
            if (action->fn_phase() > 0.9f) {
                idle->unkC = 1.0f;
                fn_80161134("End", 2);
                unk468.unk8 = false;
            }
        } else {
            idle->unkC = 1.0f;
        }
        if (unk468.unk4 >= unk468.unk0) {
            unk44C++;
            if (unk468.unk8) {
                fn_80161134("End", 2);
            }
        }
        break;
    case 3:
        end->unkC = 1.0f;
        if (end->fn_phase() > 0.5f) {
            unk468.unkC->unk3C->fn_8002D3D4();
            if (unk3D4 != 0) {
                unk3D4->fn_801620D0(unk468.unkC, 2);
            }
            unk468.unkC = 0;
            unk44C++;
        }
        break;
    case 4:
        end->unkC = 1.0f;
        if (end->fn_phase() > 0.9f) {
            unk49C[1].fn_setWeight(1.0f);
            unk44C++;
            unk490 = 0.0f;
            Struct_80021F3C* o = fn_object();
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0 &&
                gmCallScript::BeginObject("OnFoodCollect", &script->unk18, script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::AddParamInt(2);
                gmCallScript::End();
            }
        }
        break;
    case 5:
        unk490 += dt;
        unk49C[1].fn_setWeight(1.0f);
        if (unk490 > unk48C) {
            fn_8015D568(0, false);
        }
        break;
    }
    unk68.fn_8001CE54();
}

// 0x8015EC28
// State 4: the burger station. Unlike the other two it makes the food when the time's up, not at the
// start
void Struct_8015CD60::fn_8015EC28(float dt) {
    // NON-MATCHING: first draft
    Struct_8001C9D4* start = &unk49C[5];
    Struct_8001C9D4* idle = &unk49C[6];
    Struct_8001C9D4* action = &unk49C[7];
    Struct_8001C9D4* end = &unk49C[8];
    if (unk44C != 4) {
        if (unk148 >= 0) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            if (pad != 0) {
                if (fn_buttonHeld(pad, 0x43)) {
                    unk458.unk4 += dt;
                    if (!unk458.unk8) {
                        fn_80161134("Start", 0);
                    }
                    unk458.unk8 = true;
                }
                if (fn_buttonPressed(pad, 0x48)) {
                    if (unk458.unkC != 0) {
                        unk458.unkC->fn_vt20();
                        unk458.unkC = 0;
                    }
                    if (unk458.unk8) {
                        fn_80161134("End", 0);
                    }
                    fn_80161134("Cancel", 0);
                    fn_8015D568(0, false);
                    unk68.fn_8001CE00(fn_object()->unk30);
                    unk49C[1].fn_setWeight(1.0f);
                    unk68.fn_8001CE54();
                    return;
                }
            }
        } else {
            unk458.unk4 += dt;
            unk458.unk8 = true;
        }
        if (unk44C < 2) {
            fn_801613A0(unk458.unk4 / unk458.unk0);
        }
    }
    unk68.fn_8001CE00(fn_object()->unk30);
    switch (unk44C) {
    case 0:
        start->unkC = 1.0f;
        if (start->fn_phase() > 0.9f) {
            action->unkC = 1.0f;
            unk44C++;
        }
        break;
    case 1:
        if (unk458.unk8) {
            action->unkC = 1.0f;
            if (action->fn_phase() > 0.9f) {
                idle->unkC = 1.0f;
                fn_80161134("End", 0);
                unk458.unk8 = false;
            }
        } else {
            idle->unkC = 1.0f;
        }
        if (unk458.unk4 >= unk458.unk0) {
            Struct_80021F3C* o = fn_object();
            unk458.unkC = o->unk50->fn_vt48(unk3DC, 0, o->unk60[0]->unk2C->unk8, true);
            Struct_80031DC8_Matrix m = unk458.unkC->unk6C->unk10;
            fn_object()->fn_80022E30()->fn_8002D88C(unk43C, &m);
            Struct_80007C74 offset(0.0f, 0.13f, 0.07f);
            Struct_80007C74 pos = offset + unk430;
            m.unk30.x = pos.x;
            m.unk30.y = pos.y;
            m.unkC &= ~0x20000;
            m.unk30.z = pos.z;
            RwFrameTransform(unk458.unkC->unk6C, &m, 0);
            fn_object()->fn_80022E30()->fn_8002D240(unk458.unkC->fn_80022E30(), unk43C);
            unk44C++;
            if (unk458.unk8) {
                fn_80161134("End", 0);
            }
        }
        break;
    case 2:
        end->unkC = 1.0f;
        if (end->fn_phase() > 0.5f) {
            unk458.unkC->unk3C->fn_8002D3D4();
            if (unk3D4 != 0) {
                unk3D4->fn_801620D0(unk458.unkC, 0);
            }
            unk458.unkC = 0;
            unk44C++;
        }
        break;
    case 3:
        end->unkC = 1.0f;
        if (end->fn_phase() > 0.9f) {
            unk49C[1].fn_setWeight(1.0f);
            unk44C++;
            unk490 = 0.0f;
            Struct_80021F3C* o = fn_object();
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0 &&
                gmCallScript::BeginObject("OnFoodCollect", &script->unk18, script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::AddParamInt(0);
                gmCallScript::End();
            }
        }
        break;
    case 4:
        unk490 += dt;
        unk49C[1].fn_setWeight(1.0f);
        if (unk490 > unk48C) {
            fn_8015D568(0, false);
        }
        break;
    }
    unk68.fn_8001CE54();
}

// 0x8015F42C
// State 5: the fries station
void Struct_8015CD60::fn_8015F42C(float dt) {
    // NON-MATCHING: first draft
    Struct_8001C9D4* start = &unk49C[9];
    Struct_8001C9D4* idle = &unk49C[10];
    Struct_8001C9D4* action = &unk49C[11];
    Struct_8001C9D4* end = &unk49C[12];
    if (unk44C != 5) {
        if (unk148 >= 0) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            if (pad != 0) {
                if (fn_buttonHeld(pad, 0x43)) {
                    unk478.unk4 += dt;
                    if (!unk478.unk8) {
                        fn_80161134("Start", 1);
                    }
                    unk478.unk8 = true;
                }
                if (fn_buttonPressed(pad, 0x48)) {
                    if (unk478.unkC != 0) {
                        unk478.unkC->fn_vt20();
                        unk478.unkC = 0;
                    }
                    if (unk478.unk8) {
                        fn_80161134("End", 1);
                    }
                    fn_80161134("Cancel", 1);
                    fn_8015D568(0, false);
                    unk68.fn_8001CE00(fn_object()->unk30);
                    unk49C[1].fn_setWeight(1.0f);
                    unk68.fn_8001CE54();
                    return;
                }
            }
        } else {
            unk478.unk4 += dt;
            unk478.unk8 = true;
        }
        if (unk44C < 3) {
            fn_801613A0(unk478.unk4 / unk478.unk0);
        }
    }
    unk68.fn_8001CE00(fn_object()->unk30);
    switch (unk44C) {
    case 0:
        start->unkC = 1.0f;
        if (start->fn_phase() > 0.5f) {
            Struct_80021F3C* o = fn_object();
            unk478.unkC = o->unk50->fn_vt48(unk3E0, 0, o->unk60[0]->unk2C->unk8, true);
            Struct_80031DC8_Matrix m = unk478.unkC->unk6C->unk10;
            fn_object()->fn_80022E30()->fn_8002D88C(unk43C, &m);
            Struct_80007C74 offset(0.0f, 0.06f, 0.1f);
            Struct_80007C74 pos = offset + unk430;
            m.unk30.x = pos.x;
            m.unk30.y = pos.y;
            m.unkC &= ~0x20000;
            m.unk30.z = pos.z;
            RwFrameTransform(unk478.unkC->unk6C, &m, 0);
            fn_object()->fn_80022E30()->fn_8002D240(unk478.unkC->fn_80022E30(), unk43C);
            unk44C++;
        }
        break;
    case 1:
        start->unkC = 1.0f;
        if (start->fn_phase() > 0.9f) {
            action->unkC = 1.0f;
            unk44C++;
        }
        break;
    case 2:
        if (unk478.unk8) {
            action->unkC = 1.0f;
            if (action->fn_phase() > 0.9f) {
                idle->unkC = 1.0f;
                fn_80161134("End", 1);
                unk478.unk8 = false;
            }
        } else {
            idle->unkC = 1.0f;
        }
        if (unk478.unk4 >= unk478.unk0) {
            unk44C++;
            if (unk478.unk8) {
                fn_80161134("End", 1);
            }
        }
        break;
    case 3:
        end->unkC = 1.0f;
        if (end->fn_phase() > 0.5f) {
            unk478.unkC->unk3C->fn_8002D3D4();
            if (unk3D4 != 0) {
                unk3D4->fn_801620D0(unk478.unkC, 1);
            }
            unk478.unkC = 0;
            unk44C++;
        }
        break;
    case 4:
        end->unkC = 1.0f;
        if (end->fn_phase() > 0.9f) {
            unk49C[1].fn_setWeight(1.0f);
            unk44C++;
            unk490 = 0.0f;
            Struct_80021F3C* o = fn_object();
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0 &&
                gmCallScript::BeginObject("OnFoodCollect", &script->unk18, script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::AddParamInt(1);
                gmCallScript::End();
            }
        }
        break;
    case 5:
        unk490 += dt;
        unk49C[1].fn_setWeight(1.0f);
        if (unk490 > unk48C) {
            fn_8015D568(0, false);
        }
        break;
    }
    unk68.fn_8001CE54();
}

// 0x8015FC7C
// State 6: serves the tray it carries: it plays the serving animation, and when that's half done
// it takes the tray off and gives it to the manager (which says whether it's the right one)
void Struct_8015CD60::fn_8015FC7C() {
    Struct_80021F3C* o = fn_object();
    unk68.fn_8001CE00(o->unk30);
    Struct_8001C9D4* serve = &unk49C[4];
    if (unk44C == 0) {
        if (serve->fn_phase() > 0.5f) {
            unk44C++;
            if (unk3D4 != 0) {
                Struct_80021F3C* tray = fn_getObject(unk3D4->unk14);
                if (tray != 0) {
                    tray->unk3C->fn_8002D3D4();
                    Struct_8016275C* mgr = fn_80161B10();
                    if (mgr != 0) {
                        Struct_80021F3C* self = fn_object();
                        Struct_8004729C* script = static_cast<Struct_8004729C*>(self->unk24);
                        if (mgr->fn_80163270(unk3D4)) {
                            if (script != 0 &&
                                gmCallScript::BeginObject("OnServeTray", &script->unk18, script->fn_8004724C(), true)) {
                                gmCallScript::Thread()->m_user = (int)self;
                                gmCallScript::End();
                            }
                        } else {
                            if (script != 0 && gmCallScript::BeginObject("OnTryServeWrongTray", &script->unk18,
                                                                         script->fn_8004724C(), true)) {
                                gmCallScript::Thread()->m_user = (int)self;
                                gmCallScript::End();
                            }
                        }
                        if (unk3AC != 0) {
                            delete unk3AC;
                            unk3AC = 0;
                        }
                        unk3D4 = 0;
                    }
                }
            }
        }
    } else if (serve->fn_phase() > 0.9f) {
        unk49C[0].fn_setWeight(1.0f);
        fn_8015D568(0, false);
    }
    serve->unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x801601DC
// State 7: picks up a tray: it plays the picking-up animation, and when that's half done it gets a
// tray from the manager and hangs it from its hand; when the animation's done it goes to the state
// it was going to next
void Struct_8015CD60::fn_801601DC() {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    unk68.fn_8001CE00(o->unk30);
    Struct_8001C9D4* pickup = &unk49C[3];
    if (unk44C == 0) {
        if (pickup->fn_phase() > 0.5f) {
            unk44C++;
            Struct_8016275C* mgr = fn_80161B10();
            if (mgr != 0) {
                unk3D4 = mgr->fn_80163F18();
                if (unk3D4 != 0) {
                    Struct_80021F3C* tray = fn_getObject(unk3D4->unk14);
                    if (tray != 0) {
                        Struct_80031DC8_Matrix m = unk3F0;
                        fn_object()->fn_80022E30()->fn_8002D88C(unk3E8, &m);
                        m.unkC &= ~0x20000;
                        RwFrameTransform(tray->unk6C, &m, 0);
                        fn_object()->fn_80022E30()->fn_8002D240(tray->fn_80022E30(), unk3E8);
                    }
                    {
                        Struct_80021F3C* self = fn_object();
                        Struct_8004729C* script = static_cast<Struct_8004729C*>(self->unk24);
                        if (script != 0 &&
                            gmCallScript::BeginObject("OnGetTray", &script->unk18, script->fn_8004724C(), true)) {
                            gmCallScript::Thread()->m_user = (int)self;
                            gmCallScript::End();
                        }
                    }
                }
            }
        }
    } else if (pickup->fn_phase() > 0.9f) {
        unk49C[1].fn_setWeight(1.0f);
        fn_8015D568(unk488, false);
    }
    pickup->unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x80160820
// Tries to start using station kind (0 burger, 1 fries, 2 drink, 3 serve the tray): if it can't
// (the tray's full, there's no tray to take or to serve) the script is told it's the wrong state.
// If it has no tray it picks one up first
void Struct_8015CD60::fn_80160820(int kind) {
    // NON-MATCHING: first draft
    bool ok = false;
    int next = 0;
    int max = 3;
    Struct_8016275C* mgr = fn_80161B10();
    if (mgr != 0) {
        max = mgr->unk80;
    }
    switch (kind) {
    case 0:
        if (unk3D4 != 0) {
            if ((int)unk3D4->unk18.unk4 < max) {
                ok = true;
                next = 3;
            }
        } else if (mgr != 0 && mgr->fn_80163C08()) {
            ok = true;
            unk488 = 3;
            next = 7;
        }
        break;
    case 1:
        if (unk3D4 != 0) {
            if ((int)unk3D4->unk18.unk4 < max) {
                ok = true;
                next = 4;
            }
        } else if (mgr != 0 && mgr->fn_80163C08()) {
            ok = true;
            unk488 = 4;
            next = 7;
        }
        break;
    case 2:
        if (unk3D4 != 0) {
            if ((int)unk3D4->unk18.unk4 < max) {
                ok = true;
                next = 5;
            }
        } else if (mgr != 0 && mgr->fn_80163C08()) {
            ok = true;
            unk488 = 5;
            next = 7;
        }
        break;
    case 3:
        if (unk3D4 != 0 && (int)unk3D4->unk18.unk4 > 0) {
            ok = true;
            next = 6;
        }
        break;
    }
    if (ok) {
        fn_8015D568(next, false);
        return;
    }
    {
        Struct_80021F3C* o = fn_object();
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
        if (script != 0 &&
            gmCallScript::BeginObject("OnWrongState", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::End();
        }
    }
}

// 0x80160DE4
// Moves to the next place (or the one before): it tells the script, and goes to state 2
void Struct_8015CD60::fn_80160DE4(bool back) {
    // NON-MATCHING: first draft
    if (back && unk450 == 0) {
        return;
    }
    if (!back && unk450 == 3) {
        return;
    }
    unk3D0 = unk450;
    int from = unk450;
    if (back) {
        unk450--;
    } else {
        unk450++;
    }
    Struct_80007C74 a(unk3B4[from]->unk10.unk30);
    Struct_80007C74 b(unk3B4[unk450]->unk10.unk30);
    fn_800C21E4(&a, &b, unk3C4, unk3CC, unk3C8);
    {
        Struct_80021F3C* o = fn_object();
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
        if (script != 0 &&
            gmCallScript::BeginObject("OnStartMove", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::AddParamInt(from);
            gmCallScript::End();
        }
    }
    if (unk39C == 8) {
        unk440 = 2;
        return;
    }
    Struct_80031DC8* mover = fn_object()->unk28;
    if (unk39C != 2) {
        mover->fn_vt64(0x408);
        unk39C = 2;
    }
}

// 0x80161134
// Tells the script it's started, finished or cancelled using a station: the function it calls is
// On<what>Interact
void Struct_8015CD60::fn_80161134(const char* what, int kind) {
    // NON-MATCHING: first draft
    char name[40];
    sprintf(name, "On%sInteract", what);
    {
        Struct_80021F3C* o = fn_object();
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
        if (script != 0 &&
            gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::AddParamInt(kind);
            gmCallScript::End();
        }
    }
}

// 0x801613A0
// Tells the script how far (0 to 1) it is, if it's moved on by more than a tenth
void Struct_8015CD60::fn_801613A0(float progress) {
    if (progress - unk494 > 0.1f) {
        unk494 = progress;
        Struct_80021F3C* o = fn_object();
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
        if (script != 0 && gmCallScript::BeginObject("OnInteractUpdate", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::AddParamFloat(fn_clamp(progress, lbl_804E5A0C, lbl_804E5A10));
            gmCallScript::End();
        }
    }
}

// Gives an animation its name and how it's played (the ones played once are blended in over a
// twentieth of a second)
static inline void fn_setAnimation(Struct_8001C9D4& anim, int flags, const char* name) {
    // NON-MATCHING: first draft
    anim.unk14 = flags;
    anim.unk28 = name;
    if (flags == 8) {
        anim.unk20 = 0.05f;
    }
}

// 0x80161658
// Sets up its seventeen animations: idle, carrying a tray, throwing, picking up and serving it, and
// then the start, idle, action and end of the burger, fries and drink stations (the start and end
// ones are blended in over a twentieth of a second)
void Struct_8015CD60::fn_vt58() {
    fn_setAnimation(unk49C[0], 2, "Idle");
    fn_setAnimation(unk49C[1], 2, "TrayIdle");
    fn_setAnimation(unk49C[2], 8, "TrayThrow");
    fn_setAnimation(unk49C[3], 8, "TrayPickup");
    fn_setAnimation(unk49C[4], 8, "TrayServe");
    fn_setAnimation(unk49C[5], 8, "BurgerStart");
    fn_setAnimation(unk49C[6], 2, "BurgerIdle");
    fn_setAnimation(unk49C[7], 2, "BurgerAction");
    fn_setAnimation(unk49C[8], 8, "BurgerEnd");
    fn_setAnimation(unk49C[9], 8, "FriesStart");
    fn_setAnimation(unk49C[10], 2, "FriesIdle");
    fn_setAnimation(unk49C[11], 2, "FriesAction");
    fn_setAnimation(unk49C[12], 8, "FriesEnd");
    fn_setAnimation(unk49C[13], 8, "DrinkStart");
    fn_setAnimation(unk49C[14], 2, "DrinkIdle");
    fn_setAnimation(unk49C[15], 2, "DrinkAction");
    fn_setAnimation(unk49C[16], 8, "DrinkEnd");
}

// The kitchen hand's part of the object a script function was called on (0 if it isn't one)
static inline Struct_8015CD60* fn_hand(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x46u) {
        return 0;
    }
    return static_cast<Struct_8015CD60*>(o->unk34);
}

// 0x801618A4
// Switches the kitchen hand's script state on: it stops what it's doing and starts to move
int fn_801618A4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_8015CD60* hand = fn_hand(a_thread);
    if (hand == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(enable, 0);
    GM_INT_PARAM(first, 1, 0);
    if (enable == 0) {
        hand->fn_8015D568(0, false);
    } else {
        if (first == 1) {
            hand->unk498 = true;
            hand->unk44C = 0;
        } else {
            hand->unk498 = false;
            hand->unk44C = 1;
        }
        hand->fn_8015D568(1, false);
    }
    return GM_OK;
}

// 0x801619F4
// Gets the name of the food manager's object the kitchen hand works for
int fn_801619F4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_8015CD60* hand = fn_hand(a_thread);
    if (hand == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushNewString(hand->unk444);
    return GM_OK;
}

gmFunctionEntry lbl_8039CD6C[] = {
    {"FF_KitchenHand_ScriptStateEnable", fn_801618A4},
    {"FF_KitchenHand_GetManagerName", fn_801619F4},
};

// 0x80161AE0
// Gives the kitchen hand's functions to the scripts
void fn_80161AE0(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039CD6C, 2);
}

// 0x80161B10
// The food manager's part (0 if the kitchen hand hasn't found it yet)
Struct_8016275C* Struct_8015CD60::fn_80161B10() {
    Struct_80021F3C* o = fn_getObject(unk448);
    if (o != 0) {
        return static_cast<Struct_8016275C*>(o->unk34);
    }
    return 0;
}

// 0x80161B74
// Its animations (and how many)
Struct_8001C9D4* Struct_8015CD60::fn_vt54(int* count) {
    *count = 0x11;
    return unk49C;
}
