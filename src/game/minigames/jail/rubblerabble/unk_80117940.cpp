// Rubble Rabble: The characters' behaviour part (the one the object of type 0x3D keeps): it steers
// a character by the pad, or moves it towards the conveyer's rocks when it's the computer's, plays
// the animation for how it's going (idle, walk, run, turn, swing the pick, choke, pull the lever)
// and tells the script when it starts and stops moving. With it are its script function
// RR_Player_SetScriptedState and a function that splits a string at a separator. The file name and
// the names in it are made up.
// NON-MATCHING: 4 functions
#include "game/minigames/jail/rubblerabble/unk_80117940.h"
#include "game/minigames/jail/rubblerabble/unk_8011BED4.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "engine/math/unk_80007C74.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/camera/unk_80023FF8.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <new>
#include <math.h>

// The pad's buttons the characters swing their pick with
enum {
    BUTTON_SWING_A = 0x49,
    BUTTON_SWING_B = 0x4A,
    BUTTON_SWING_C = 0x4B,
    BUTTON_SWING_D = 0x4C
};

// The vector's default constructor, inline here (the target never calls it)
inline Struct_80007C74::Struct_80007C74() {}

// How far through its animation a (0 if it isn't playing)
static inline float fn_progress(const Struct_8001C9D4* a) {
    // NON-MATCHING: first draft
    if (a->unk4 != 0) {
        return a->unk4->fn_phase();
    }
    return 0.0f;
}

// Makes a play at speed (if it's playing)
static inline void fn_setSpeed(const Struct_8001C9D4* a, float speed) {
    // NON-MATCHING: first draft
    if (a->unk4 != 0) {
        a->unk4->unk2C = speed;
    }
}

// Whether the pad's button was pressed this frame (through its button map, if it has one)
static inline bool fn_pressed(const Struct_80029550* pad, int button) {
    // NON-MATCHING: first draft
    unsigned char bit = pad->unkC != 0 ? pad->unkC[button] : button;
    bool pressed = false;
    if ((pad->unk18 & (1 << bit)) != 0 && (pad->unk14 & (1 << bit)) == 0) {
        pressed = true;
    }
    return pressed;
}

static inline void fn_getPosition(Struct_80021F3C* o, Struct_80007C74& out) {
    // NON-MATCHING: first draft
    const RwV3d& pos = o->unk6C->unk10.unk30;
    out.x = pos.x;
    out.y = pos.y;
    out.z = pos.z;
}

static inline void fn_getPos(const Struct_80104D88_Matrix& m, Struct_80007C74& pos) {
    // NON-MATCHING: first draft
    pos.x = m.unk0.unk30.x;
    pos.y = m.unk0.unk30.y;
    pos.z = m.unk0.unk30.z;
}

// The characters' part of the object (0 if it isn't one)
static inline Struct_80117AE0* fn_player(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    if (o != 0 && (unsigned int)o->fn_vt44() == 0x3D) {
        return (Struct_80117AE0*)o->unk34;
    }
    return 0;
}

// 0x80117940
// Splits text at each sep and adds the pieces to out
void fn_80117940(Struct_8009A2A8 text, Struct_8004C728* out, const char* sep) {
    Struct_8009A2A8 piece;
    Struct_8009A2A8 rest = text;
    while (true) {
        int at = rest.fn_8009B408(sep);
        if (at > -1) {
            piece = rest.fn_8009AC64(at);
            out->fn_add(piece);
            if (rest.fn_length() < at + 1) {
                break;
            }
            rest = rest.fn_8009AD08(rest.fn_length() - (at + 1));
        } else {
            if (rest.fn_length() > 0) {
                piece = rest;
                out->fn_add(piece);
            }
            break;
        }
    }
}

// The characters' behaviour part

// 0x80117AE0
Struct_80117AE0::~Struct_80117AE0() {}

