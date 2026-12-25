// Machine Meltdown: The repairing player's behaviour part (type 0x3F): it walks about, steered by a
// pad or by its own decisions, keeps clear of the other player, plays its walking animations by its
// speed, and stops to repair what the manager (type 0x4F) points it at: a gesture on the pad (or a
// delay, for the computer's player) plays a repair animation and the scripts hear when it starts,
// goes on and ends. The scripts' functions for setting its state and its repair target are here
// too. The file name and the names in it are made up.
// NON-MATCHING: 6 functions
#include "game/minigames/chumbucket/machinemeltdown/unk_80120D98.h"
#include "game/rendering/unk_8010BC20.h"
#include "game/minigames/chumbucket/machinemeltdown/unk_8016A718.h"
#include "game/unk_ids.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/minigames/chumbucket/machinemeltdown/unk_8015B4D4.h"
#include "engine/math/unk_80007C74.h"
#include "engine/system/unk_80020014.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/math/unk_80093884.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/input/unk_80029550.h"
#include "engine/physics/unk_80007BC8.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <string.h>
#include <stdio.h>
#include <new>
#include <math.h>

extern "C" {
RwMatrix* RwFrameGetLTM(RwFrame* frame);
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrix* m, int combine);
int stricmp(const char* a, const char* b);
}

// The table of the player's scripts' functions
extern gmFunctionEntry lbl_8039BF30[];

// The vector's default constructor, inline here (the target never calls it)
inline Struct_80007C74::Struct_80007C74() {}

// Whether the button on the pad was pressed this frame
static inline bool fn_pressed(Struct_80029550* pad, int button) {
    // NON-MATCHING: first draft
    bool pressed = false;
    unsigned char bit = pad->unkC != 0 ? pad->unkC[button] : button;
    if ((pad->unk18 & (1 << bit)) != 0 && (pad->unk14 & (1 << bit)) == 0) {
        pressed = true;
    }
    return pressed;
}

// The player's part of an object
static inline Struct_80120D98* fn_playerPart(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    if (o == 0) {
        return 0;
    }
    if ((unsigned int)o->fn_vt44() != 0x3F) {
        return 0;
    }
    return static_cast<Struct_80120D98*>(o->unk34);
}

// Gets where o is, and which way it faces
static inline void fn_getPosition(Struct_80021F3C* o, Struct_80007C74& out) {
    // NON-MATCHING: first draft
    const RwV3d& pos = o->unk6C->unk10.unk30;
    out.x = pos.x;
    out.y = pos.y;
    out.z = pos.z;
}
static inline void fn_getFacing(Struct_80021F3C* o, Struct_80007C74& out) {
    // NON-MATCHING: first draft
    const RwV3d& facing = o->unk6C->unk10.unk20;
    out.x = facing.x;
    out.y = facing.y;
    out.z = facing.z;
}

// 0x80120D98
// Releases the player's part
Struct_80120D98::~Struct_80120D98() {
}

// 0x80120E1C
// Makes the player's part for o from its data
Struct_80120D98* fn_80120E1C(Struct_80021F3C* o, Struct_80022270* objectData) {
    // NON-MATCHING: first draft
    Struct_80120E1C_Data* data = reinterpret_cast<Struct_80120E1C_Data*>(objectData);
    Struct_80120D98* p = (Struct_80120D98*)fn_800959F4(sizeof(Struct_80120D98), 0);
    new (p) Struct_80120D98;
    p->fn_vt10(o);
    p->fn_800BEBE8(data, true);
    Struct_80031DC8* mover = o->unk28;
    if (mover != 0 && mover->fn_vt4C() == 3) {
        o->unk28->fn_vt64(0x409);
    }
    p->unk66C.unk0 = data->unkC4;
    p->unk66C.unk8 = data->unkC8;
    RwFrame* frame = o->unk6C;
    p->unk678.x = frame->unk10.unk30.x;
    p->unk678.y = frame->unk10.unk30.y;
    p->unk678.z = frame->unk10.unk30.z;
    p->unk694.x = p->unk678.x;
    p->unk694.y = p->unk678.y;
    p->unk694.z = p->unk678.z;
    fn_80125604(lbl_804E6770);
    return p;
}

// 0x80121038
// Releases it
void Struct_80120D98::fn_vt0C() {
    this->~Struct_80120D98();
    fn_80095A24(this);
}

// 0x8012107C
// Switches it on: finds the manager's object, and hands itself over to it
bool Struct_80120D98::fn_vt14() {
    bool on = Struct_800BE874::fn_vt14();
    Struct_8005DF84* world = fn_object()->unk50;
    Struct_80021F3C* manager = world->fn_8005E4E0(unk66C.unk0);
    if (manager != 0 && manager->fn_vt44() == 0x4Fu) {
        unk66C.unk4 = manager;
        static_cast<Struct_8016A718*>(manager->unk34)->fn_8016AAD8(fn_object());
    }
    return on;
}

