// The file name is made up (the original's isn't known).
// The generic player's behaviour part: the pad walks and runs it relative to the camera, its buttons
// run script functions, and it picks its idle, walking, running, jumping, landing and hurt
// animations. A script can take it over (GenericPlayer_SetScriptedState). The names are made up.
// NON-MATCHING: 2 functions
#include "game/util/unk_80104D88_Matrix.h"
#include "game/players/unk_80193844.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/system/unk_80020014.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_80093884.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <string.h>

extern "C" {
RwMatrix* RwFrameGetLTM(RwFrame* frame);
}

// Whether a button was pressed, or let go, this frame
static inline bool fn_pressed(const Struct_80029550* pad, unsigned char button)
{
    // NON-MATCHING: first draft
    unsigned char bit = pad->unkC != 0 ? pad->unkC[button] : button;
    unsigned int mask = 1 << bit;
    return (pad->unk18 & mask) != 0 && (pad->unk14 & mask) == 0;
}
static inline bool fn_released(const Struct_80029550* pad, unsigned char button)
{
    // NON-MATCHING: first draft
    unsigned char bit = pad->unkC != 0 ? pad->unkC[button] : button;
    unsigned int mask = 1 << bit;
    return (pad->unk18 & mask) == 0 && (pad->unk14 & mask) != 0;
}

// Makes v one long (or leaves it zero)
static void fn_normalize(Struct_80007C74* v)
{
    // NON-MATCHING: first draft
    float length = sqrtf(v->fn_lengthSq());
    if (length == 0.0f) {
        v->x = v->y = v->z = 0.0f;
    } else {
        float s = 1.0f / length;
        v->x *= s;
        v->y *= s;
        v->z *= s;
    }
}

// 0x80193844
Struct_80193844::~Struct_80193844()
{
}

// 0x801938C8
Struct_80193844* fn_801938C8(Struct_80021F3C* o, Struct_800BEBE8_Data* data)
{
    Struct_80193844* part = (Struct_80193844*)fn_800959F4(sizeof(Struct_80193844), 0);
    new (part) Struct_80193844;
    part->fn_vt10(o);
    part->fn_800BEBE8(data, true);
    fn_801956BC(lbl_804E6770);
    return part;
}

// 0x801939B8
void Struct_80193844::fn_vt2C(float dt)
{
    Struct_800BE874::fn_vt2C(dt);
    switch (unk39C) {
    case 0:
    case 1:
        fn_vt7C(dt);
        break;
    }
}

