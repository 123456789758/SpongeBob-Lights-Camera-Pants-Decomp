// Order Up: The end of the food manager (the scripts' functions that read its score, its players'
// names and set how many of an item it keeps) and the waiter's part: the character stands at one of
// four spots, steps between them with the pad's stick (or by itself, for a computer player), takes
// orders by pressing the buttons that answer them, collects and delivers trays, and tells its
// object's script at each step. The file name and the names in it are made up.
// NON-MATCHING: 11 functions
#include "game/minigames/krustykrab/orderup/unk_80165F14.h"
#include "game/unk_ids.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_80093884.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmArrayLib.h"
#include <math.h>
#include <new>
#include <stdlib.h>

extern "C" {
RwMatrix* RwMatrixOptimize(RwMatrix* m, const void* tolerance);
}

// The pad's stick can't be pushed below this (zero)
#pragma explicit_zero_data on
float lbl_804E5A20 = 0.0f;
float lbl_804E5A24 = 0.0f;
#pragma explicit_zero_data off

// Whether a pad's button (as the pad maps it) was pressed this frame
static inline bool fn_pressed(Struct_80029550* pad, int button) {
    // NON-MATCHING: first draft
    unsigned char index = pad->unkC != 0 ? pad->unkC[button] : button;
    int bit = 1 << index;
    return (pad->unk18 & bit) != 0 && (pad->unk14 & bit) == 0;
}

// How far through its animation a is (0 if it isn't playing)
static inline float fn_progress(const Struct_8001C9D4& a) {
    // NON-MATCHING: first draft
    return a.unk4 != 0 ? a.unk4->fn_phase() : 0.0f;
}

// Makes m a turn of angle round its right axis
static inline void fn_setTurnX(Struct_80104D88_Matrix& m, float angle) {
    // NON-MATCHING: first draft
    m.fn_identity();
    float s = sin(angle);
    float c = cos(angle);
    m.unk0.unk10.y = c;
    m.unk0.unk20.z = c;
    m.unk0.unk10.z = s;
    m.unk0.unk20.y = -s;
}

// Turns two components of the axes by the angle with this cosine and sine
static inline void fn_turn(float& a, float& b, float c, float s) {
    // NON-MATCHING: first draft
    float t = a;
    a = t * c + b * -s;
    b = t * s + b * c;
}

// 0x80165F14
Struct_80165F14::~Struct_80165F14() {
}

// 0x80165F98
// Makes a waiter's part for o from its data: the spots and the matrix its trays are carried in
Struct_8002CE84* fn_80165F98(Struct_80021F3C* o, Struct_80165F98_Data* data) {
    // NON-MATCHING: first draft
    Struct_80165F14* w = (Struct_80165F14*)fn_800959F4(sizeof(Struct_80165F14), 0);
    new (w) Struct_80165F14;
    w->fn_vt10(o);
    w->fn_800BEBE8(&data->unk0, true);
    w->unk3E0 = data->unkC4;
    w->unk3D0 = data->unkC8;
    for (int i = 0; i < 4; i++) {
        w->unk3B0[i] = new Struct_80165F98_Spot(data->unkCC[i]);
    }
    w->unk3D4->unk4 = data->unkDC;
    w->unk48C = data->unkE0;
    w->unk3A0 = data->unkE4;
    w->unk3D8 = data->unkE8;

    // The tray's matrix: turned about each of the axes
    RwMatrix& m = w->unk3F0.unk0;
    fn_setTurnX(w->unk3F0, 0.017453292f * data->unkEC);
    float angle = 0.017453292f * data->unkF0;
    float s = sin(angle);
    float c = cos(angle);
    fn_turn(m.unk0.x, m.unk20.x, c, s);
    fn_turn(m.unk0.y, m.unk20.y, c, s);
    fn_turn(m.unk0.z, m.unk20.z, c, s);
    angle = 0.017453292f * data->unkF4;
    s = sin(angle);
    c = cos(angle);
    fn_turn(m.unk0.x, m.unk10.x, c, -s);
    fn_turn(m.unk0.y, m.unk10.y, c, -s);
    fn_turn(m.unk0.z, m.unk10.z, c, -s);
    m.unk30.x = data->unkF8;
    m.unk30.y = data->unkFC;
    m.unk30.z = data->unk100;
    w->unk3C0 = data->unk104;
    w->unk3C4 = data->unk108;
    w->unk3C8 = data->unk10C;
    fn_8016A674(lbl_804E6770);
    return w;
}