// 0x80121108
void Struct_80120D98::fn_vt18() {
    Struct_800BE874::fn_vt18();
}

// 0x80121128
// Sets the names of the animations: idle, walk, run and turn, and Repair1 to Repair11
void Struct_80120D98::fn_vt58() {
    unk39C[0].unk14 = 2;
    unk39C[0].unk28 = "Idle";
    unk39C[1].unk14 = 2;
    unk39C[1].unk28 = "Walk";
    unk39C[2].unk14 = 2;
    unk39C[2].unk28 = "Run";
    unk39C[3].unk14 = 2;
    unk39C[3].unk28 = "Turn";
    for (int i = 4; i <= 14; i++) {
        char name[32];
        sprintf(name, "Repair%d", i - 3);
        unk39C[i].unk14 = 2;
        unk39C[i].unk28 = name;
    }
}

// 0x80121220
// Steps it on by dt: does what its state says, and works out how fast it is going
void Struct_80120D98::fn_vt2C(float dt) {
    switch (unk684) {
    case 0:
    default:
        fn_80121334(dt);
        break;
    case 1:
        fn_801221E0();
        break;
    case 2:
        fn_80122CC4(dt);
        break;
    }
    float step = dt;
    Struct_80007C74 pos = fn_posOf(fn_object());
    unk688 = pos - unk694;
    unk694 = pos;
    if (step < 0.000001f) {
        step = 0.001f;
    }
    unk688 *= 1.0f / step;
    fn_vt70(dt);
}

// 0x80121334
// Walks about: steered by the pad along the camera's right, or by its own decisions, kept apart
// from the other player, then plays the walking animations and checks for the repair gesture
void Struct_80120D98::fn_80121334(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* self = fn_object();
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(self->unk28);
    Struct_8001DA18* anim = self->unk30;
    fn_800BF8D8(&unk39C[2]);

    if (unk148 >= 0) {
        Struct_8010BFDC* drawer = lbl_804E6A20->fn_get(unk14C);
        Struct_80023FF8* camera = drawer != 0 ? drawer->fn_8010C1A0() : 0;
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            float stick = pad->fn_80029FFC(0) / 127.0f;
            pad->fn_80029FFC(1);
            if (camera != 0) {
                // Walks along the camera's right, up to its top speed
                RwMatrix* ltm = RwFrameGetLTM(camera->unk6C);
                Struct_80007C74 right(ltm->unk0.x, 0.0f, ltm->unk0.z);
                Struct_80007C74 dir(0.0f, 0.0f, 0.0f);
                fn_normalize(right);
                right *= -stick;
                dir += right;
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
                fn_normalize(dir);
                mover->fn_vt98(speed);
                if (speed > 0.000001f) {
                    mover->fn_vt8C(&dir);
                    mover->fn_vt54(1);
                    // Pushed off the other player standing in its way
                    Struct_80007C74 start = unk678;
                    Struct_80007C74 pos = fn_posOf(self);
                    Struct_80021F3C* manager = fn_getObject(unk66C.unk4);
                    if (manager->fn_vt44() == 0x4Fu) {
                        Struct_80021F3C* other = static_cast<Struct_8016A718*>(manager->unk34)->fn_8016AB28(self);
                        if (other != 0) {
                            Struct_80007C74 otherPos = fn_posOf(other);
                            if (fabsf(otherPos.x - pos.x) < 1.0f) {
                                Struct_80007C74 facing = fn_facing(self);
                                Struct_80007C74 toOther = fn_normalized(otherPos - pos);
                                if (fn_dot(toOther, facing) > 0.0f) {
                                    if (other->unk28->fn_vt50() != 0) {
                                        if (facing.x > 0.0f) {
                                            start.z += 1.0f;
                                        } else {
                                            start.z -= 1.0f;
                                        }
                                    } else if (otherPos.z < unk678.z) {
                                        start.z += 1.0f;
                                    } else {
                                        start.z -= 1.0f;
                                    }
                                }
                            }
                        }
                    }
                    pos -= start;
                    pos.x = 0.0f;
                    pos.y = 0.0f;
                    pos *= -0.25f;
                    mover->fn_vt118(&pos, true);
                } else {
                    mover->fn_vt54(0);
                }
            }
        } else {
            mover->fn_vt54(0);
        }
        // Stops when it's walking away from the other player's side
        if (mover->fn_vt50() != 0) {
            Struct_80021F3C* manager = fn_getObject(unk66C.unk4);
            if (manager != 0 && manager->fn_vt44() == 0x4Fu) {
                Struct_80021F3C* other = static_cast<Struct_8016A718*>(manager->unk34)->fn_8016AB28(self);
                if (other != 0) {
                    Struct_80007C74 toOther = fn_posOf(other);
                    Struct_80007C74 pos = fn_posOf(self);
                    toOther -= pos;
                    float dist = fn_normalize(toOther);
                    float limit = unk66C.unk8;
                    if (static_cast<Struct_80120D98*>(other->unk34)->unk148 < 0) {
                        limit += 1.0f;
                    }
                    if (dist > limit) {
                        Struct_80007C74 target(*mover->fn_vt80());
                        if (fn_dot(target, toOther) < 0.0f) {
                            mover->fn_vt54(0);
                        }
                    }
                }
            }
        }
        unk68.fn_8001CE00(anim);
        fn_801248E4(mover, anim);
        unk68.fn_8001CE54();
    } else {
        fn_80123548(dt);
        unk68.fn_8001CE00(anim);
        fn_801248E4(mover, anim);
        unk68.fn_8001CE54();
        if (mover->fn_vt50() != 0) {
            // Kept off the other player in the same way
            Struct_80007C74 start = unk678;
            Struct_80007C74 pos = fn_posOf(self);
            Struct_80021F3C* manager = fn_getObject(unk66C.unk4);
            if (manager->fn_vt44() == 0x4Fu) {
                Struct_80021F3C* other = static_cast<Struct_8016A718*>(manager->unk34)->fn_8016AB28(self);
                if (other != 0) {
                    Struct_80007C74 otherPos = fn_posOf(other);
                    if (fabsf(otherPos.x - pos.x) < 1.0f) {
                        Struct_80007C74 facing = fn_facing(self);
                        Struct_80007C74 toOther = fn_normalized(otherPos - pos);
                        if (fn_dot(toOther, facing) > 0.0f) {
                            if (other->unk28->fn_vt50() != 0) {
                                if (facing.x > 0.0f) {
                                    start.z += 1.0f;
                                } else {
                                    start.z -= 1.0f;
                                }
                            } else if (otherPos.z < unk678.z) {
                                start.z += 1.0f;
                            } else {
                                start.z -= 1.0f;
                            }
                        }
                    }
                }
            }
            pos -= start;
            pos.x = 0.0f;
            pos.y = 0.0f;
            pos *= -0.25f;
            mover->fn_vt118(&pos, true);
        }
    }
    if (fn_80122248(dt)) {
        fn_setState(2);
    }
}