// 0x80117B64
// Makes the behaviour part for o from its data
Struct_80117AE0* fn_80117B64(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_80117AE0* p = (Struct_80117AE0*)fn_800959F4(sizeof(Struct_80117AE0), 0);
    new (p) Struct_80117AE0;
    p->fn_vt10(o);
    Struct_80117B64_Data* d = (Struct_80117B64_Data*)data;
    p->fn_800BEBE8(d, true);
    p->unk39C = 0;
    p->unk5C0.unk0 = d->unkC4;
    p->unk5C0.unk4 = d->unkC8;
    p->unk5C0.unk8 = d->unkCC;
    p->unk5C0.unk1C = 1.0f;
    p->unk3A0.unk8[0] = d->unkD0[0];
    p->unk3A0.unk8[1] = d->unkD0[1];
    p->unk3A0.unk8[2] = d->unkD0[2];
    p->unk3A0.unk8[3] = d->unkD0[3];
    p->unk3A0.unk6C = d->unkE4;
    p->unk3A0.unk20 = fn_matrix(o);
    fn_getPos(p->unk3A0.unk20, p->unk5C0.unk10);
    p->unk3A0.unk1C = d->unkE0;
    p->unk5F4.unkC = d->unkE8;
    fn_8011B534(lbl_804E6770);
    return p;
}

// 0x80117DF8
// Releases it
void Struct_80117AE0::fn_vt0C() {
    this->~Struct_80117AE0();
    fn_80095A24(this);
}

// 0x80117E3C
// Switches it on: finds the two markers it stays between and the conveyer it works with
bool Struct_80117AE0::fn_vt14() {
    Struct_800BE874::fn_vt14();
    Struct_80021F3C* a = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk5C0.unk0);
    Struct_80021F3C* b = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk5C0.unk4);
    if (a != 0 && b != 0) {
        Struct_80007C74 pa = fn_position(a);
        Struct_80007C74 pb = fn_position(b);
        unk5C0.unk10 = (pa + pb) * 0.5f;
        unk5C0.unk1C = unk5C0.unk10.x - pa.x;
    }
    Struct_80021F3C* c = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk5C0.unk8);
    if (c != 0 && (unsigned int)c->fn_vt44() == 0x3E) {
        unk5C0.unkC = c;
        Struct_8011BED4* belt = (Struct_8011BED4*)c->unk34;
        if (belt != 0) {
            belt->fn_8011C440(Struct_80023F8C::unk4);
        }
    }
    return true;
}

// 0x80117F58
// Puts it in a state (0 pad, 1 scripted, 2 swing, 3 choke, 4 lever), taking the one it was in out
void Struct_80117AE0::fn_80117F58(int state) {
    if (state == unk39C) {
        return;
    }
    switch (unk39C) {
    case 0:
        break;
    case 1: {
        Struct_800331EC* mover = static_cast<Struct_800331EC*>(Struct_80023F8C::unk4->unk28);
        mover->fn_vt64(0x409);
        mover->fn_vt98(0.0f);
        mover->fn_vt54(0);
        break;
    }
    default:
        break;
    }
    switch (state) {
    case 0:
        break;
    case 1: {
        Struct_800331EC* mover = static_cast<Struct_800331EC*>(Struct_80023F8C::unk4->unk28);
        mover->fn_vt64(0x400);
        float speed = unk410[2].unk0 != 0 ? unk410[2].unk0->unk14 : 0.0f;
        mover->fn_vt98(speed);
        mover->fn_vt54(0);
        if (unk5E0.unk11) {
            unk5E0.unk11 = false;
            {
                Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
                if (gmCallScript::BeginObject("OnStopMoving", &script->unk18, script->fn_8004724C(), false)) {
                    gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                    gmCallScript::End();
                }
            }
        }
        break;
    }
    case 2:
        unk3A0.unk0 = 0;
        break;
    case 4:
        unk3A0.unk60 = 0;
        break;
    case 3:
        unk3A0.unk64 = 0;
        break;
    }
    unk39C = state;
}

// 0x801182A8
// Steps it on by dt
void Struct_80117AE0::fn_vt2C(float dt) {
    switch (unk39C) {
    case 0:
        fn_8011832C(dt);
        break;
    default:
        fn_80119244();
        break;
    case 2:
        fn_801192AC();
        break;
    case 3:
        fn_80119D24();
        break;
    case 4:
        fn_801196F4();
        break;
    }
    fn_8011A3C4();
}