// 0x80166380
// Releases it: its spots, its trays and its order are freed
void Struct_80165F14::fn_vt0C() {
    for (int i = 0; i < 4; i++) {
        delete unk3B0[i];
    }
    if (unk3D4 != 0) {
        unk3D4->fn_801623B0();
        delete unk3D4;
    }
    if (unk490 != 0) {
        delete unk490;
    }
    this->~Struct_80165F14();
    fn_80095A24(this);
}

// 0x80166444
// Switches it on: it takes where the objects at its spots are, and lets the pad's cursor rest
bool Struct_80165F14::fn_vt14() {
    // NON-MATCHING: first draft
    bool r = Struct_800BE874::fn_vt14();
    for (int i = 0; i < 4; i++) {
        Struct_80165F98_Spot* spot = unk3B0[i];
        Struct_80021F3C* o = lbl_804E67C8->fn_8005E4E0(spot->unk0);
        if (o != 0) {
            spot->unk10 = Struct_80104D88_Matrix(*RwFrameGetLTM(o->unk6C));
        }
    }
    if (unk148 >= 0) {
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            pad->unk8 = lbl_804E5A20 > -1.0f ? lbl_804E5A20 : -1.0f;
        }
    }
    return r;
}

// Stops its object moving, and puts its frame upright
inline void Struct_80165F14::fn_standUp(Struct_80031DC8* mover) {
    // NON-MATCHING: first draft
    mover->fn_vt64(0);
    mover->fn_vt54(0);
    Struct_80104D88_Matrix m = fn_matrix(fn_object());
    fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&m.unk0), 0);
    RwMatrixOptimize(&m.unk0, 0);
    fn_place(fn_object(), m);
}

// Starts being in a state (one that moves it stands it upright first)
inline void Struct_80165F14::fn_enterState(int next) {
    // NON-MATCHING: first draft
    Struct_80031DC8* mover = fn_object()->unk28;
    if (next != unk39C) {
        switch (next) {
        case 0:
            break;
        case 1:
            fn_standUp(mover);
            break;
        case 3:
            mover->fn_vt64(0x408);
            break;
        case 7:
            unk3EC = 0;
            unk3A8 = 0.0f;
            break;
        default:
            unk3EC = 0;
            break;
        }
        unk39C = next;
    }
}

// Changes its state to next (once it's done starting, if it still is)
inline void Struct_80165F14::fn_changeState(int next) {
    // NON-MATCHING: first draft
    if (next == 2) {
        next = 0;
    }
    if (unk39C == 2) {
        unk3DC = next;
        return;
    }
    fn_enterState(next);
}

// 0x801665F8
// Steps it on by dt: the state it's in steps, and its base's effects too
void Struct_80165F14::fn_vt2C(float dt) {
    switch (unk39C) {
    case 0:
        fn_80166958(dt);
        break;
    case 1:
        fn_80167038(dt);
        break;
    case 2: {
        // Waits for the manager's object to be there, and then takes the state it's been given
        unk68.fn_8001CE00(fn_object()->unk30);
        unk498[0].unkC = 1.0f;
        unk68.fn_8001CE54();
        Struct_80021F3C* target = fn_object()->unk50->fn_8005E4E0(unk3E0);
        if (target != 0 && target->fn_vt44() == 0x4DU) {
            Struct_8016275C* mgr = static_cast<Struct_8016275C*>(target->unk34);
            if (mgr != 0 && mgr->unk48) {
                unk3E4 = target->unk58;
                Struct_80026CAC h = fn_object()->unk58;
                mgr->fn_80163100(&h);
                unk3D4->unk8 = 3;
                int extra = (int)(2.0f * fn_800BF968(0, false, unk150));
                unk48C += extra;
                unk3A0 = unk3A0 * (1.0f + fn_800BF968(1, false, unk150));
                unk3A4 = fn_800BF968(2, true, unk150);
                int next = unk3DC;
                if (next == 2) {
                    next = 0;
                }
                fn_enterState(next);
            }
        }
        break;
    }
    case 3:
        fn_80167524(dt);
        break;
    case 4:
        fn_80167820(dt);
        break;
    case 5:
        fn_80167C10(dt);
        break;
    case 6:
        fn_80168080(dt);
        break;
    case 7:
        fn_801684A8(dt);
        break;
    case 8:
        fn_80168F64(dt);
        break;
    }
    fn_vt70(dt);
}