// 0x801221E0
// Plays the walking animations while a script has it
void Struct_80120D98::fn_801221E0() {
    Struct_80021F3C* self = fn_object();
    Struct_8001DA18* anim = self->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(self->unk28);
    unk68.fn_8001CE00(anim);
    fn_801248E4(mover, anim);
    unk68.fn_8001CE54();
}

// 0x80122248
// Whether the pad's gesture (a button, a circle of the stick, or a flick of it) or the computer's
// delay says it should repair
bool Struct_80120D98::fn_80122248(float dt) {
    // NON-MATCHING: first draft
    if (unk148 >= 0) {
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            switch (unk6A0.unk18) {
            case 1:
                if (fn_pressed(pad, 0x3C) || fn_pressed(pad, 0x3D) || fn_pressed(pad, 0x3E) ||
                    fn_pressed(pad, 0x3F)) {
                    return true;
                }
                break;
            case 2: {
                float sx = pad->fn_80029FFC(2) / 127.0f;
                float sy = pad->fn_80029FFC(3) / 127.0f;
                float len = sqrtf(sx * sx + sy * sy);
                if (len > 0.5f) {
                    float inv = 1.0f / len;
                    sx *= inv;
                    sy *= inv;
                    if (sx * unk6A0.unk68 + sy * unk6A0.unk6C > 0.707f) {
                        switch (unk6A0.unk64) {
                        case 0:
                            unk6A0.unk68 = 1.0f;
                            unk6A0.unk6C = 0.0f;
                            unk6A0.unk64++;
                            break;
                        case 1:
                            unk6A0.unk68 = 0.0f;
                            unk6A0.unk6C = -1.0f;
                            unk6A0.unk64++;
                            break;
                        case 2:
                            unk6A0.unk68 = -1.0f;
                            unk6A0.unk6C = 0.0f;
                            unk6A0.unk64++;
                            break;
                        default:
                            unk6A0.unk68 = 0.0f;
                            unk6A0.unk6C = 1.0f;
                            unk6A0.unk64 = 0;
                            return true;
                        }
                    }
                }
                break;
            }
            case 3: {
                float flick = pad->fn_80029FFC(3) / 127.0f;
                if (unk6A0.unk64 != 0) {
                    if (flick > 0.5f) {
                        unk6A0.unk64 = 0;
                        return true;
                    }
                } else if (flick < -0.5f) {
                    unk6A0.unk64 = 1;
                }
                break;
            }
            }
        }
    } else if (fn_getObject(unk710.unk4) != 0) {
        unk710.unkC += dt;
        float limit = 1.0f - fn_800BF968(3, 0, unk150);
        switch (unk6A0.unk18) {
        case 1:
            break;
        case 2:
            limit *= 3.0f;
            break;
        case 3:
            limit *= 2.0f;
            break;
        default:
            unk710.unkC = 0.0f;
            break;
        }
        if (unk710.unkC > limit) {
            unk710.unkC = 0.0f;
            return true;
        }
    }
    return false;
}