// 0x8011832C
// Moves it from the pad (the camera's view gives which way is forward), and sets the animations
void Struct_80117AE0::fn_8011832C(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    Struct_8001DA18* effects = (Struct_8001DA18*)o->unk30;
    fn_800BF8D8(&unk410[2]);
    if (unk148 >= 0) {
        Struct_8010BFDC* view = lbl_804E6A20->fn_get(unk14C);
        Struct_80023FF8* camera = view != 0 ? view->fn_8010C1A0() : 0;
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            float x = pad->fn_80029FFC(0) / 127.0f;
            float y = pad->fn_80029FFC(1) / 127.0f;
            if (camera != 0) {
                // The stick's step, along the camera's forward and right (kept flat)
                RwMatrix* ltm = RwFrameGetLTM(camera->unk6C);
                Struct_80007C74 forward(ltm->unk20.x, 0.0f, ltm->unk20.z);
                Struct_80007C74 right(ltm->unk0.x, 0.0f, ltm->unk0.z);
                Struct_80007C74 step(0.0f, 0.0f, 0.0f);
                fn_normalize(forward);
                step += forward * -y;
                fn_normalize(right);
                step += right * -x;
                step *= unk144;
                float scale = unk68.unkD4;
                step.z = 0.0f;
                float speed = scale * sqrtf(step.fn_lengthSq());
                float most = unk144 * scale;
                if (speed > most) {
                    speed = most;
                }
                if (speed < unk144 / 10.0f) {
                    speed = 0.0f;
                }
                fn_normalize(step);
                float px = o->unk6C->unk10.unk30.x;
                mover->fn_vt98(speed);
                if (speed > 0.000001f) {
                    if (!unk5E0.unk11) {
                        unk5E0.unk11 = true;
                        {
                            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                            if (gmCallScript::BeginObject("OnStartMoving", &script->unk18, script->fn_8004724C(), false)) {
                                gmCallScript::Thread()->m_user = (int)o;
                                gmCallScript::End();
                            }
                        }
                    }
                    fn_normalize(step);
                    unk5E0.unk0 = speed;
                    unk5E0.unk4 = step;
                    step *= unk5E0.unk0 * dt;
                    step.y = 0.0f;
                    // Keeps it between the markers
                    float over = (px + step.x) - unk5C0.unk10.x;
                    if (over > unk5C0.unk1C) {
                        step.x -= over - unk5C0.unk1C;
                    } else if (over < -unk5C0.unk1C) {
                        step.x += fabsf(over) - unk5C0.unk1C;
                    }
                    mover->fn_vt118(&step, true);
                } else if (fabsf(unk5E0.unk0) > 0.000001f) {
                    if (!unk5E0.unk10) {
                        unk5E0.unk0 = 0.0f;
                    } else {
                        step = unk5E0.unk4 * unk144 * dt;
                        step.y = 0.0f;
                        mover->fn_vt118(&step, true);
                    }
                } else if (unk5E0.unk11) {
                    unk5E0.unk11 = false;
                    {
                        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                        if (gmCallScript::BeginObject("OnStopMoving", &script->unk18, script->fn_8004724C(), false)) {
                            gmCallScript::Thread()->m_user = (int)o;
                            gmCallScript::End();
                        }
                    }
                }
                step = Struct_80007C74(0.0f, 0.0f, 1.0f);
                mover->fn_vt8C(&step);
                mover->fn_vt54(2);
            }
            if (!unk5E0.unk10) {
                if (fn_pressed(pad, BUTTON_SWING_A) || fn_pressed(pad, BUTTON_SWING_B) ||
                    fn_pressed(pad, BUTTON_SWING_C) || fn_pressed(pad, BUTTON_SWING_D)) {
                    fn_80117F58(2);
                }
            }
        } else {
            mover->fn_vt54(0);
        }
        unk68.fn_8001CE00(effects);
        fn_8011A1A4(mover, effects);
        unk68.fn_8001CE54();
        return;
    }
    fn_8011A704(dt);
    unk68.fn_8001CE00(effects);
    fn_8011A1A4(mover, effects);
    unk68.fn_8001CE54();
}

// 0x80119244
// Plays the animations (the scripted state has no animation of its own)
void Struct_80117AE0::fn_80119244() {
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_8001DA18* effects = (Struct_8001DA18*)o->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    unk68.fn_8001CE00(effects);
    fn_8011A1A4(mover, effects);
    unk68.fn_8001CE54();
}