// 0x80166958
// Its state at a spot with nothing to do: reads the pad (steps to the next spot with the stick,
// and presses the buttons that answer an order), or for a computer player, goes where it should
void Struct_80165F14::fn_80166958(float dt) {
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anims = o->unk30;
    Struct_80031DC8* mover = o->unk28;
    if (unk148 >= 0) {
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            float stick = pad->fn_80029FFC(0) / 127.0f;
            float dir;
            if (fabsf(stick) > 0.5f) {
                if (!unk434) {
                    unk434 = true;
                    dir = stick < 0.0f ? -1.0f : 1.0f;
                } else {
                    dir = 0.0f;
                }
            } else {
                dir = 0.0f;
                unk434 = false;
            }
            if (fabsf(dir) > 0.5f) {
                if (dir > 0.0f) {
                    fn_801698FC(false);
                } else {
                    fn_801698FC(true);
                }
            }
            if (unk430 == 0 && unk490 != 0) {
                fn_80169C4C();
                bool pressed = false;
                if (fn_pressed(pad, 0x43)) {
                    pressed = true;
                    unk460[unk488] = 0x43;
                }
                if (fn_pressed(pad, 0x45)) {
                    pressed = true;
                    unk460[unk488] = 0x45;
                }
                if (fn_pressed(pad, 0x47)) {
                    pressed = true;
                    unk460[unk488] = 0x47;
                }
                if (pressed) {
                    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                    if (script != 0 && gmCallScript::BeginObject("OnOrderKeyPress", &script->unk18,
                                                                  script->fn_8004724C(), true)) {
                        gmCallScript::Thread()->m_user = (int)o;
                        gmCallScript::AddParamInt(fn_80169E3C(unk460[unk488]));
                        gmCallScript::End();
                    }
                    unk488++;
                    fn_80169430(unk430);
                }
            } else {
                if (fn_pressed(pad, 0x43)) {
                    fn_80169430(unk430);
                }
            }
        } else {
            mover->fn_vt54(0);
        }
    } else {
        fn_80166EE0();
    }
    int trays = unk3D4->unkC.unk4;
    unk68.fn_8001CE00(anims);
    unk498[trays != 0].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x80166EE0
// What a computer player does at a spot: heads for where it has something to do
void Struct_80165F14::fn_80166EE0() {
    // NON-MATCHING: first draft
    if (unk3AC >= 0) {
        if (unk3AC == unk430) {
            if (unk430 == 0 && unk490 != 0) {
                fn_80169C4C();
            }
            fn_80169430(unk430);
            unk3AC = -1;
            return;
        }
        if (unk3AC < unk430) {
            fn_801698FC(true);
            return;
        }
        fn_801698FC(false);
        return;
    }
    if (unk490 != 0) {
        unk3AC = 0;
        return;
    }
    if (unk3D4->unkC.unk4 != 0) {
        Struct_8016275C* mgr = fn_8016A6A4();
        if (mgr != 0) {
            int spot = mgr->fn_80163D98(unk3D4->unkC.unk0[0]->unkC);
            if (unk3D4->unkC.unk0[0]->fn_80161FC4(mgr->fn_80165060(spot, false)) != -1) {
                unk3AC = spot + 1;
            }
        }
    } else {
        Struct_8016275C* mgr = fn_8016A6A4();
        if (mgr != 0) {
            int spot = mgr->fn_80163DE8();
            if (spot >= 0) {
                unk3AC = spot + 1;
                return;
            }
            if (mgr->unk70->unkC.unk4 != 0) {
                unk3AC = 0;
            }
        }
    }
}