// 0x80193A20
// Walks, runs and jumps from the pad, relative to the camera, and runs the buttons' scripts
void Struct_80193844::fn_vt7C(float dt)
{
    // NON-MATCHING: first draft
    Struct_80193844_Object* o = static_cast<Struct_80193844_Object*>(Struct_80023F8C::unk4);
    if (o->unk28->fn_vt4C() != 3) {
        return;
    }
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    Struct_8001DA18* e = o->unk30;
    bool landed = mover->fn_vt104();
    if (unk39C == 1) {
        mover->fn_vt98(unk3B0[2].unk0 != 0 ? unk3B0[2].unk0->unk14 : 0.0f);
    }
    if (landed) {
        unk3A8 = 0.2f;
    } else if (unk3A8 > -0.001f) {
        unk3A8 -= dt;
    }
    Struct_80007C74 move(*mover->fn_vtFC());
    if (o != 0) {
        Struct_80104D88_Matrix m = fn_matrix(o);
        m.unk0.unk30.x = m.unk0.unk30.y = m.unk0.unk30.z = 0.0f;
        fn_80094840(&m.unk0);
        Struct_80007C74 v = move;
        fn_transform(&move, &v, reinterpret_cast<const Struct_80007BC8*>(&m));
    }
    float fallSpeed = move.y;
    move.y = 0.0f;
    Struct_80029550* pad = 0;
    if (unk148 >= 0) {
        pad = lbl_804E675C->fn_vt0C(unk148, 4);
    }
    Struct_8010BFDC* view = lbl_804E6A20->fn_get(unk14C);
    Struct_80023FF8* camera = view != 0 ? view->fn_8010C1A0() : 0;
    bool jumping = false;
    unk68.fn_8001CE00(e);
    if (o->unk50->unk38.unk4 != 0) {
        camera = 0;
    }
    bool jumpAllowed = true;
    if (unk3B0[4].unk10 > 0.0f) {
        if (unk3B0[4].unk4 != 0 && unk3B0[4].fn_phase() < 0.99f) {
            if (unk3B0[4].fn_phase() < 0.5f) {
                landed = false;
                jumping = true;
            }
            jumpAllowed = false;
            unk3B0[4].unkC = 1.0f;
            unk3A0 = true;
        }
    }
    if (jumpAllowed && mover != 0 && mover->fn_vt4C() == 3) {
        if (unk3B0[4].unk4 != 0) {
            unk3B0[4].unkC = -1.0f;
            Struct_80007C74 v(0.0f, fallSpeed, 0.0f);
            if (o != 0) {
                Struct_80104D88_Matrix m = fn_matrix(o);
                m.unk0.unk30.x = m.unk0.unk30.y = m.unk0.unk30.z = 0.0f;
                Struct_80007C74 up = v;
                fn_transform(&v, &up, reinterpret_cast<const Struct_80007BC8*>(&m));
                m.fn_identity();
                mover->fn_vtC0(&m.unk0);
            }
            float y = mover->fn_vtF8()->y;
            if (y > 0.0f) {
                v.y += y;
            }
            mover->fn_vtF4(reinterpret_cast<const RwV3d*>(&v));
        }
        mover->fn_vt6C(0x10);
        mover->fn_vt114(true);
        if (e != 0) {
            e->unk2C = 0;
        }
        if (o->unk2C != 0) {
            o->unk2C->unk14->unk10 = 4;
        }
    }
    if (unk3AC > 0.0f) {
        unk3AC -= dt;
    }
    if (fn_vt84()) {
        if (unk3AC < 0.01f && fn_vt48()) {
            float rightX;
            float rightZ;
            float atX;
            float atZ;
            if (camera != 0) {
                RwMatrix* m = RwFrameGetLTM(camera->unk6C);
                rightX = m->unk0.x;
                rightZ = m->unk0.z;
                atX = m->unk20.x;
                atZ = m->unk20.z;
            }
            if (pad != 0) {
                float x = pad->fn_80029FFC(0) / 127.0f;
                float y = pad->fn_80029FFC(1) / 127.0f;
                if (camera != 0) {
                    Struct_80007C74 dir(0.0f, 0.0f, 0.0f);
                    Struct_80007C74 forward(atX, 0.0f, atZ);
                    fn_normalize(&forward);
                    dir += forward * -y;
                    Struct_80007C74 side(rightX, 0.0f, rightZ);
                    fn_normalize(&side);
                    dir += side * -x;
                    dir *= unk144;
                    float run = unk68.unkD4;
                    float speed = run * sqrtf(dir.fn_lengthSq());
                    float top = unk144 * run;
                    if (speed > top) {
                        speed = top;
                    }
                    if (speed < unk144 / 10.0f) {
                        speed = 0.0f;
                    }
                    fn_normalize(&dir);
                    mover->fn_vt98(speed);
                    if (speed > 0.000001f) {
                        mover->fn_vt8C(&dir);
                        mover->fn_vt54(1);
                    } else {
                        mover->fn_vt54(0);
                    }
                }
                for (int i = 4; i <= 7; i++) {
                    if (fn_pressed(pad, i)) {
                        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                        if (script != 0) {
                            if (gmCallScript::BeginObject("OnButtonPressed", &script->unk18,
                                                          script->fn_8004724C(), true)) {
                                gmCallScript::Thread()->m_user = (int)o;
                                gmCallScript::AddParamInt(i - 4);
                                gmCallScript::End();
                            }
                        }
                    }
                    if (fn_released(pad, i)) {
                        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                        if (script != 0) {
                            if (gmCallScript::BeginObject("OnButtonReleased", &script->unk18,
                                                          script->fn_8004724C(), true)) {
                                gmCallScript::Thread()->m_user = (int)o;
                                gmCallScript::AddParamInt(i - 4);
                                gmCallScript::End();
                            }
                        }
                    }
                }
            } else {
                mover->fn_vt54(0);
            }
        }
    } else {
        fn_vt88(dt);
    }
    fn_vt80(&move, e, o, mover, jumpAllowed, jumping, landed, dt, fallSpeed);
}

