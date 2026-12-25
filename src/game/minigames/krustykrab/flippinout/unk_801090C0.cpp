// Flippin' Out: The character behind the kitchen's bench: the part that works the bench, played by
// a pad or by itself, stepping between three places, catching the food the other side throws and
// flipping the food on its own, scoring for it and telling the script. Also the bench's script
// functions that ask about the characters, and the registering of all of them. The file name and
// the names in it are made up.
// NON-MATCHING: 9 functions
#include "game/minigames/krustykrab/flippinout/unk_801090C0.h"
#include "game/minigames/krustykrab/flippinout/unk_80104D88.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8006E550.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmArrayLib.h"
#include <math.h>
#include "game/rendering/unk_8010BC20.h"
#include "game/unk_ids.h"

// The bench's part of the object (0 if it isn't a bench)
static Struct_80104D88* fn_benchOf(Struct_80021F3C* o) {
    Struct_80104D88* bench = 0;
    if (o != 0 && o->fn_vt44() == 0x39U) {
        bench = static_cast<Struct_80104D88*>(o->unk34);
    }
    return bench;
}

// Sets a pad's third float (to no less than -1)
static inline void fn_set8(Struct_80029550* pad, const float& v) {
    pad->unk8 = v > -1.0f ? v : -1.0f;
}

// Whether a pad's button was pressed this frame (through the pad's button map)
static bool fn_pressed(Struct_80029550* pad, int button) {
    unsigned char mapped = pad->unkC != 0 ? pad->unkC[button] : button;
    int bit = 1 << mapped;
    return (pad->unk18 & bit) != 0 && (pad->unk14 & bit) == 0;
}

extern gmType GM_VECTOR3;
// The camera that is drawing, and the viewport that is being drawn
extern RwCamera* lbl_804E6754;

// 0x801090C0
// Frees the character's part
Struct_801090C0::~Struct_801090C0() {
}

// 0x80109184
// Makes the character's part for o from its data
Struct_8002CE84* fn_80109184(Struct_80021F3C* o, Struct_80022270* data) {
    // NON-MATCHING: first draft
    Struct_801090C0_Data* d = static_cast<Struct_801090C0_Data*>(data);
    Struct_801090C0* part = new (fn_800959F4(sizeof(Struct_801090C0), 0)) Struct_801090C0;
    part->fn_vt10(o);
    part->fn_800BEBE8(reinterpret_cast<Struct_800BEBE8_Data*>(d), true);
    part->unk3C0 = d->unkC4;
    part->unk3C4 = d->unkC8;
    part->unk3C8 = d->unkCC;
    part->unk3CC = d->unkD0;
    part->unk3D0 = d->unkD4;
    part->unk3D4 = d->unkD8;
    part->unk3D8 = d->unkDC;
    part->unk3DC = d->unkE0;
    part->unk3E0 = d->unkE4;
    part->unk3E4 = d->unkE8;
    part->unk3E8 = d->unkEC;
    part->unk3EC = d->unkF0;
    part->unk3A0.unk0 = d->unkF4;
    part->unk3A0.unkC = d->unkF8;
    fn_8010BBC8(lbl_804E6770);
    return part;
}

// 0x80109334
// Releases the part
void Struct_801090C0::fn_vt0C() {
    this->~Struct_801090C0();
    fn_80095A24(this);
}

// 0x80109378
// Switches it on: tells the animations, makes sure the side is a valid one, and starts the pad or
// the computer playing
bool Struct_801090C0::fn_vt14() {
    // NON-MATCHING: first draft
    bool r = Struct_800BE874::fn_vt14();
    static_cast<Struct_800331EC*>(fn_object()->unk28)->fn_vt114(false);
    if (unk3D8 < 0 || unk3D8 > 1) {
        unk3D8 = 0;
    }
    if (unk148 >= 0) {
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            fn_set8(pad, 0.0f);
        }
    } else {
        unk3A0.unk0 *= 1.0f + fn_800BF968(0, 0, unk150);
        if (unk3A0.unk0 < 0.1f) {
            unk3A0.unk0 = 0.1f;
        }
        unk3A0.unk10 = (1.0f + fn_800BF968(1, 0, unk150)) * 0.5f;
    }
    return r;
}