// 0x801192AC
// The swing state: it plays the swing animation and, near the end of the swing, the conveyer's rock
// gets hit
void Struct_80117AE0::fn_801192AC() {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_8001DA18* effects = (Struct_8001DA18*)o->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    Struct_80021F3C* conveyer = fn_getObject(unk5C0.unkC);
    Struct_8011BED4* belt = 0;
    if (conveyer != 0 && (unsigned int)conveyer->fn_vt44() == 0x3E) {
        belt = (Struct_8011BED4*)conveyer->unk34;
    }
    switch (unk3A0.unk0) {
    case 0:
        if (belt != 0 && belt->fn_8011F618(o)) {
            fn_80117F58(4);
            break;
        }
        unk3A0.unk4 = 3;
        unk3A0.unk18 = &unk410[4];
        fn_setPos(unk3A0.unk20, fn_position(o));
        fn_place(o, unk3A0.unk20);
        mover->fn_vt54(0);
        mover->fn_vtB0(0.0f);
        unk68.fn_8001CE00(effects);
        unk68.fn_8001D09C(0.01f);
        unk3A0.unk18->unkC = 1.0f;
        fn_setSpeed(unk3A0.unk18, unk3A0.unk1C);
        unk68.fn_8001CE54();
        unk3A0.unk0 = 1;
        {
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (gmCallScript::BeginObject("OnSwingPick", &script->unk18, script->fn_8004724C(), false)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::End();
            }
        }
        break;
    case 1:
        if (fn_progress(unk3A0.unk18) > unk3A0.unk8[unk3A0.unk4]) {
            if (belt != 0) {
                belt->fn_8011EC18(o, fn_800BF968(0, false, unk150));
            }
            unk3A0.unk0 = 2;
        }
        unk68.fn_8001CE00(effects);
        unk3A0.unk18->unkC = 1.0f;
        fn_setSpeed(unk3A0.unk18, unk3A0.unk1C);
        unk68.fn_8001CE54();
        break;
    default:
        fn_80117F58(0);
        break;
    }
}

// 0x801196F4
// The lever state (it was at the end of the belt): it plays the lever animation next to the lever,
// tells the script, and lets the jammed rock go
void Struct_80117AE0::fn_801196F4() {
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_8001DA18* effects = (Struct_8001DA18*)o->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    Struct_80021F3C* conveyer = fn_getObject(unk5C0.unkC);
    Struct_8011BED4* belt = 0;
    if (conveyer != 0 && (unsigned int)conveyer->fn_vt44() == 0x3E) {
        belt = (Struct_8011BED4*)conveyer->unk34;
        Struct_80007C74 step;
        belt->fn_8011F658(o, &step);
        step -= fn_position(o);
        step.y = 0.0f;
        mover->fn_vt118(&step, false);
    }
    switch (unk3A0.unk60) {
    case 0:
        mover->fn_vt54(0);
        mover->fn_vtB0(0.0f);
        unk5E0.unk0 = 0.0f;
        unk68.fn_8001CE00(effects);
        unk68.fn_8001D09C(0.01f);
        unk410[8].unkC = 1.0f;
        unk68.fn_8001CE54();
        unk3A0.unk60 = 1;
        {
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (gmCallScript::BeginObject("OnPullLever", &script->unk18, script->fn_8004724C(), false)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::End();
            }
        }
        break;
    case 1:
        if (fn_progress(&unk410[8]) > 0.3f) {
            unk3A0.unk60 = 2;
            if (belt != 0) {
                belt->fn_8011F680();
            }
        }
        unk68.fn_8001CE00(effects);
        unk410[8].unkC = 1.0f;
        unk68.fn_8001CE54();
        break;
    case 2:
        if (fn_progress(&unk410[8]) > 0.975f) {
            fn_80117F58(0);
            {
                Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                if (gmCallScript::BeginObject("OnReleaseLever", &script->unk18, script->fn_8004724C(), false)) {
                    gmCallScript::Thread()->m_user = (int)o;
                    gmCallScript::End();
                }
            }
        }
        unk68.fn_8001CE00(effects);
        unk410[8].unkC = 1.0f;
        unk68.fn_8001CE54();
        break;
    default:
        fn_80117F58(0);
        break;
    }
}