// 0x80194C1C
// Picks the animations from how it's moving
void Struct_80193844::fn_vt80(const Struct_80007C74* move, Struct_8001DA18* e,
                              Struct_80021F3C* o, Struct_800331EC* mover, bool jumpAllowed,
                              bool jumping, bool landed, float dt, float fallSpeed)
{
    // NON-MATCHING: first draft
    if (mover != 0 && mover->fn_vt4C() == 3) {
        bool taken = false;
        if (unk3AC < 0.01f && fn_vt48()) {
            taken = fn_vt8C(dt);
        }
        unk3A3 &= !taken;
        if (e != 0 && !taken) {
            fn_800BEFFC(dt);
            float grip = mover->fn_vtE0();
            if (sqrtf(mover->fn_vt100()->fn_lengthSq()) > 0.0f) {
                grip = 0.0f;
            }
            float speed = (1.0f - grip) * mover->fn_vtAC();
            speed += grip * sqrtf(move->fn_lengthSq());
            if (speed < 0.1f) {
                speed = 0.0f;
            }
            if (unk3A0) {
                if (landed) {
                    unk3A4 = 1.0f;
                    if (unk3B0[4].unkC > 0.0f) {
                        if (unk3B0[4].unk4 != 0) {
                            unk3A4 = unk3B0[4].fn_phase() - 0.5f;
                            unk3A4 *= 2.0f;
                            if (unk3A4 > 1.0f) {
                                unk3A4 = 1.0f;
                            }
                        }
                    }
                    if (static_cast<Struct_80193844_Object*>(o)->unk74 > 0.0f) {
                        unk3A1 = true;
                        unk68.fn_8001D09C(0.0f);
                        if (unk3B0[6].unk0 == 0
                            || speed < ((unk3B0[2].unk0 != 0 ? unk3B0[2].unk0->unk14 : 0.0f)
                                        + (unk3B0[1].unk0 != 0 ? unk3B0[1].unk0->unk14 : 0.0f))
                                           * 0.5f) {
                            unk3A2 = false;
                            if (unk3B0[5].unk0 == 0) {
                                unk3A1 = false;
                            }
                        } else {
                            unk3A2 = true;
                        }
                    }
                    unk3A0 = false;
                } else if (jumpAllowed) {
                    unk3B0[7].unkC = 1.0f;
                }
            } else if (fallSpeed < -4.9f) {
                unk3A0 = true;
            }
            if (unk3A1) {
                if (unk3A2) {
                    unk3B0[6].unkC = unk3A4;
                    if (unk3B0[6].unk4 != 0 && unk3B0[6].fn_phase() > 0.95f) {
                        unk3A1 = false;
                    }
                } else {
                    unk3B0[5].unkC = unk3A4;
                    if (unk3B0[5].unk4 != 0 && unk3B0[5].fn_phase() > 0.95f) {
                        unk3A1 = false;
                    }
                }
            }
            bool hurt = false;
            if (jumpAllowed && (!unk3A1 || !(speed < 0.5f)) && !unk3A0) {
                if (unk3A3 || unk3B0[8].unk10 > 0.0f) {
                    unk3A3 = false;
                    if (unk3B0[8].fn_phase() < 0.9f) {
                        hurt = true;
                        unk3B0[8].unkC = 1.0f;
                    }
                }
                if (!hurt) {
                    if (mover->fn_vt50() & 4) {
                        unk3B0[3].unkC = 1.0f;
                    } else if (unk68.fn_8001CF74(speed, &unk3B0[0], &unk3B0[1])) {
                        if (speed > 0.001f) {
                            unk3B0[1].unkC = 1.0f;
                            unk3B0[0].unkC = -1.0f;
                            e->fn_vt64(speed, 8);
                        }
                    } else if (!unk68.fn_8001CF74(speed, &unk3B0[1], &unk3B0[2])
                               && unk68.fn_8001CF74(speed, &unk3B0[2], 0)) {
                        e->fn_vt64(speed, 0x10);
                    }
                }
            }
            unk68.fn_8001CE54();
        }
    }
}