// 0x80122758
// Tells the target's script it's being repaired: OnRepair(this player, how well it does it, a name)
void Struct_80120D98::fn_80122758(Struct_80021F3C* self, Struct_80021F3C* target, float strength) {
    if (target != 0) {
        Struct_8004729C* targetScript = static_cast<Struct_8004729C*>(target->unk24);
        Struct_8004729C* selfScript = static_cast<Struct_8004729C*>(self->unk24);
        if (targetScript != 0 && selfScript != 0) {
            if (gmCallScript::BeginObject("OnRepair", &targetScript->unk18, targetScript->fn_8004724C(),
                                          true)) {
                gmCallScript::Thread()->m_user = (int)target;
                gmCallScript::AddParamUser(selfScript->fn_8004724C());
                gmCallScript::AddParamFloat(strength);
                gmCallScript::AddParamString(unk6A0.unk24);
                gmCallScript::End();
            }
        }
    }
}

// 0x80122A70
// Calls a function of the player's script with the number of the animation
void Struct_80120D98::fn_80122A70(Struct_80021F3C* self, const char* name) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(self->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)self;
            gmCallScript::AddParamInt(unk6A0.unk1C);
            gmCallScript::End();
        }
    }
}

// 0x80122CC4
// Repairing: stands still, turns to the thing's facing and gets drawn in to it, plays the repair
// animation and says so to the scripts, until it's done or something takes the work away
void Struct_80120D98::fn_80122CC4(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* self = fn_object();
    Struct_8001DA18* anim = self->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(self->unk28);
    Struct_80021F3C* spot = fn_getObject(unk6A0.unk0);
    if (spot == 0) {
        if (unk6A0.unkC != 0) {
            fn_80122A70(self, "OnRepairEnd");
        }
        unk6A0.unkC = 0;
        fn_setState(0);
        return;
    }
    mover->fn_vt54(0);
    mover->fn_vt12C();
    mover->fn_vtB0(0.0f);

    // Faces the way the spot does, keeping its own size and place
    Struct_80104D88_Matrix faced = fn_matrix(spot);
    fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&faced), 0);
    Struct_80104D88_Matrix mine = fn_matrix(self);
    Struct_80007C74 pos = mine.unk0.unk30;
    Struct_80007C74 pull = faced.unk0.unk30;
    Struct_80007C74 scale;
    fn_80094F10(&mine.unk0, &scale);
    faced.unk0.unk30.x = pos.x;
    faced.unk0.unk30.y = pos.y;
    faced.unk0.unk30.z = pos.z;
    faced.unk0.unk0.x *= scale.x;
    faced.unk0.unk0.y *= scale.x;
    faced.unk0.unk0.z *= scale.x;
    faced.unk0.unk10.x *= scale.y;
    faced.unk0.unk10.y *= scale.y;
    faced.unk0.unk10.z *= scale.y;
    faced.unk0.unk20.x *= scale.z;
    faced.unk0.unk20.y *= scale.z;
    faced.unk0.unk20.z *= scale.z;
    faced.unk0.unkC &= ~0x20000;
    RwFrameTransform(self->unk6C, &faced.unk0, 0);
    // And is drawn a quarter of the way to where the spot is
    pull -= pos;
    pull *= 0.25f;
    mover->fn_vt118(&pull, false);

    if (unk148 >= 0) {
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0 && fabsf(pad->fn_80029FFC(0) / 127.0f) > 0.000001f && unk6A0.unk14 > 0.2f) {
            unk6A0.unk14 = 0.2f;
        }
    }
    Struct_80021F3C* thing = fn_getObject(unk6A0.unk4);
    if (thing != 0 && thing->fn_vt44() == 0x47u &&
        static_cast<Struct_8015B4D4*>(thing->unk34)->unk1D8 >= 0.0f) {
        if (unk6A0.unkC == 1) {
            fn_setState(0);
            return;
        }
        if (unk6A0.unk14 > 0.05f) {
            unk6A0.unk14 = 0.05f;
        }
    }
    if (fn_80122248(dt) || unk6A0.unkC == 1) {
        float length = unk6A0.unk8->unk0 != 0 ? unk6A0.unk8->unk0->unk8 : 0.0f;
        unk6A0.unk14 = unk6A0.unk20 * length;
        fn_80122758(self, thing, fn_800BF968(0, false, unk150));
    } else {
        unk6A0.unk14 -= dt;
        if (unk6A0.unk14 < 0.0f) {
            unk6A0.unkC = 0;
        }
    }
    unk68.fn_8001CE00(anim);
    unk6A0.unk8->unkC = 1.0f;
    unk68.fn_8001CE54();
    switch (unk6A0.unkC) {
    case 1:
        unk6A0.unkC = 2;
        fn_80122A70(self, "OnRepairStart");
        break;
    case 2: {
        float phase = unk6A0.unk8->unk4 != 0 ? unk6A0.unk8->unk4->fn_phase() : 0.0f;
        if (phase >= unk6A0.unk10) {
            fn_80122A70(self, "OnRepairAnimEvent");
            unk6A0.unkC = 3;
        }
        break;
    }
    case 3:
        if (unk6A0.unk10 < 0.5f) {
            float phase = unk6A0.unk8->unk4 != 0 ? unk6A0.unk8->unk4->fn_phase() : 0.0f;
            if (phase > 0.5f) {
                unk6A0.unkC = 2;
            }
        } else {
            float phase = unk6A0.unk8->unk4 != 0 ? unk6A0.unk8->unk4->fn_phase() : 0.0f;
            if (phase < 0.5f) {
                unk6A0.unkC = 2;
            }
        }
        break;
    default:
        unk68.fn_8001CE00(anim);
        unk68.fn_8001D09C(0.01f);
        unk39C[0].unkC = 1.0f;
        unk68.fn_8001CE54();
        fn_setState(0);
        fn_80122A70(self, "OnRepairEnd");
        break;
    }
    if (unk148 < 0) {
        fn_80123548(dt);
    }
}