// Works out one of the three places from the bench's (offset from it), and leaves its matrix in m
inline void Struct_801090C0::fn_findPlace(Struct_80104D88* bench, int lane, const Struct_80007C74& offset,
                                          Struct_80104D88_Matrix& m) {
    m = bench->fn_801061EC(unk3D8, lane);
    m.unk0.unk30.x += m.unk0.unk0.x * offset.x + m.unk0.unk10.x * offset.y + m.unk0.unk20.x * offset.z;
    m.unk0.unk30.y += m.unk0.unk0.y * offset.x + m.unk0.unk10.y * offset.y + m.unk0.unk20.y * offset.z;
    m.unk0.unk30.z += m.unk0.unk0.z * offset.x + m.unk0.unk10.z * offset.y + m.unk0.unk20.z * offset.z;
    unk3F4[lane] = Struct_80007C74(m.unk0.unk30);
}

// 0x8010949C
// Finds the bench, takes the three places from it, makes the food it holds and starts playing
void Struct_801090C0::fn_8010949C() {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object()->unk50->fn_8005E4E0(unk3D4);
    Struct_80104D88* bench = fn_benchOf(o);
    if (bench != 0 && bench->unk28) {
        unk420 = o->unk58;
        Struct_80026CAC own = fn_object()->unk58;
        bench->fn_801056B8(own, unk3D8);
        Struct_80104D88_Matrix m;
        Struct_80007C74 offset(0.0f, -unk3C4, -unk3C0);
        fn_findPlace(bench, 0, offset, m);
        fn_findPlace(bench, 1, offset, m);
        m.unk0.unkC &= ~0x20000;
        RwFrameTransform(fn_object()->unk6C, &m.unk0, 0);
        fn_findPlace(bench, 2, offset, m);
        Struct_80021F3C* food = fn_object()->unk50->fn_vt48(unk3EC, 0, fn_object()->unk60[0]->unk2C->unk8, true);
        if (food != 0) {
            Struct_80031DC8_Matrix m = food->unk6C->unk10;
            fn_object()->fn_80022E30()->fn_8002D88C(unk3E8, &m);
            m.unkC &= ~0x20000;
            RwFrameTransform(food->unk6C, &m, 0);
            fn_object()->fn_80022E30()->fn_8002D240(food->fn_80022E30(), unk3E8);
        }
        fn_80109A0C(unk428, true);
    }
    fn_8010B56C(fn_object()->unk28, fn_object()->unk30);
}

// 0x80109A0C
// Goes to a state (the state it was told to while it was starting is kept until it has started)
void Struct_801090C0::fn_80109A0C(int state, bool force) {
    if (state == 3) {
        state = 0;
    }
    if (!force && unk39C == 3) {
        unk428 = state;
        return;
    }
    if (state != unk39C) {
        switch (state) {
        case 0:
            unk418 = false;
            break;
        case 1: {
            unk42C = unk39C;
            Struct_80031DC8* move = fn_object()->unk28;
            move->fn_vt64(0);
            move->fn_vt54(0);
            break;
        }
        }
        unk39C = state;
    }
}

// 0x80109AE0
// Steps it on by dt, in the state it's in
void Struct_801090C0::fn_vt2C(float dt) {
    unk3A0.unk8 += dt;
    switch (unk39C) {
    case 3:
        fn_8010949C();
        break;
    case 0:
        fn_8010A4F4(dt);
        break;
    case 1:
        fn_8010AA1C();
        break;
    case 2:
        fn_8010AA48(dt);
        break;
    }
    fn_vt70(dt);
}

// 0x80109B84
// Where the food for a place is (the character's own place if there's no such place)
Struct_80007C74 Struct_801090C0::fn_80109B84(int lane) {
    // NON-MATCHING: first draft
    return fn_place(lane);
}