// 0x801952F0
void Struct_80193844::fn_vt58()
{
    unk3B0[0].unk14 = 2;
    unk3B0[0].unk28 = "Idle";
    unk3B0[1].unk14 = 2;
    unk3B0[1].unk28 = "Walk";
    unk3B0[2].unk14 = 2;
    unk3B0[2].unk28 = "Run";
    unk3B0[3].unk14 = 2;
    unk3B0[3].unk28 = "Turn";
    unk3B0[4].unk14 = 8;
    unk3B0[4].unk18 = 0.0f;
    unk3B0[4].unk1C = 20.0f;
    unk3B0[4].unk28 = "Jump";
    unk3B0[5].unk18 = 0.01f;
    unk3B0[5].unk14 = 8;
    unk3B0[5].unk1C = fn_vt50();
    unk3B0[5].unk28 = "Land";
    unk3B0[6].unk18 = 0.01f;
    unk3B0[6].unk14 = 8;
    unk3B0[6].unk1C = 0.1f;
    unk3B0[6].unk28 = "RunLand";
    unk3B0[7].unk18 = 0.5f;
    unk3B0[7].unk14 = 2;
    unk3B0[7].unk28 = "Fall";
    unk3B0[8].unk14 = 0x88;
    unk3B0[8].unk18 = 0.0f;
    unk3B0[8].unk28 = "Hurt";
}

// 0x80195464
void Struct_80193844::fn_vt5C(Struct_8001C9D4* s, const char* event)
{
    Struct_800BE874::fn_vt5C(s, event);
    if (strcmp(event, "footstep") == 0) {
    }
}

// The player part of the object the script's running on (0 if it isn't a generic player)
static inline Struct_80193844* fn_player(gmThread* a_thread)
{
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x22u) {
        return 0;
    }
    return static_cast<Struct_80193844*>(o->unk34);
}

// 0x801954A4
// GenericPlayer_SetScriptedState(on): stops the player's own movement, or gives it back
int fn_801954A4(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(0);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_80193844* part = fn_player(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (on) {
        if (part->unk39C != 1) {
            if (part->fn_object()->unk28->fn_vt4C() == 3) {
                Struct_800331EC* mover =
                    static_cast<Struct_800331EC*>(part->fn_object()->unk28);
                mover->fn_vt64(0);
                mover->fn_vt98(part->unk3B0[2].unk0 != 0 ? part->unk3B0[2].unk0->unk14 : 0.0f);
                mover->fn_vt54(0);
            }
            static_cast<Struct_80193844_Object*>(
                static_cast<Struct_80021F3C*>(part->fn_object()))->unk70 = true;
            part->fn_object()->unk38->fn_80023FD4(true);
            part->unk39C = 1;
        }
    } else if (part->unk39C != 0) {
        if (part->fn_object()->unk28->fn_vt4C() == 3) {
            Struct_800331EC* mover = static_cast<Struct_800331EC*>(part->fn_object()->unk28);
            mover->fn_vt64(9);
            mover->fn_vt98(0.0f);
            mover->fn_vt54(0);
        }
        part->unk3A3 = false;
        static_cast<Struct_80193844_Object*>(
            static_cast<Struct_80021F3C*>(part->fn_object()))->unk70 = false;
        part->unk39C = 0;
    }
    return GM_OK;
}

static gmFunctionEntry lbl_804E5C38[1] = {
    {"GenericPlayer_SetScriptedState", fn_801954A4},
};

// 0x801956BC
void fn_801956BC(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_804E5C38, 1);
}

// 0x801956F0
// (The five functions here are probably inline ones of unk_801935E8.h's generic player part.)
void Struct_80193844::fn_vt88(float dt)
{
}

// 0x801956F4
bool Struct_80193844::fn_vt48()
{
    return unk39C == 0 && unk148 >= 0 && !fn_vt44();
}

// 0x80195754
bool Struct_80193844::fn_vt84()
{
    return true;
}

// 0x8019575C
bool Struct_80193844::fn_vt8C(float dt)
{
    return false;
}

// 0x80195764
Struct_8001C9D4* Struct_80193844::fn_vt54(int* count)
{
    *count = 9;
    return unk3B0;
}