// 0x80123548
// Chooses where the player without a pad goes: to the thing the manager has for it, to the
// spot the repair is done from, or out of the other player's way
void Struct_80120D98::fn_80123548(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* self = fn_object();
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(self->unk28);
    mover->fn_vtB8(720.0f);
    Struct_80021F3C* const manager = fn_getObject(unk66C.unk4);
    mover->fn_vt64(0x400);
    Struct_80021F3C* thing = fn_getObject(unk6A0.unk4);
    mover->fn_vt98(unk144);
    Struct_80021F3C* next = fn_getObject(unk710.unk4);
    if (next != 0 && next->fn_vt44() == 0x47u) {
        Struct_8015B4D4* nextPart = static_cast<Struct_8015B4D4*>(next->unk34);
        Struct_80021F3C* goal = fn_getObject(unk710.unk0);
        if (goal == fn_getObject(nextPart->unk1B8)) {
            if (nextPart->unk1CC < fn_800BF968(2, 0, unk150)) {
                // Still waiting its turn: stays where it is, unless the other player is too close
                mover->fn_vt54(0);
                bool wait = true;
                if (manager != 0 && manager->fn_vt44() == 0x4Fu) {
                    Struct_8016A718* m = static_cast<Struct_8016A718*>(manager->unk34);
                    Struct_80021F3C* other = m->fn_8016AB28(self);
                    if (other != 0) {
                        Struct_80120D98* otherPart = static_cast<Struct_80120D98*>(other->unk34);
                        Struct_80007C74 otherPos = fn_posOf(other);
                        Struct_80007C74 d = fn_posOf(self);
                        d -= otherPos;
                        float dist = sqrtf(d.fn_lengthSq());
                        if (dist >= 0.25f + unk66C.unk8 &&
                            (otherPart->unk148 >= 0 || !m->fn_8016AB94(self))) {
                            if (unk684 == 2) {
                                unk68.fn_8001CE00(self->unk30);
                                unk68.fn_8001D09C(0.01f);
                                unk39C[0].unkC = 1.0f;
                                unk68.fn_8001CE54();
                                fn_80122A70(self, "OnRepairEnd");
                            }
                            wait = false;
                            fn_setState(0);
                        }
                    }
                }
                if (wait) {
                    if (unk684 != 2) {
                        wait = false;
                    }
                    if (wait) {
                        return;
                    }
                }
            } else {
                if (unk684 == 2) {
                    unk68.fn_8001CE00(self->unk30);
                    unk68.fn_8001D09C(0.01f);
                    unk39C[0].unkC = 1.0f;
                    unk68.fn_8001CE54();
                    fn_80122A70(self, "OnRepairEnd");
                }
                fn_setState(0);
            }
        }
    }

    unk710.unk4 = (Struct_80021F3C*)0;
    unk710.unk8 = (Struct_80021F3C*)0;
    if (manager == 0) {
        return;
    }
    if (manager->fn_vt44() != 0x4Fu) {
        return;
    }
    Struct_8016A718* m = static_cast<Struct_8016A718*>(manager->unk34);
    float radius = fn_800BF968(1, 0, unk150);
    bool toOther = false;
    Struct_80021F3C* other = m->fn_8016AB28(self);
    if (other != 0) {
        Struct_80120D98* otherPart = static_cast<Struct_80120D98*>(other->unk34);
        m->fn_8016AB94(self);
        if (!m->fn_8016AB94(self) || otherPart->unk148 >= 0) {
            toOther = true;
        }
    }
    Struct_80021F3C* found;
    if (toOther) {
        found = m->fn_8016ACE4(other, radius, -1.0f, unk66C.unk8 - 0.05f);
    } else {
        found = m->fn_8016ABD8(radius, -1.0f);
    }
    if (found != 0 && other != 0) {
        Struct_80120D98* otherPart = static_cast<Struct_80120D98*>(other->unk34);
        bool free = !m->fn_8016AB94(self);
        if (otherPart->unk148 < 0 && free) {
            Struct_80021F3C* otherFound = fn_getObject(otherPart->unk710.unk8);
            if (otherFound == found && fn_getObject(otherPart->unk710.unk4) != otherFound &&
                fn_getObject(static_cast<Struct_8015B4D4*>(found->unk34)->unk1A4) == 0) {
                // Goes to stand behind the other player, who is heading there
                Struct_80007C74 behind = fn_posOf(other);
                Struct_80007C74 facing = fn_facing(other);
                facing *= -2.0f;
                behind += facing;
                if (fabsf(self->unk6C->unk10.unk30.x - behind.x) > 0.25f) {
                    mover->fn_vt8C(&behind);
                    mover->fn_vt54(1);
                    return;
                }
                mover->fn_vt54(0);
                return;
            }
        }
    }
    if (found != 0) {
        if (thing != found) {
            if (found->fn_vt44() == 0x47u) {
                Struct_8015B4D4* foundPart = static_cast<Struct_8015B4D4*>(found->unk34);
                Struct_80021F3C* spot = fn_getObject(foundPart->unk1B8);
                if (other != 0) {
                    Struct_80120D98* otherPart = static_cast<Struct_80120D98*>(other->unk34);
                    Struct_80021F3C* otherSpot = fn_getObject(otherPart->unk710.unk0);
                    bool free = !m->fn_8016AB94(self);
                    if (otherPart->unk148 >= 0 && fn_getObject(otherPart->unk6A0.unk4) == found) {
                        otherSpot = other->unk50->fn_8005E4E0(otherPart->unk6A0.unk24);
                        free = true;
                    }
                    if (otherSpot == spot && free) {
                        spot = fn_getObject(foundPart->unk1BC);
                        if (spot == 0) {
                            found = m->fn_8016ABD8(foundPart->unk1CC, -1.0f);
                            if (found != 0 && found->fn_vt44() == 0x47u) {
                                spot = fn_getObject(static_cast<Struct_8015B4D4*>(found->unk34)->unk1B8);
                            }
                        }
                    }
                }
                unk710.unk0 = spot;
                if (spot == 0) {
                    mover->fn_vt54(0);
                } else {
                    unk710.unk8 = found;
                    Struct_80007C74 goal = spot->unk6C->unk10.unk30;
                    mover->fn_vt8C(&goal);
                    mover->fn_vt54(1);
                }
            }
        } else {
            // Already on its way to repair it: goes to the spot it's done from
            unk710.unk8 = found;
            Struct_80007C74 goal = self->unk6C->unk10.unk30;
            bool go = false;
            Struct_80021F3C* spot = fn_getObject(unk710.unk0);
            if (spot != 0) {
                fn_getPosition(spot, goal);
                go = true;
                if (unk6A0.unk18 != 0) {
                    if (stricmp(unk6A0.unk24, spot->unk48.fn_80069074()) == 0) {
                        go = false;
                    } else {
                        Struct_80021F3C* o2 = m->fn_8016AB28(self);
                        if (o2 != 0) {
                            Struct_80120D98* o2Part = static_cast<Struct_80120D98*>(o2->unk34);
                            if (o2Part->unk148 >= 0 && fn_getObject(o2Part->unk6A0.unk4) == found &&
                                o2->unk50->fn_8005E4E0(o2Part->unk6A0.unk24) == spot && found->fn_vt44() == 0x47u) {
                                Struct_8015B4D4* foundPart = static_cast<Struct_8015B4D4*>(found->unk34);
                                if (fn_getObject(foundPart->unk1B8) == spot) {
                                    if (foundPart->unk1CC <= 0.000001f) {
                                        unk710.unk0 = foundPart->unk1BC;
                                    } else {
                                        go = false;
                                    }
                                    if (fn_getObject(unk710.unk0) == 0) {
                                        go = false;
                                    }
                                }
                            }
                        }
                    }
                }
            }
            if (go) {
                mover->fn_vt8C(&goal);
                mover->fn_vt54(1);
            } else {
                unk710.unk4 = thing;
                mover->fn_vt54(0);
                if (fn_getObject(unk710.unk0) == 0) {
                    unk710.unk4 = (Struct_80021F3C*)0;
                }
            }
            Struct_80021F3C* o3 = m->fn_8016AB28(self);
            if (o3 != 0) {
                Struct_80120D98* o3Part = static_cast<Struct_80120D98*>(o3->unk34);
                if (thing->fn_vt44() == 0x47u) {
                    Struct_8015B4D4* thingPart = static_cast<Struct_8015B4D4*>(thing->unk34);
                    if ((m->fn_8016AB94(self) || o3Part->unk148 >= 0) &&
                        spot == fn_getObject(thingPart->unk1BC) && fn_getObject(o3Part->unk6A0.unk4) != thing) {
                        unk710.unk0 = thingPart->unk1B8;
                        unk710.unk4 = (Struct_80021F3C*)0;
                    }
                }
            }
        }
    } else {
        unk710.unk0 = (Struct_80021F3C*)0;
        mover->fn_vt54(0);
    }

    // Keeps clear of the other player
    Struct_80021F3C* o4 = m->fn_8016AB28(self);
    if (o4 != 0) {
        Struct_80120D98* o4Part = static_cast<Struct_80120D98*>(o4->unk34);
        unsigned int moving = mover->fn_vt50() != 0;
        Struct_80007C74 otherPos = fn_posOf(o4);
        Struct_80007C74 pos = fn_posOf(self);
        pos -= otherPos;
        float dist = sqrtf(pos.fn_lengthSq());
        if (dist >= unk66C.unk8) {
            if (o4Part->unk148 >= 0 || !m->fn_8016AB94(self)) {
                if (!moving) {
                    mover->fn_vt8C(&otherPos);
                    mover->fn_vt54(1);
                    return;
                }
                float aim = mover->fn_vt80()->x;
                pos += otherPos;
                if ((pos.x < otherPos.x && aim < pos.x) || (pos.x > otherPos.x && aim > pos.x)) {
                    bool coming = false;
                    Struct_80007C74* vel = static_cast<Struct_800331EC*>(o4->unk28)->fn_vtFC();
                    float speed = sqrtf(vel->x * vel->x + vel->y * vel->y + vel->z * vel->z);
                    if (o4Part->unk684 == 0) {
                        speed = fabsf(o4Part->unk688.x);
                    }
                    if (speed > 0.000001f) {
                        pos -= otherPos;
                        fn_normalize(pos);
                        fn_getFacing(o4, otherPos);
                        if (fn_dot(otherPos, pos) < -0.5f) {
                            coming = true;
                        }
                    }
                    fn_getPosition(o4, otherPos);
                    mover->fn_vt8C(&otherPos);
                    if (coming) {
                        mover->fn_vt54(1);
                    } else {
                        mover->fn_vt54(2);
                    }
                }
            }
        } else if (dist < 1.0f && !moving && unk684 != 2 &&
                   (o4Part->unk148 >= 0 || !m->fn_8016AB94(self))) {
            // Steps a unit further away from it
            Struct_80007C74 away = pos * (1.0f / dist);
            pos += otherPos;
            away += pos;
            mover->fn_vt8C(&away);
            mover->fn_vt54(1);
        }
    }
}