// 0x80109BDC
// Tells how the food at p is doing: caught (1), within reach of a place (2), or fallen (3). It
// raises the food to the hands if it's below them.
int Struct_801090C0::fn_80109BDC(Struct_80007C74* p, int type) {
    // NON-MATCHING: first draft
    int result = 0;
    if (unk39C != 2) {
        Struct_80007C74 hand = fn_object()->unk6C->unk10.unk30;
        hand.y += unk3E0;
        hand.z += unk3DC;
        if (p->y < 0.0f) {
            result = 3;
            if (type == 0) {
                unk434 = 0;
                Struct_80021F3C* o = fn_object();
                Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                if (script != 0 && gmCallScript::BeginObject("OnDropKrabbyPattie", &script->unk18, script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)o;
                    gmCallScript::End();
                }
            }
            unk3A0.unk14.fn_pop();
        } else {
            if (p->y < hand.y) {
                p->y = hand.y;
            }
            Struct_80007C74 d = hand - *p;
            if (sqrtf(d.fn_lengthSq()) < unk3E4) {
                unk3A0.unk14.fn_pop();
                result = 1;
            } else {
                for (int i = 0; i < 3; i++) {
                    Struct_80007C74 d = fn_place(i);
                    d -= *p;
                    if (sqrtf(d.fn_lengthSq()) < unk3E4) {
                        result = 2;
                        break;
                    }
                }
            }
        }
    }
    return result;
}

// 0x8010A16C
// Adds to its score (never below nothing), and tells the script
void Struct_801090C0::fn_8010A16C(int delta) {
    if (delta != 0) {
        unk41C += delta;
        if (unk41C < 0) {
            unk41C = 0;
        }
        Struct_80021F3C* o = fn_object();
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
        if (script != 0 && gmCallScript::BeginObject("OnScore", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::AddParamInt(unk41C);
            gmCallScript::AddParamInt(delta);
            gmCallScript::End();
        }
    }
}

// 0x8010A428
// Puts a place on the line of moves (a wild one goes anywhere, as often as it plays badly)
void Struct_801090C0::fn_8010A428(int to, bool wild) {
    if (wild && fn_randRange(0.0f, 1.0f) < unk3A0.unk10) {
        to = -1;
    }
    unk3A0.unk14.fn_push(to);
}

// 0x8010A4F4
// Waiting: steered by its pad (the stick moves it a place, the buttons flip) or by itself
void Struct_801090C0::fn_8010A4F4(float dt) {
    Struct_8001DA18* anim = fn_object()->unk30;
    Struct_80031DC8* move = fn_object()->unk28;
    if (unk148 >= 0) {
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            float stick = (float)pad->fn_80029FFC(0) / 127.0f;
            float dir;
            if (fabsf(stick) > 0.5f) {
                if (!unk424) {
                    unk424 = true;
                    dir = stick < 0.0f ? -1.0f : 1.0f;
                } else {
                    dir = 0.0f;
                }
            } else {
                dir = 0.0f;
                unk424 = false;
            }
            if (fabsf(dir) > 0.5f) {
                if (dir > 0.0f) {
                    fn_8010AADC(false);
                } else {
                    fn_8010AADC(true);
                }
            }
            if (!unk418) {
                if (fn_pressed(pad, 0x34)) {
                    fn_8010ADD4(true);
                }
                if (fn_pressed(pad, 0x35) || fn_pressed(pad, 0x36)) {
                    fn_8010ADD4(false);
                }
            }
        } else {
            move->fn_vt54(0);
        }
    } else {
        fn_8010A764(dt);
    }
    fn_8010B56C(move, anim);
}

// 0x8010A764
// The computer's turn: after a while it looks for food to catch or flip and heads for it, else
// it wanders now and then
void Struct_801090C0::fn_8010A764(float dt) {
    // NON-MATCHING: first draft
    unk3A0.unk4 += dt;
    if (unk418) {
        return;
    }
    if (unk3A0.unk4 > 1.0f / unk3A0.unk0) {
        int lane = -1;
        int type = 0;
        bool found = false;
        Struct_80021F3C* o = fn_getObject(unk420);
        if (o != 0 && o->fn_vt44() == 0x39U) {
            Struct_80104D88* bench = static_cast<Struct_80104D88*>(o->unk34);
            if (bench != 0) {
                found = bench->fn_80105760(unk3D8, &lane, &type);
            }
        }
        if (found) {
            if (lane > unk3F0) {
                fn_8010AADC(false);
                return;
            }
            if (lane < unk3F0) {
                fn_8010AADC(true);
                return;
            }
            unk3A0.unk4 = 0.0f;
            if (type == 1 && fn_randRange(0.0f, 1.0f) > unk3A0.unk10) {
                fn_8010ADD4(false);
                return;
            }
            fn_8010ADD4(true);
            return;
        }
        float r = fn_randRange(0.0f, 1.0f);
        if (r < 0.05f) {
            fn_8010AADC(true);
            return;
        }
        if (r < 0.1f) {
            fn_8010AADC(false);
        }
    } else {
        int to = unk3A0.unk14.fn_first();
        if (to >= 0) {
            if (to > unk3F0) {
                fn_8010AADC(false);
                return;
            }
            if (to < unk3F0) {
                fn_8010AADC(true);
            }
        } else {
            float r = fn_randRange(0.0f, 1.0f);
            if (r < 0.05f) {
                fn_8010AADC(true);
                return;
            }
            if (r < 0.1f) {
                fn_8010AADC(false);
            }
        }
    }
}