// 0x80119D24
// The choke state: it plays the choke animations (start, choke, end) in turn, the middle one as many
// times as the part says
void Struct_80117AE0::fn_80119D24() {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_8001DA18* effects = (Struct_8001DA18*)o->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    switch (unk3A0.unk64) {
    case 0:
        mover->fn_vt54(0);
        mover->fn_vtB0(0.0f);
        unk68.fn_8001CE00(effects);
        unk68.fn_8001D09C(0.01f);
        unk410[5].unkC = 1.0f;
        unk68.fn_8001CE54();
        unk3A0.unk68 = 0;
        unk3A0.unk64 = 1;
        break;
    case 1:
        if (fn_progress(&unk410[5]) > 0.975f) {
            unk68.fn_8001CE00(effects);
            unk410[6].unkC = 1.0f;
            unk3A0.unk64 = 2;
            unk68.fn_8001CE54();
            break;
        }
        unk68.fn_8001CE00(effects);
        unk410[5].unkC = 1.0f;
        unk68.fn_8001CE54();
        break;
    case 2:
        if (fn_progress(&unk410[6]) > 0.5f) {
            unk3A0.unk68++;
            if (unk3A0.unk68 < unk3A0.unk6C) {
                unk3A0.unk64 = 3;
            } else {
                unk3A0.unk64 = 4;
            }
        }
        unk68.fn_8001CE00(effects);
        unk410[6].unkC = 1.0f;
        unk68.fn_8001CE54();
        break;
    case 3:
        if (fn_progress(&unk410[6]) < 0.5f) {
            unk3A0.unk64 = 2;
        }
        unk68.fn_8001CE00(effects);
        unk410[6].unkC = 1.0f;
        unk68.fn_8001CE54();
        break;
    case 4: {
        float p = fn_progress(&unk410[6]);
        unk68.fn_8001CE00(effects);
        if (p < 0.5f || p > 0.975f) {
            unk3A0.unk64 = 5;
            unk410[7].unkC = 1.0f;
        } else {
            unk410[6].unkC = 1.0f;
        }
        unk68.fn_8001CE54();
        break;
    }
    case 5:
        if (fn_progress(&unk410[7]) > 0.975f) {
            unk3A0.unk64 = -1;
            unk68.fn_8001CE00(effects);
            unk410[0].unkC = 1.0f;
            unk68.fn_8001CE54();
            break;
        }
        unk68.fn_8001CE00(effects);
        unk410[7].unkC = 1.0f;
        unk68.fn_8001CE54();
        break;
    default:
        fn_80117F58(0);
        break;
    }
}

// 0x8011A060
// Sets the animations up: how each loops (2 loops, 8 plays once), its name, and how far through the
// ones that are played once the part's script is told
void Struct_80117AE0::fn_8011A060() {
    unk410[0].unk14 = 2;
    unk410[0].unk28 = "Idle";
    unk410[1].unk14 = 2;
    unk410[1].unk28 = "Walk";
    unk410[2].unk14 = 2;
    unk410[2].unk28 = "Run";
    unk410[3].unk14 = 2;
    unk410[3].unk28 = "Turn";
    unk410[4].unk14 = 8;
    unk410[4].unk28 = "Swing";
    unk410[4].unk1C = 0.5f;
    unk410[5].unk14 = 8;
    unk410[5].unk28 = "ChokeStart";
    unk410[5].unk1C = 0.5f;
    unk410[6].unk14 = 2;
    unk410[6].unk28 = "Choke";
    unk410[7].unk14 = 8;
    unk410[7].unk28 = "ChokeEnd";
    unk410[7].unk1C = 0.5f;
    unk410[8].unk14 = 8;
    unk410[8].unk28 = "Lever";
    unk410[8].unk1C = 0.5f;
}

// 0x8011A1A4
// Blends idle, walk and run by how fast the mover goes, and lets the effects know
void Struct_80117AE0::fn_8011A1A4(Struct_800331EC* mover, Struct_8001DA18* effects) {
    const Struct_80007C74* velocity = mover->fn_vtFC();
    Struct_80007C74 flat(velocity->x, 0.0f, velocity->z);
    float speed = sqrtf(flat.fn_lengthSq());
    if (mover->fn_vt50() & 4) {
        unk410[3].unkC = 1.0f;
    } else if (unk68.fn_8001CF74(speed, &unk410[0], &unk410[1])) {
        if (speed > 0.001f) {
            unk410[1].unkC = 1.0f;
            unk410[0].unkC = -1.0f;
            effects->fn_vt64(speed, 8);
        }
    } else if (!unk68.fn_8001CF74(speed, &unk410[1], &unk410[2]) &&
               unk68.fn_8001CF74(speed, &unk410[2], 0)) {
        effects->fn_vt64(speed, 0x10);
    }
}