// 0x801248E4
// Plays the walking animations by how fast it goes: the turn when it's turning, and the blend
// from idle to walk to run
void Struct_80120D98::fn_801248E4(Struct_800331EC* mover, Struct_8001DA18* anim) {
    Struct_80007C74* vel = mover->fn_vtFC();
    float speed = sqrtf(vel->x * vel->x + vel->y * vel->y + vel->z * vel->z);
    if (unk684 == 0) {
        speed = fabsf(unk688.x);
    }
    if (mover->fn_vt50() & 4) {
        unk39C[3].unkC = 1.0f;
        return;
    }
    if (unk68.fn_8001CF74(speed, &unk39C[0], &unk39C[1])) {
        if (speed > 0.001f) {
            unk39C[1].unkC = 1.0f;
            unk39C[0].unkC = -1.0f;
            anim->fn_vt64(speed, 8);
        }
    } else if (!unk68.fn_8001CF74(speed, &unk39C[1], &unk39C[2]) &&
               unk68.fn_8001CF74(speed, &unk39C[2], 0)) {
        anim->fn_vt64(speed, 0x10);
    }
}

// 0x80124B30
// Sets the player's scripted state (arg 0): a script has it walk itself, or gives it back
int fn_80124B30(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_80120D98* p = fn_playerPart(o);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    if (on != 0) {
        p->fn_setState(1);
    } else {
        p->fn_setState(0);
    }
    return GM_OK;
}