// 0x8010AA1C
// Under the script's control: only its animations step on
void Struct_801090C0::fn_8010AA1C() {
    fn_8010B56C(fn_object()->unk28, fn_object()->unk30);
}

// 0x8010AA48
// Moving: when it has got there it waits again
void Struct_801090C0::fn_8010AA48(float dt) {
    Struct_8001DA18* anim = fn_object()->unk30;
    Struct_80031DC8* move = fn_object()->unk28;
    if (fn_800C222C(dt)) {
        if (unk39C != 1) {
            if (unk39C == 3) {
                unk428 = 0;
            } else if (unk39C != 0) {
                unk418 = false;
                unk39C = 0;
            }
        }
    }
    fn_8010B56C(move, anim);
}

// 0x8010AADC
// Moves a place along the counter (to the left if left), and tells the script
void Struct_801090C0::fn_8010AADC(bool left) {
    // NON-MATCHING: first draft
    if ((!left || unk3F0 != 0) && (left || unk3F0 != 2)) {
        if (unk148 < 0 && unk3A0.unk8 < unk3A0.unkC) {
            return;
        }
        unk3A0.unk8 = 0.0f;
        unk3BC = unk3F0;
        if (left) {
            unk3F0--;
        } else {
            unk3F0++;
        }
        fn_800C21E4(&unk3F4[unk3BC], &unk3F4[unk3F0], unk3C8, unk3D0, unk3CC);
        Struct_80021F3C* o = fn_object();
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
        if (script != 0 && gmCallScript::BeginObject("OnStartMove", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::End();
        }
        unk418 = false;
        unk419 = false;
        if (unk39C == 3) {
            unk428 = 2;
            return;
        }
        if (unk39C != 2) {
            unk39C = 2;
        }
    }
}

// 0x8010ADD4
// Catches (or flips) what's on the place it's at, and tells the script what happened
void Struct_801090C0::fn_8010ADD4(bool catching) {
    // NON-MATCHING: first draft
    Struct_80021F3C* kitchen = fn_getObject(unk420);
    if (kitchen != 0 && kitchen->fn_vt44() == 0x39U) {
        Struct_80104D88* bench = static_cast<Struct_80104D88*>(kitchen->unk34);
        if (bench != 0) {
            int score = 0;
            int r = bench->fn_80105880(unk3D8, unk3F0, catching, &score);
            if (r == 4) {
                return;
            }
            fn_8010A16C(score);
            if (r == 2 || r == 3) {
                unk430 = true;
            } else {
                unk430 = false;
            }
            bool good = true;
            if (r != 0 && r != 2) {
                good = false;
            }
            Struct_80021F3C* o = fn_object();
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0 && gmCallScript::BeginObject("OnFlip", &script->unk18, script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::AddParamString(unk3D4);
                gmCallScript::AddParamInt(unk3D8);
                gmCallScript::AddParamInt(unk3F0);
                gmCallScript::AddParamInt(good ? 1 : 0);
                gmCallScript::AddParamInt(unk430 && good ? 1 : 0);
                gmCallScript::End();
            }
        }
    }
    unk418 = true;
    unk419 = true;
}

// 0x8010B254
// Scores for what it caught (of a kind; only the first kind keeps the streak), and tells the
// script
void Struct_801090C0::fn_8010B254(int points, int type) {
    if (unk39C != 1) {
        unk41A = true;
        if (type == 0) {
            unk434++;
        } else {
            unk434 = 0;
        }
        fn_8010A16C(points);
        Struct_80021F3C* o = fn_object();
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
        if (script != 0 && gmCallScript::BeginObject("OnCatch", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::AddParamInt(type);
            gmCallScript::AddParamInt(unk434);
            gmCallScript::AddParamInt(points);
            gmCallScript::End();
        }
    }
}

// 0x8010B56C
// Blends its animations: cooking while nothing's happening, catching, or flipping to the side the
// food goes
void Struct_801090C0::fn_8010B56C(Struct_80031DC8* move, Struct_8001DA18* anim) {
    if (unk419) {
        float p;
        if ((unk3D8 == 1 && !unk430) || (unk3D8 == 0 && unk430)) {
            p = unk438[2].fn_phase();
        } else {
            p = unk438[3].fn_phase();
        }
        if (p > 0.5f) {
            unk418 = false;
        }
        if (p > 0.9f || (p < 0.5f && !unk418)) {
            unk419 = false;
        }
    } else if (unk41A) {
        if (unk438[1].fn_phase() > 0.9f) {
            unk41A = false;
        }
    }
    unk68.fn_8001CE00(anim);
    if (unk419) {
        if ((unk3D8 == 1 && !unk430) || (unk3D8 == 0 && unk430)) {
            unk41A = false;
            if (unk438[2].unk4 == 0) {
                unk68.fn_8001D09C(0.01f);
            }
            unk438[2].unkC = 1.0f;
        } else {
            unk41A = false;
            if (unk438[3].unk4 == 0) {
                unk68.fn_8001D09C(0.01f);
            }
            unk438[3].unkC = 1.0f;
        }
    } else if (unk41A) {
        if (unk438[1].unk4 == 0) {
            unk68.fn_8001D09C(0.01f);
        }
        unk438[1].unkC = 1.0f;
    } else {
        unk438[0].unkC = 1.0f;
    }
    unk68.fn_8001CE54();
}

// 0x8010B784
// Names the animations it plays
void Struct_801090C0::fn_vt58() {
    unk438[0].unk14 = 2;
    unk438[0].unk28 = "Cook";
    unk438[1].unk14 = 8;
    unk438[1].unk28 = "Catch";
    unk438[1].unk20 = 0.25f;
    unk438[2].unk14 = 8;
    unk438[2].unk28 = "Flip_L";
    unk438[2].unk20 = 0.05f;
    unk438[3].unk14 = 8;
    unk438[3].unk28 = "Flip_R";
    unk438[3].unk20 = 0.05f;
}

// The script functions of the characters' scores (on the character object)
gmFunctionEntry lbl_8039BB38[] = {
    {"PM_GetScore", fn_8010B834},
    {"PM_AddToScore", fn_8010B914},
    {"PM_ScriptStateEnable", fn_8010B9EC},
};

// The character part of the object the script function is called on (0 if it isn't a character)
static Struct_801090C0* fn_character(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x38U) {
        return 0;
    }
    return static_cast<Struct_801090C0*>(o->unk34);
}

// 0x8010B834
// GetScore(): what the character has scored
int fn_8010B834(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_801090C0* character = fn_character(a_thread);
    if (character == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(character->unk41C);
    return GM_OK;
}

// 0x8010B914
// AddToScore(points)
int fn_8010B914(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_801090C0* character = fn_character(a_thread);
    if (character == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(points, 0);
    character->fn_8010A16C(points);
    return GM_OK;
}

// 0x8010B9EC
// ScriptStateEnable(on): puts the character in the state the script steers it in (or back in the
// one it was in)
int fn_8010B9EC(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    Struct_801090C0* character = fn_character(a_thread);
    if (character == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(on, 0);
    if (on == 0) {
        character->fn_80109A0C(character->unk42C, false);
    } else {
        character->fn_80109A0C(1, false);
    }
    return GM_OK;
}

// 0x8010BBC8
// Adds the script functions of the characters' scores to the objects' type
void fn_8010BBC8(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039BB38, sizeof(lbl_8039BB38) / sizeof(lbl_8039BB38[0]));
}

// 0x8010BC10
// Its animations (and how many)
Struct_8001C9D4* Struct_801090C0::fn_vt54(int* count) {
    *count = 4;
    return unk438;
}