// 0x8011A3C4
// Keeps it between its markers and out of the other character's way (one of the two steps aside)
void Struct_80117AE0::fn_8011A3C4() {
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    if (mover == 0) {
        return;
    }
    const RwV3d& pos = fn_position(o);
    float x = pos.x;
    Struct_80007C74 step(unk5C0.unk10.x - x, unk5C0.unk10.y - pos.y, unk5C0.unk10.z - pos.z);
    float dx = step.x;
    step.y = 0.0f;
    step.x = 0.0f;
    mover->fn_vt118(&step, true);
    bool yielded = unk5E0.unk10;
    unk5E0.unk10 = false;
    Struct_80021F3C* conveyer = fn_getObject(unk5C0.unkC);
    if (conveyer != 0 && (unsigned int)conveyer->fn_vt44() == 0x3E) {
        Struct_80021F3C* other = ((Struct_8011BED4*)conveyer->unk34)->fn_8011C490(o);
        if (other != 0 && fabsf(fn_position(other).x - x) < 0.75f) {
            Struct_80117AE0* part = (Struct_80117AE0*)other->unk34;
            if (yielded) {
                unk5E0.unk10 = true;
            } else if (part->unk39C != 0) {
                unk5E0.unk10 = true;
                part->unk5E0.unk10 = false;
            } else if (unk39C != 0) {
                part->unk5E0.unk10 = true;
                unk5E0.unk10 = false;
            } else if (!part->unk5E0.unk10) {
                if (unk5E0.unk0 >= 0.000001f) {
                    if (part->unk5E0.unk0 < 0.000001f) {
                        unk5E0.unk10 = true;
                    } else if (unk5E0.unk4.x > 0.0f && part->unk5E0.unk4.x < 0.0f) {
                        unk5E0.unk10 = true;
                    } else if ((unk5E0.unk4.x > 0.0f && part->unk5E0.unk4.x > 0.0f) ||
                               (unk5E0.unk4.x < 0.0f && part->unk5E0.unk4.x < 0.0f)) {
                        if (fn_randRange(0.0f, 1.0f) > 0.5f) {
                            unk5E0.unk10 = true;
                        } else {
                            part->unk5E0.unk10 = true;
                        }
                    } else {
                        part->unk5E0.unk10 = true;
                    }
                }
            }
        }
    }
    if (unk5E0.unk10) {
        Struct_80007C74 aside(0.0f, 0.0f, -0.5f);
        mover->fn_vt118(&aside, true);
    }
    if (dx > unk5C0.unk1C) {
        step = Struct_80007C74(dx - unk5C0.unk1C, 0.0f, 0.0f);
        mover->fn_vt118(&step, false);
    } else if (dx < -unk5C0.unk1C) {
        step = Struct_80007C74(dx + unk5C0.unk1C, 0.0f, 0.0f);
        mover->fn_vt118(&step, false);
    }
}