// 0x80124D78
// Sets what the player repairs: the object's and the place's names, the animation, how far into
// it the repair happens, how the gesture goes and how long it takes
int fn_80124D78(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(6);
    GM_CHECK_STRING_PARAM(thingName, 0);
    GM_CHECK_STRING_PARAM(spotName, 1);
    GM_CHECK_INT_PARAM(anim, 2);
    GM_CHECK_FLOAT_PARAM(fraction, 3);
    GM_CHECK_INT_PARAM(gesture, 4);
    GM_CHECK_INT_PARAM(count, 5);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_80120D98* p = fn_playerPart(o);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    p->fn_resetRepair();
    if (thingName[0] != 0) {
        p->unk6A0.unk4 = p->fn_object()->unk50->fn_8005E4E0(thingName);
        if (fn_getObject(p->unk6A0.unk4) == 0) {
            p->fn_resetRepair();
            return GM_EXCEPTION;
        }
    } else {
        p->fn_resetRepair();
        return GM_EXCEPTION;
    }
    if (spotName[0] != 0) {
        p->unk6A0.unk0 = p->fn_object()->unk50->fn_8005E4E0(spotName);
        if (fn_getObject(p->unk6A0.unk0) == 0) {
            p->fn_resetRepair();
            return GM_EXCEPTION;
        }
    } else {
        p->fn_resetRepair();
        return GM_EXCEPTION;
    }
    int index = anim + 3;
    if (index < 4 || index > 14) {
        p->fn_resetRepair();
        return GM_EXCEPTION;
    }
    p->unk6A0.unk1C = anim;
    p->unk6A0.unk8 = &p->unk39C[index];
    if (fraction >= 0.0f && fraction <= 1.0f) {
        p->unk6A0.unk10 = fraction;
    } else {
        p->fn_resetRepair();
        return GM_EXCEPTION;
    }
    if (gesture >= 1 && gesture <= 3) {
        p->unk6A0.unk18 = gesture;
    } else {
        p->fn_resetRepair();
        return GM_EXCEPTION;
    }
    if (count > 0) {
        p->unk6A0.unk20 = count;
    } else {
        p->fn_resetRepair();
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x80125330
// Takes what the player repairs away
int fn_80125330(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_80120D98* p = fn_playerPart(o);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    p->fn_resetRepair();
    return GM_OK;
}

// 0x80125408
// Sets the name of the repair spot the player's script heads for (arg 0)
int fn_80125408(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    Struct_80120D98* p = fn_playerPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (p == 0) {
        return GM_EXCEPTION;
    }
    strcpy(p->unk6A0.unk24, name);
    return GM_OK;
}

// 0x801254E0
// Gives the script the manager's object the player works for
int fn_801254E0(gmThread* a_thread) {
    Struct_80120D98* p = fn_playerPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (p == 0) {
        return GM_EXCEPTION;
    }
    Struct_80021F3C* manager = fn_getObject(p->unk66C.unk4);
    if (manager != 0) {
        Struct_8004729C* script = static_cast<Struct_8004729C*>(manager->unk24);
        if (script != 0) {
            a_thread->PushUser(script->fn_8004724C());
        }
    }
    return GM_OK;
}

// 0x80125604
// Registers the scripts' functions for the player
void fn_80125604(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039BF30, 5);
}

// The player's data in the unit's tables
gmFunctionEntry lbl_8039BF30[] = {
    {"MM_Player_SetScriptedState", fn_80124B30},
    {"MM_Player_SetRepairTarget", fn_80124D78},
    {"MM_Player_ClearRepairTarget", fn_80125330},
    {"MM_Player_SetRepairLocation", fn_80125408},
    {"MM_Player_GetManagerObject", fn_801254E0},
};

// 0x80125654
// The array of animations the player blends (and how many)
Struct_8001C9D4* Struct_80120D98::fn_vt54(int* count) {
    *count = 15;
    return unk39C;
}