// 0x80167038
// Its state while it steps to a spot: when it gets there it tells the script, and it waits for
// its next step
void Struct_80165F14::fn_80167038(float dt) {
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anims = o->unk30;
    if (unk3EC == 0) {
        if (unk494) {
            unk494 = false;
            if (unk430 == 1) {
                unk3EC++;
                Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                if (script != 0 && gmCallScript::BeginObject("OnScriptStateMoveDone", &script->unk18,
                                                              script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)o;
                    gmCallScript::End();
                }
            } else {
                Struct_80007C74 from(o->unk6C->unk10.unk30);
                Struct_80007C74 to(unk3B0[1]->unk10.unk0.unk30);
                fn_800C21E4(&from, &to, unk3C0, unk3C8, unk3C4);
            }
        } else if (fn_800C222C(dt)) {
            Struct_80165F98_Spot* spot = unk3B0[1];
            fn_place(o, spot->unk10);
            unk3EC++;
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0 && gmCallScript::BeginObject("OnScriptStateMoveDone", &script->unk18,
                                                          script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::End();
            }
        }
    }
    unk68.fn_8001CE00(anims);
    unk498[0].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x80167524
// Its state while it moves between spots: when the move is done it's put at the spot, and the
// script hears about it
void Struct_80165F14::fn_80167524(float dt) {
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anims = o->unk30;
    if (fn_800C222C(dt)) {
        Struct_80165F98_Spot* spot = unk3B0[unk430];
        fn_place(o, spot->unk10);
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
        if (script != 0 && gmCallScript::BeginObject("OnFinishMove", &script->unk18,
                                                      script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::AddParamInt(unk430);
            gmCallScript::End();
        }
        if (unk39C != 1) {
            fn_changeState(0);
        }
    }
    unk68.fn_8001CE00(anims);
    unk498[unk3D4->unkC.unk4 != 0].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x80167820
// Its state while it hands a tray over: halfway through the animation the tray's put on the
// order, and the script hears about it
void Struct_80165F14::fn_80167820(float dt) {
    // NON-MATCHING: first draft
    unk68.fn_8001CE00(fn_object()->unk30);
    if (unk3EC == 0) {
        if (fn_progress(unk498[4]) > 0.5f) {
            unk3EC++;
            Struct_80161FC4* tray = unk3D4->unkC.unk0[0];
            Struct_8016275C* mgr = fn_8016A6A4();
            if (mgr != 0) {
                if (tray->fn_80161FC4(mgr->fn_80165060(unk3E8, false)) == 0) {
                    Struct_80161FC4* done = unk3D4->fn_801626C4();
                    Struct_80021F3C* tray_o = fn_getObject(done->unk14);
                    if (tray_o != 0) {
                        tray_o->unk3C->fn_8002D3D4();
                        mgr->fn_80164534(done, unk3E8);
                        Struct_80021F3C* o = fn_object();
                        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                        if (script != 0 && gmCallScript::BeginObject("OnGiveTray", &script->unk18,
                                                                      script->fn_8004724C(), true)) {
                            gmCallScript::Thread()->m_user = (int)o;
                            gmCallScript::AddParamInt(unk3E8 + 1);
                            gmCallScript::End();
                        }
                    }
                } else {
                    fn_changeState(0);
                }
            }
        }
    } else {
        if (fn_progress(unk498[4]) > 0.9f) {
            unk498[0].unkC = 1.0f;
            fn_changeState(0);
        }
    }
    unk498[4].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x80167C10
// Its state while it collects a dirty tray: halfway through the animation the tray's picked up and
// put in its hands, and the script hears about it
void Struct_80165F14::fn_80167C10(float dt) {
    // NON-MATCHING: first draft
    unk68.fn_8001CE00(fn_object()->unk30);
    if (unk3EC == 0) {
        if (fn_progress(unk498[3]) > 0.5f) {
            unk3EC++;
            Struct_8016275C* mgr = fn_8016A6A4();
            if (mgr != 0) {
                Struct_80161FC4* tray = mgr->fn_801644F4(unk3E8);
                if (tray != 0) {
                    unk3D4->fn_801624C4(tray);
                    Struct_80021F3C* tray_o = fn_getObject(tray->unk14);
                    if (tray_o != 0) {
                        Struct_80021F3C* o = fn_object();
                        Struct_80104D88_Matrix m = unk3F0;
                        o->fn_80022E30()->fn_8002D88C(unk3D8, &m.unk0);
                        fn_place(tray_o, m);
                        Struct_8002CF54* child = tray_o->fn_80022E30();
                        o->fn_80022E30()->fn_8002D240(child, unk3D8);
                        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                        if (script != 0 && gmCallScript::BeginObject("OnGetDirtyTray", &script->unk18,
                                                                      script->fn_8004724C(), true)) {
                            gmCallScript::Thread()->m_user = (int)o;
                            gmCallScript::AddParamInt(unk3E8 + 1);
                            gmCallScript::End();
                        }
                    }
                }
            }
        }
    } else {
        if (fn_progress(unk498[3]) > 0.9f) {
            unk498[1].unkC = 1.0f;
            fn_changeState(0);
        }
    }
    unk498[3].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x80168080
// Its state while it collects a food tray: the same, with the manager's next food tray
void Struct_80165F14::fn_80168080(float dt) {
    // NON-MATCHING: first draft
    unk68.fn_8001CE00(fn_object()->unk30);
    if (unk3EC == 0) {
        if (fn_progress(unk498[7]) > 0.5f) {
            unk3EC++;
            Struct_8016275C* mgr = fn_8016A6A4();
            if (mgr != 0) {
                Struct_80161FC4* tray = mgr->fn_80164054();
                if (tray != 0) {
                    unk3D4->fn_801624C4(tray);
                    Struct_80021F3C* tray_o = fn_getObject(tray->unk14);
                    if (tray_o != 0) {
                        Struct_80021F3C* o = fn_object();
                        Struct_80104D88_Matrix m = unk3F0;
                        o->fn_80022E30()->fn_8002D88C(unk3D8, &m.unk0);
                        fn_place(tray_o, m);
                        Struct_8002CF54* child = tray_o->fn_80022E30();
                        o->fn_80022E30()->fn_8002D240(child, unk3D8);
                        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                        if (script != 0 && gmCallScript::BeginObject("OnGetFoodTray", &script->unk18,
                                                                      script->fn_8004724C(), true)) {
                            gmCallScript::Thread()->m_user = (int)o;
                            gmCallScript::End();
                        }
                    }
                }
            }
        }
    } else {
        if (fn_progress(unk498[7]) > 0.9f) {
            unk498[1].unkC = 1.0f;
            fn_changeState(0);
        }
    }
    unk498[7].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x801684A8
// Its state while it takes an order from the counter: the buttons it has to press are asked for
// (a human player presses them, a computer player presses them with the odds it's given), and
// when they answer the order it's taken
void Struct_80165F14::fn_801684A8(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (unk3EC == 0) {
        bool pressed = false;
        if (unk148 >= 0) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            if (pad != 0) {
                if (fn_pressed(pad, 0x48)) {
                    fn_changeState(0);
                    if (script != 0 && gmCallScript::BeginObject("OnCancelKey", &script->unk18,
                                                                  script->fn_8004724C(), true)) {
                        gmCallScript::Thread()->m_user = (int)o;
                        gmCallScript::End();
                    }
                }
                if (fn_pressed(pad, 0x43)) {
                    pressed = true;
                    unk460[unk488] = 0x43;
                }
                if (fn_pressed(pad, 0x45)) {
                    pressed = true;
                    unk460[unk488] = 0x45;
                }
                if (fn_pressed(pad, 0x47)) {
                    pressed = true;
                    unk460[unk488] = 0x47;
                }
            }
        } else {
            unk3A8 += dt;
            if (unk3A8 >= unk3A0) {
                pressed = true;
                unk3A8 = 0.0f;
                if (unk488 == 0) {
                    if ((fn_randRange(0.0f, 1.0f)) < unk3A4) {
                        if (unk438[unk488] == 0x43) {
                            unk460[unk488] = 0x45;
                        } else {
                            unk460[unk488] = 0x43;
                        }
                    } else {
                        unk460[unk488] = unk438[unk488];
                    }
                } else {
                    unk460[unk488] = unk438[unk488];
                }
            }
        }
        if (pressed) {
            if (script != 0 && gmCallScript::BeginObject("OnOrderKeyPress", &script->unk18,
                                                          script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::AddParamInt(fn_80169E3C(unk460[unk488]));
                gmCallScript::End();
            }
            unk488++;
        }
        if (unk488 == unk48C) {
            bool right = true;
            if (!fn_80169C84()) {
                right = false;
                delete unk490;
                unk490 = 0;
                fn_changeState(0);
            } else {
                unk3EC++;
            }
            if (script != 0 && gmCallScript::BeginObject("OnOrderFinish", &script->unk18,
                                                          script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::AddParamInt(right);
                gmCallScript::End();
            }
        }
        unk68.fn_8001CE00(fn_object()->unk30);
        unk498[9].unkC = 1.0f;
        unk68.fn_8001CE54();
        return;
    }
    unk68.fn_8001CE00(o->unk30);
    if (unk3EC == 1) {
        if (fn_progress(unk498[6]) > 0.5f) {
            unk3EC++;
            Struct_8016275C* mgr = fn_8016A6A4();
            if (mgr != 0) {
                mgr->fn_80165120(unk490);
            } else {
                delete unk490;
            }
            unk490 = 0;
        }
    } else {
        if (fn_progress(unk498[6]) > 0.9f) {
            unk498[0].unkC = 1.0f;
            fn_changeState(0);
        }
    }
    unk498[6].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x80168F64
// Its state while it takes an order from a customer's spot: it asks the manager for the order,
// makes up the buttons that answer it, and the script is told what they are
void Struct_80165F14::fn_80168F64(float dt) {
    // NON-MATCHING: first draft
    unk68.fn_8001CE00(fn_object()->unk30);
    if (unk3EC == 0) {
        if (unk3D4 != 0 && unk3D4->unkC.unk4 == 0 && fn_8016A6A4() != 0) {
            Struct_80165060_Order* order = fn_8016A6A4()->fn_80165060(unk3E8, true);
            if (order == 0) {
                fn_changeState(0);
            } else {
                if (unk490 == 0) {
                    unk490 = new Struct_80165060_Order(*order);
                    fn_80169CBC();
                }
                Struct_80021F3C* o = fn_object();
                Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                if (script != 0 && gmCallScript::BeginObject("OnTakeOrder", &script->unk18,
                                                              script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)o;
                    gmCallScript::AddParamInt(unk3E8);
                    gmCallScript::AddParamInt(unk490->unkC);
                    gmUserArray* colours = gmUserArray_Create(gmCallScript::Thread()->GetMachine(), unk48C);
                    for (int i = 0; i < unk48C; i++) {
                        gmVariable v;
                        v.SetInt(fn_80169E3C(unk438[i]));
                        colours->SetAt(i, v);
                    }
                    gmCallScript::AddParamUser(colours, GM_ARRAY);
                    gmCallScript::End();
                }
            }
        }
        unk498[8].unkC = 1.0f;
        unk3EC++;
    } else if (unk3EC == 1) {
        if (fn_progress(unk498[8]) > 0.9f) {
            unk498[0].unkC = 1.0f;
            fn_changeState(0);
        }
        unk498[8].unkC = 1.0f;
    }
    unk68.fn_8001CE54();
}

// 0x80169430
// Reacts to the spot it's at: finds the state that has something to do there (taking the
// customer's order or the counter's trays at the first spot, handing a tray over or taking an
// order at the others) and goes to it, or tells the script it has nothing to do
void Struct_80165F14::fn_80169430(int spot) {
    // NON-MATCHING: first draft
    bool change = false;
    int next = 0;
    if (spot == 0) {
        if (unk490 != 0) {
            change = true;
            next = 7;
        } else if (unk3D4 != 0 && unk3D4->unkC.unk4 == 0) {
            Struct_8016275C* mgr = fn_8016A6A4();
            if (mgr != 0 && mgr->unk70->unkC.unk4 != 0) {
                change = true;
                next = 6;
            }
        }
    } else {
        int i = spot - 1;
        Struct_8016275C* mgr = fn_8016A6A4();
        if (mgr != 0 && unk3D4 != 0) {
            if (unk3D4->unkC.unk4 != 0) {
                if (mgr->fn_80163C34(i, unk3D4->unkC.unk0[0])) {
                    unk3E8 = i;
                    next = 4;
                    change = true;
                }
            } else if ((unk490 == 0 && mgr->fn_80163C34(i, 0)) ||
                       (unk490 != 0 && i == mgr->fn_80163D98(unk490->unkC))) {
                unk3E8 = i;
                change = true;
                next = 8;
            }
        }
    }
    if (change) {
        fn_changeState(next);
    } else {
        Struct_80021F3C* o = fn_object();
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
        if (script != 0 && gmCallScript::BeginObject("OnWrongState", &script->unk18,
                                                      script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::End();
        }
    }
}

// 0x801698FC
// Steps to the spot on its left (or right): it heads there, and the script hears about it
void Struct_80165F14::fn_801698FC(bool left) {
    // NON-MATCHING: first draft
    if ((!left || unk430 != 0) && (left || unk430 != 3)) {
        unk3CC = unk430;
        int from = unk430;
        if (left) {
            unk430--;
        } else {
            unk430++;
        }
        Struct_80007C74 a(unk3B0[from]->unk10.unk0.unk30);
        Struct_80007C74 b(unk3B0[unk430]->unk10.unk0.unk30);
        fn_800C21E4(&a, &b, unk3C0, unk3C8, unk3C4);
        Struct_80021F3C* o = fn_object();
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
        if (script != 0 && gmCallScript::BeginObject("OnStartMove", &script->unk18,
                                                      script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::AddParamInt(from);
            gmCallScript::End();
        }
        fn_changeState(3);
    }
}

// 0x80169C4C
// Forgets the buttons it's pressed
void Struct_80165F14::fn_80169C4C() {
    unk488 = 0;
    for (int i = 0; i < 10; i++) {
        unk460[i] = -1;
    }
}

// 0x80169C84
// Whether the buttons pressed are the ones the order needs
bool Struct_80165F14::fn_80169C84() {
    for (int i = 0; i < unk48C; i++) {
        if (unk460[i] != unk438[i]) {
            return false;
        }
    }
    return true;
}

// 0x80169CBC
// Gives the order a random button for each of its steps
void Struct_80165F14::fn_80169CBC() {
    int i;
    for (i = 0; i < unk48C; i++) {
        float r = fn_randRange(0.0f, 1.0f);
        if (r < 0.33f) {
            unk438[i] = 0x43;
        } else if (r < 0.66f) {
            unk438[i] = 0x45;
        } else {
            unk438[i] = 0x47;
        }
    }
    for (; i < 10; i++) {
        unk438[i] = -1;
    }
}

// 0x80169E3C
// The number the script knows a button by
int Struct_80165F14::fn_80169E3C(int button) {
    int number = -1;
    switch (button) {
    case 0x43:
        number = 1;
        break;
    case 0x45:
        number = 2;
        break;
    case 0x47:
        number = 3;
        break;
    }
    return number;
}

// 0x80169E7C
// Names its animations, and what blends them
void Struct_80165F14::fn_vt58() {
    unk498[0].unk14 = 2;
    unk498[0].unk28 = "Idle";
    unk498[1].unk14 = 2;
    unk498[1].unk28 = "TrayIdle";
    unk498[2].unk14 = 8;
    unk498[2].unk28 = "TrayThrow";
    unk498[2].unk20 = 0.05f;
    unk498[3].unk14 = 8;
    unk498[3].unk28 = "TrayCollect";
    unk498[3].unk20 = 0.05f;
    unk498[4].unk14 = 8;
    unk498[4].unk28 = "TrayDeliver";
    unk498[4].unk20 = 0.05f;
    unk498[5].unk14 = 8;
    unk498[5].unk28 = "TrayReturn";
    unk498[5].unk20 = 0.05f;
    unk498[6].unk14 = 8;
    unk498[6].unk28 = "OrderAdd";
    unk498[6].unk20 = 0.05f;
    unk498[7].unk14 = 8;
    unk498[7].unk28 = "OrderCollect";
    unk498[7].unk20 = 0.05f;
    unk498[8].unk14 = 8;
    unk498[8].unk28 = "OrderTake";
    unk498[8].unk20 = 0.05f;
    unk498[9].unk14 = 2;
    unk498[9].unk28 = "OrderTakeIdle";
}

// The waiter's part of the object a script's function was called on (0 if it isn't a waiter)
static inline Struct_80165F14* fn_waiter(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return 0;
    }
    return o->fn_vt44() != 0x4CU ? 0 : static_cast<Struct_80165F14*>(o->unk34);
}

// 0x80169FF4
// Switches the waiter's states on (or off, and it goes back to waiting); a second number says
// whether it's to wait to be told it's moved
int fn_80169FF4(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    Struct_80165F14* w = fn_waiter(a_thread);
    if (w == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(on, 0);
    int flag = a_thread->ParamInt(1, 0);
    if (on == 0) {
        w->fn_changeState(0);
    } else {
        if (flag == 1) {
            w->unk494 = true;
            w->unk3EC = 0;
        } else {
            w->unk494 = false;
            w->unk3EC = 1;
        }
        w->fn_changeState(1);
    }
    return GM_OK;
}

// 0x8016A28C
// Gets the name of the manager's object
int fn_8016A28C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80165F14* w = fn_waiter(a_thread);
    if (w == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushNewString(w->unk3E0);
    return GM_OK;
}

// 0x8016A378
// Sets how many buttons an order has
int fn_8016A378(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_80165F14* w = fn_waiter(a_thread);
    if (w == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(length, 0);
    w->unk48C = length;
    return GM_OK;
}

// 0x8016A450
// Gets how many buttons an order has
int fn_8016A450(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80165F14* w = fn_waiter(a_thread);
    if (w == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(w->unk48C);
    return GM_OK;
}

// 0x8016A530
// Gets the colour of the tray on top of the ones the waiter carries (-1 if it carries none)
int fn_8016A530(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80165F14* w = fn_waiter(a_thread);
    if (w == 0) {
        return GM_EXCEPTION;
    }
    if (w->unk3D4 != 0 && w->unk3D4->unkC.unk4 != 0) {
        Struct_80161FC4* tray = w->unk3D4->unkC.unk0[0];
        if (tray != 0) {
            a_thread->PushInt(tray->unkC);
            return GM_OK;
        }
    }
    a_thread->PushInt(-1);
    return GM_OK;
}

gmFunctionEntry lbl_8039CF8C[] = {
    {"FF_Waiter_ScriptStateEnable", fn_80169FF4},
    {"FF_Waiter_GetManagerName", fn_8016A28C},
    {"FF_Waiter_SetComboLength", fn_8016A378},
    {"FF_Waiter_GetComboLength", fn_8016A450},
    {"FF_Waiter_GetTrayColour", fn_8016A530},
};

// 0x8016A674
// Registers the scripts' functions for the waiter (on the game objects' type)
void fn_8016A674(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039CF8C, 5);
}

// 0x8016A6A4
// The manager's part (0 if its object is gone)
Struct_8016275C* Struct_80165F14::fn_8016A6A4() {
    Struct_80021F3C* o = fn_getObject(unk3E4);
    if (o != 0) {
        return static_cast<Struct_8016275C*>(o->unk34);
    }
    return 0;
}

// 0x8016A708
// Its animations (and how many)
Struct_8001C9D4* Struct_80165F14::fn_vt54(int* count) {
    *count = 10;
    return unk498;
}