// 0x8011A704
// Moves it towards a rock, when it's the computer's: picks a rock now and then, walks to it and swings
// the pick when it's there
void Struct_80117AE0::fn_8011A704(float dt) {
    // NON-MATCHING: first draft
    bool tick = false;
    unk5F4.unk0 += dt * fn_800BF968(3, false, unk150);
    if (unk5F4.unk0 > 1.0f) {
        unk5F4.unk0 -= 1.0f;
        tick = true;
    }
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    Struct_80007C74 here = fn_position(o);
    Struct_80021F3C* conveyer = fn_getObject(unk5C0.unkC);
    Struct_8011BED4* belt = 0;
    mover->fn_vt64(0x400);
    mover->fn_vt98(unk144);
    if (conveyer != 0 && (unsigned int)conveyer->fn_vt44() == 0x3E) {
        belt = (Struct_8011BED4*)conveyer->unk34;
    }
    Struct_80021F3C* rock = 0;
    float dir = 0.0f;
    unk5F4.unk4 += dt;
    if (unk5F4.unk4 < unk5F4.unkC * fn_800BF968(4, false, unk150)) {
        rock = fn_getObject(unk5F4.unk8);
    } else if (belt != 0) {
        float skill = fn_800BF968(2, false, unk150);
        rock = belt->fn_8011F8F4(o, belt->fn_8011C490(o), &dir, skill);
        unk5F4.unk8 = rock;
        unk5F4.unk4 = 0.0f;
    }
    bool still = true;
    if (rock != 0) {
        // Where the rock will be when the pick comes down
        Struct_80007C74 target;
        fn_getPosition(rock, target);
        target.z = here.z;
        float reach = fn_800BF968(1, false, unk150);
        float swing = unk410[4].unk0 != 0 ? unk410[4].unk0->unk8 : 0.0f;
        Struct_80007C74 facing = o->unk6C->unk10.unk20;
        float lead = reach * (unk3A0.unk8[0] * swing) * dir;
        target.x += lead - facing.x * mover->fn_vtAC() * dt;
        mover->fn_vt8C(&target);
        still = false;
        target -= here;
        target.y = 0.0f;
        if (sqrtf(target.fn_lengthSq()) < unk5E0.unk0 * dt) {
            fn_80117F58(2);
        }
        if (tick && belt != 0 && belt->fn_8011F564(o)) {
            fn_80117F58(2);
        }
    } else {
        // Nothing to hit: it keeps its distance if the other character is after a rock
        bool busy = false;
        Struct_80021F3C* other = 0;
        if (belt != 0) {
            other = belt->fn_8011C490(o);
            if (other != 0 && belt->fn_8011F8F4(other, o, &dir, fn_800BF968(2, false, unk150)) != 0) {
                busy = true;
            }
        }
        if (busy) {
            Struct_80007C74 target;
            fn_getPosition(other, target);
            Struct_80007C74 away = fn_position(o);
            away -= target;
            float dist = sqrtf(away.fn_lengthSq());
            if (dist > 1.5f) {
                away *= 1.0f / dist;
                away *= 1.5f;
                target += away;
                still = false;
                mover->fn_vt8C(&target);
            }
        }
    }
    if (!still) {
        mover->fn_vt54(0);
        if (!unk5E0.unk11) {
            unk5E0.unk11 = true;
            {
                Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                if (gmCallScript::BeginObject("OnStartMoving", &script->unk18, script->fn_8004724C(), false)) {
                    gmCallScript::Thread()->m_user = (int)o;
                    gmCallScript::End();
                }
            }
        }
        const Struct_80007C74* goal = mover->fn_vt80();
        Struct_80007C74 step(goal->x - here.x, goal->y - here.y, goal->z - here.z);
        fn_normalize(step);
        unk5E0.unk0 = mover->fn_vt94();
        unk5E0.unk4 = step;
        step *= unk5E0.unk0 * dt;
        step.y = 0.0f;
        mover->fn_vt118(&step, true);
    } else if (fabsf(unk5E0.unk0) > 0.000001f) {
        if (!unk5E0.unk10) {
            unk5E0.unk0 = 0.0f;
        } else {
            Struct_80007C74 step = unk5E0.unk4 * mover->fn_vt94() * dt;
            step.y = 0.0f;
            mover->fn_vt118(&step, true);
        }
    } else if (unk5E0.unk11) {
        unk5E0.unk11 = false;
        {
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (gmCallScript::BeginObject("OnStopMoving", &script->unk18, script->fn_8004724C(), false)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::End();
            }
        }
    }
    Struct_80007C74 facing(0.0f, 0.0f, 1.0f);
    facing += here;
    mover->fn_vt8C(&facing);
    mover->fn_vt54(2);
}

// 0x8011B458
// RR_Player_SetScriptedState(on): puts the character in or out of its scripted state
int fn_8011B458(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_80117AE0* part = fn_player(o);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (on != 0) {
        part->fn_80117F58(1);
    } else {
        part->fn_80117F58(0);
    }
    return GM_OK;
}

// The characters' scripted-state function
gmFunctionEntry lbl_804E58D0[] = {
    {"RR_Player_SetScriptedState", fn_8011B458},
};

// 0x8011B534
// Makes the scripts' function for the characters known to the machine
void fn_8011B534(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_804E58D0, 1);
}

// 0x8011B578
// The animations the part hands out to its controller
Struct_8001C9D4* Struct_80117AE0::fn_vt54(int* count) {
    *count = 9;
    return unk410;
}
