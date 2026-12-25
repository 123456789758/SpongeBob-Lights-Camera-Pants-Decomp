// Tethered & Weathered: The tightrope walker's behaviour part: its animations (idle, run, jump,
// fall, picking up and holding the kite, launching), its pad or its own decisions steering it along
// the rope, keeping it apart from the other walker, the tumble off the rope, and the scripts'
// functions for switching its control, its scripted state and the change over. The file name and
// the names in it are made up.
// NON-MATCHING: 4 functions
#include "game/minigames/bonus/tetheredandweathered/unk_800F6150.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800F8B90.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800FCFA0.h"
#include "game/system/unk_800CB2A0.h"
#include "game/minigames/bonus/tetheredandweathered/unk_8011154C.h"
#include "game/unk_ids.h"
#include "engine/math/unk_80007C74.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/camera/unk_8004CF80.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "engine/input/unk_8006FB30.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/memory/unk_8009597C.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>

// Its owner
inline Struct_800FCFFC* Struct_800F6150::fn_owner() {
    return static_cast<Struct_800FCFFC*>(Struct_80023F8C::unk4);
}

extern "C" {
RwMatrix* RwFrameGetLTM(RwFrame* frame);
}

// The limits the walker's slide is kept to
float lbl_804E5860 = -1.0f;
float lbl_804E5864 = 1.0f;

// Whether a pad's button was pressed this frame (through the pad's button map)
static bool fn_pressed(Struct_80029550* pad, int button) {
    unsigned char mapped = pad->unkC != 0 ? pad->unkC[button] : button;
    int bit = 1 << mapped;
    return (pad->unk18 & bit) != 0 && (pad->unk14 & bit) == 0;
}

// The sign of v: 1, -1, or 0
static inline float fn_sign(float v) {
    if (v > 0.0f) {
        return 1.0f;
    }
    if (v < -0.0f) {
        return -1.0f;
    }
    return 0.0f;
}

// The lesser and the greater of two
static inline float fn_least(float a, float b) {
    return a < b ? a : b;
}
static inline float fn_most(float a, float b) {
    return a > b ? a : b;
}

// Whether the kite has come down (it falls, has crashed, or is being carried back)
static inline bool fn_isDown(Struct_800F8B90* kite) {
    return kite->unk560 == 3 || kite->unk560 == 4 || kite->unk560 == 5 || kite->unk560 == 6;
}

// The walker's part of an object (0 if it isn't a walker)
static inline Struct_800F6150* fn_walkerOf(Struct_80021F3C* o) {
    if (o != 0 && o->fn_vt44() == 0x3AU) {
        return static_cast<Struct_800F6150*>(o->unk34);
    }
    return 0;
}

inline Struct_800F6150::Struct_800F6150() {
    unk550 = 0;
    unk530 = 0;
    unk534 = 0;
    unk558 = false;
    unk538 = 0;
    unk528 = 0;
    unk53C = 0.0f;
    unk540 = 0.0f;
    unk52D = true;
    unk52C = false;
    unk554 = 0.0f;
}

// 0x800F61D4
// The part for o, set up from its data
Struct_800F6150* fn_800F61D4(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_800FD148_Data* d = static_cast<Struct_800FD148_Data*>(data);
    Struct_800F6150* p = (Struct_800F6150*)fn_800959F4(sizeof(Struct_800F6150), 0);
    new (p) Struct_800F6150;
    p->fn_vt10(o);
    p->fn_800BEBE8(reinterpret_cast<Struct_800BEBE8_Data*>(data), true);
    p->unk544 = d->unkD4;
    p->unk548 = d->unkD8;
    p->unk54C = d->unkDC;
    p->unk55C = d->unkE0;
    p->unk560 = d->unkE4;
    p->unk564 = d->unkE8;
    p->unk568 = d->unkEC;
    p->unk56C = d->unkF0;
    p->unk570 = d->unkF4;
    p->unk574 = d->unkF8;
    p->unk578 = d->unkFC;
    Struct_80031DC8* mover = o->unk28;
    if (mover != 0 && mover->fn_vt4C() == 3) {
        o->unk28->fn_vt64(0x409);
    }
    RwFrame* frame = o->unk6C;
    p->unk51C = frame->unk10.unk30.x;
    p->unk520 = frame->unk10.unk30.y;
    p->unk524 = frame->unk10.unk30.z;
    fn_800F8B40(lbl_804E6770);
    return p;
}

// 0x800F6150
Struct_800F6150::~Struct_800F6150() {
}

// 0x800F6388
// Steps it on by dt: plays its animations, steers it and steps its controller on
void Struct_800F6150::fn_vt2C(float dt) {
    int slot = 1;
    if (unk530 == 4) {
        slot = 6;
    }
    fn_800BF8D8(&unk39C[slot]);
    if (unk528 <= 0) {
        Struct_80021F3C* o = Struct_80023F8C::unk4;
        if (o->unk3C != 0) {
            unk528 = o->unk3C->fn_8002D820(fn_owner()->unk8C.fn_80069074());
        }
    }
    switch (unk530) {
    case 5:
        fn_800F8320(dt);
        break;
    default:
        fn_800F6460(dt);
        break;
    }
    fn_vt70(dt);
    fn_800BEE7C(true, dt);
}

// 0x800F6460
// Steers it by the pad (or lets it choose): which way it walks, and when it fires; then plays what
// it's doing
void Struct_800F6150::fn_800F6460(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* self = Struct_80023F8C::unk4;
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(self->unk50);
    Struct_8001DA18* anim = self->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(self->unk28);
    Struct_800FCFFC* owner = fn_owner();
    Struct_80021F3C* kiteObject = fn_getObject(owner->unk94);
    Struct_800F8B90* kite = static_cast<Struct_800F8B90*>(kiteObject->unk34);
    RwMatrix* ltm = RwFrameGetLTM(self->unk6C);
    float x = ltm->unk30.x;
    float z = ltm->unk30.z;
    float facing = ltm->unk20.x;
    Struct_80007C74 kitePos(RwFrameGetLTM(kiteObject->unk6C)->unk30);
    bool jump = false;
    bool launch = false;

    if (unk550 == 0 && unk52D && (unk530 == 0 || unk530 == 4)) {
        if (unk148 >= 0) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            Struct_8010BFDC* drawer = lbl_804E6A20->fn_get(unk14C);
            Struct_80023FF8* camera = drawer != 0 ? drawer->fn_8010C1A0() : 0;
            if (pad != 0 && camera != 0 && world->unk38.unk4 == 0) {
                // Walks along the stick, up to its top speed
                float stick = pad->fn_80029FFC(0) / 127.0f;
                if (fabsf(stick) < 0.1f) {
                    stick = 0.0f;
                }
                Struct_80007C74 dir(stick * unk144, 0.0f, 0.0f);
                float scale = unk68.unkD4;
                float speed = scale * sqrtf(dir.fn_lengthSq());
                if (speed > unk144 * scale) {
                    speed = unk144 * scale;
                }
                fn_normalize(dir);
                mover->fn_vt98(speed);
                if (speed > 0.000001f) {
                    mover->fn_vt68(1);
                    mover->fn_vt8C(&dir);
                    mover->fn_vt54(1);
                } else {
                    mover->fn_vt54(0);
                }
                if (fn_pressed(pad, 0x39)) {
                    launch = true;
                }
                if (fn_pressed(pad, 0x3A) || fn_pressed(pad, 0x3B)) {
                    jump = true;
                }
            } else {
                mover->fn_vt54(0);
            }
        } else {
            unk554 += dt;
            if (unk554 > fn_800BF968(0, 0, unk150)) {
                fn_800F7578(&jump, &launch, unk554);
                unk554 = 0.0f;
            }
        }
        // Speeds up when it's turned towards the kite and the rope's out
        if (unk538 < 1 && kite->unk548 &&
            ((facing < 0.0f && x < kitePos.x) || (facing >= 0.0f && x >= kitePos.x))) {
            unk538++;
            mover->fn_vtB0(unk544 * mover->fn_vtAC());
        }
        if (!kite->unk548) {
            unk538 = 0;
        }
    } else {
        mover->fn_vt54(0);
    }

    unk68.fn_8001CE00(anim);
    bool jumping = false;
    bool onFloor = mover->fn_vt104();
    if (unk39C[2].unk10 > 0.0f && unk39C[2].unk4 != 0 && unk39C[2].fn_phase() < 0.99f) {
        if (unk39C[2].fn_phase() < 0.5f) {
            onFloor = false;
        }
        jumping = true;
        unk39C[2].unkC = 1.0f;
    }
    if (!jumping || onFloor) {
        if (unk39C[2].unk4 != 0) {
            // It lands: keeps what it had of its speed upwards, along its own up
            unk39C[2].unkC = -1.0f;
            Struct_80007C74 speed(0.0f, mover->fn_vtFC()->y, 0.0f);
            if (self != 0) {
                Struct_80031DC8_Matrix m = self->unk6C->unk10;
                m.unk30.x = 0.0f;
                m.unk30.y = 0.0f;
                m.unk30.z = 0.0f;
                fn_placeHere(&speed, &m);
            }
            float up = mover->fn_vtF8()->y;
            if (up > 0.0f) {
                speed.y += up;
            }
            mover->fn_vtF4(reinterpret_cast<RwV3d*>(&speed));
        }
        mover->fn_vt6C(0x10);
        mover->fn_vt114(true);
        if (anim != 0) {
            anim->Struct_8001BF64::unk2C = 0;
        }
        if (self->unk2C != 0) {
            self->unk2C->unk14->unk10 = 4;
        }
        jumping = false;
    }

    if (unk39C[3].unk10 > 0.0f) {
        if (unk39C[3].unk4 != 0) {
            if (unk39C[3].fn_phase() < 0.99f) {
                unk39C[3].unkC = 1.0f;
            } else {
                unk39C[3].unkC = -1.0f;
                if (unk530 == 1) {
                    unk530 = 0;
                }
            }
        } else {
            unk39C[3].unkC = -1.0f;
            if (unk530 == 1) {
                unk530 = 0;
            }
        }
    }

    if (unk530 == 2) {
        // Turns to the kite, and picks it up once it's there
        mover->fn_vtB0(0.0f);
        Struct_80007C74 toKite(kitePos.x - x, 0.0f, kitePos.z - z);
        Struct_80007C74 at(ltm->unk20.x, 0.0f, ltm->unk20.z);
        float dist = fn_normalize(toKite);
        fn_normalize(at);
        if (dist < 0.2f || fn_dot(at, toKite) > 0.98f) {
            if (unk39C[4].unk10 < 0.0f && unk39C[4].unk0 != 0) {
                unk68.fn_8001D09C(0.1f);
                unk39C[4].unkC = 1.0f;
                unk530 = 3;
            }
        } else {
            mover->fn_vt6C(1);
            mover->fn_vt8C(&kitePos);
            mover->fn_vt54(2);
            unk39C[0].unkC = 1.0f;
        }
    }

    if (unk39C[4].unk10 > 0.0f) {
        if (unk39C[4].unk4 != 0) {
            if (unk39C[4].fn_phase() < 0.99f) {
                unk39C[4].unkC = 1.0f;
            } else {
                unk39C[4].unkC = -1.0f;
                if (unk530 == 3) {
                    unk530 = 4;
                }
            }
        } else {
            unk39C[4].unkC = -1.0f;
            if (unk530 == 3) {
                unk530 = 4;
            }
        }
    }

    if (unk39C[7].unk10 > 0.0f) {
        if (unk39C[7].unk4 != 0) {
            if (unk39C[7].fn_phase() > unk54C && unk530 == 4) {
                kite->fn_800FBAB4();
            }
            if (unk39C[7].fn_phase() < 0.99f) {
                unk39C[7].unkC = 1.0f;
            } else {
                unk39C[7].unkC = -1.0f;
                if (unk530 == 4) {
                    unk530 = 0;
                }
            }
        } else {
            unk39C[7].unkC = -1.0f;
            if (unk530 == 4) {
                unk530 = 0;
            }
        }
    }

    if (launch && unk530 == 4 && unk39C[7].unk10 < 0.0f) {
        Struct_8004729C* script = static_cast<Struct_8004729C*>(self->unk24);
        if (script != 0 && gmCallScript::BeginObject("OnLaunch", &script->unk18, script->fn_8004724C())) {
            gmCallScript::Thread()->m_user = (int)self;
            gmCallScript::End();
        }
        if (unk39C[7].unk0 != 0) {
            unk68.fn_8001D09C(0.1f);
            unk39C[7].unkC = 1.0f;
        }
    }
    if (!jumping && (unk530 == 0 || unk530 == 4)) {
        fn_800F7E68(mover, anim);
    }
    unk68.fn_8001CE54();
    fn_800F81C4();
}

// 0x800F7534
// Releases it
void Struct_800F6150::fn_vt0C() {
    this->~Struct_800F6150();
    fn_80095A24(this);
}

// 0x800F7578
// Chooses what to do when no pad steers it: goes where the kite is once it's crashed, runs to a clam
// it can jump for, leans into the wind when the kite's low, or else runs to where the wind blows the
// clams (or just anywhere). jump and launch are set when
// it is to do that
void Struct_800F6150::fn_800F7578(bool* jump, bool* launch, float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* self = Struct_80023F8C::unk4;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(self->unk28);
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(self->unk50);
    Struct_800FCFFC* owner = fn_owner();
    Struct_8011154C* weather = static_cast<Struct_8011154C*>(fn_getObject(owner->unk90)->unk34);
    Struct_80021F3C* kiteObject = fn_getObject(owner->unk94);
    Struct_800F8B90* kite = static_cast<Struct_800F8B90*>(kiteObject->unk34);
    Struct_80007C74 pos(RwFrameGetLTM(self->unk6C)->unk30);
    Struct_80007C74 kitePos(RwFrameGetLTM(kiteObject->unk6C)->unk30);
    mover->fn_vt98(unk144);

    // The wind, with the gust
    float wind;
    if (weather->unk154 < 0.0f) {
        wind = weather->unk154 - weather->unk16C * weather->unk164;
    } else {
        wind = weather->unk154 + weather->unk16C * weather->unk164;
    }
    RwV3d target;
    bool follow = true;
    bool go = false;
    float dir = 0.0f;
    if (unk558) {
        follow = false;
        if (kite->unk560 == 7 || kite->unk560 == 0) {
            unk558 = false;
        }
        if (unk530 != 4) {
            go = true;
            target.x = kitePos.x;
            target.y = kitePos.y;
            target.z = kitePos.z;
        } else {
            *launch = true;
        }
    } else if (fn_isDown(kite)) {
        unk558 = true;
        return;
    } else if (!kite->unk548 && kitePos.y < unk55C) {
        go = false;
        dir = wind > 0.0f ? -1.0f : 1.0f;
    } else {
        Struct_80007C74 clam(pos);
        if (weather->fn_80116450(&clam.x) && clam.x > unk574 && clam.x < unk578) {
            go = true;
            target.x = clam.x;
            target.y = clam.y;
            target.z = clam.z;
            if (clam.y > unk568 && clam.y < unk56C) {
                *jump = true;
            }
        } else if (!kite->unk548) {
            go = false;
            dir = wind > 0.0f ? -1.0f : 1.0f;
        } else {
            // Looks for a clam near the kite, on the side the wind blows to
            for (unsigned int i = 0; i < weather->unk170.unk4; i++) {
                Struct_80021F3C* o = fn_getObject(weather->unk170.unk0[i].unk0);
                if (o != 0) {
                    float x = o->unk6C->unk10.unk30.x;
                    float away = x - kitePos.x;
                    if (fn_sign(away) == fn_sign(wind) && fabsf(away) < 4.0f) {
                        dir = fn_sign(x - kitePos.x);
                        break;
                    }
                }
            }
            if (dir == 0.0f && kite->unk64C > 0) {
                // Keeps to the side of the other walker the wind blows to
                bool found = false;
                float otherX;
                for (unsigned int i = 0; i < world->unk18C.unk4; i++) {
                    Struct_80026CAC h = world->unk18C.unk0[i];
                    Struct_80021F3C* o = fn_getObject(h);
                    if (o != 0 && o->fn_vt44() == 0x3AU && o != self) {
                        found = true;
                        otherX = RwFrameGetLTM(o->unk6C)->unk30.x;
                    }
                }
                if (found) {
                    dir = fn_sign(pos.x + wind - otherX);
                }
            }
            if (dir == 0.0f) {
                // Now and then picks a way at random
                if (fn_randRange(0.0f, 1.0f) < 0.2f) {
                    if (fn_randRange(0.0f, 1.0f) < 0.53f) {
                        unk53C = -fn_sign(wind);
                    } else {
                        unk53C = fn_sign(wind);
                    }
                }
                dir = unk53C;
            }
        }
    }

    unk540 = fn_least(lbl_804E5864, fn_most(lbl_804E5860, unk540 + 2.0f * (dir * dt)));
    if (go) {
        target.y = 0.0f;
        mover->fn_vt6C(1);
        mover->fn_vt8C(reinterpret_cast<Struct_80007C74*>(&target));
        mover->fn_vt54(1);
    } else if (unk540 != 0.0f) {
        mover->fn_vt68(1);
        Struct_80007C74 v(unk540, 0.0f, 0.0f);
        mover->fn_vt8C(&v);
        mover->fn_vt54(1);
    } else {
        Struct_80007C74 away(kitePos.x - pos.x, 0.0f, kitePos.z - pos.z);
        if (sqrtf(away.fn_lengthSq()) < 1.0f) {
            follow = false;
        }
        if (follow) {
            mover->fn_vt6C(1);
            mover->fn_vt8C(&kitePos);
            mover->fn_vt54(2);
        } else {
            mover->fn_vt54(0);
        }
    }
    if (kite->unk560 != 6) {
        Struct_80007C74 here(RwFrameGetLTM(Struct_80023F8C::unk4->unk6C)->unk30);
        if (static_cast<Struct_8011154C*>(fn_getObject(owner->unk90)->unk34)->fn_80116350(&here.x, unk570)) {
            *jump = true;
        }
    }
}

// 0x800F7E68
// Plays the walking animations by how fast it goes, and tells the script when it starts and stops
void Struct_800F6150::fn_800F7E68(Struct_800331EC* mover, Struct_8001DA18* anim) {
    // NON-MATCHING: first draft
    float speed = fabsf(mover->fn_vtFC()->x);
    int from = 0;
    int to = 1;
    if (unk530 == 4) {
        from = 5;
        to = 6;
    }
    if (speed < 0.01f) {
        unk39C[from].unkC = 1.0f;
        unk39C[to].unkC = -1.0f;
    } else {
        if (unk68.fn_8001CF74(speed, &unk39C[from], &unk39C[to])) {
            anim->fn_vt64(speed, 0x10);
        } else {
            anim->fn_vt64(speed, 0x10);
            unk39C[from].unkC = -1.0f;
            unk39C[to].unkC = 1.0f;
        }
    }
    bool running = unk39C[to].unkC > 0.15;
    if (running != unk52C) {
        unk52C = running;
        const char* name = "OnRunStop";
        if (running) {
            name = "OnRunStart";
        }
        Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
        if (script != 0 && gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C())) {
            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
            gmCallScript::End();
        }
    }
}

// 0x800F81C4
// Keeps it from standing on the other walker: pushes it along the rope away from it
void Struct_800F6150::fn_800F81C4() {
    // NON-MATCHING: first draft
    Struct_80021F3C* self = Struct_80023F8C::unk4;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(self->unk28);
    if (mover != 0) {
        float otherX = 0.0f;
        Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(self->unk50);
        Struct_80021F3C* other;
        for (unsigned int i = 0; i < world->unk18C.unk4; i++) {
            Struct_80026CAC h = world->unk18C.unk0[i];
            other = fn_getObject(h);
            if (other != self && other->fn_vt44() == 0x3AU) {
                otherX = other->unk6C->unk10.unk30.x;
                break;
            }
        }
        Struct_80007C74 pos(self->unk6C->unk10.unk30);
        float push = 0.0f;
        float gap = 2.0f - fabsf(otherX - pos.x);
        if (gap > 0.0f) {
            push += gap * 0.2f;
            if ((int)other > (int)self) {
                push = -push;
            }
        }
        Struct_80007C74 v(0.0f, 0.0f, (unk524 + push) - pos.z);
        mover->fn_vt118(&v, true);
    }
}

// 0x800F8320
// Plays its animations while the script has it
void Struct_800F6150::fn_800F8320(float dt) {
    Struct_80021F3C* self = Struct_80023F8C::unk4;
    Struct_8001DA18* anim = self->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(self->unk28);
    unk68.fn_8001CE00(anim);
    fn_800F7E68(mover, anim);
    unk68.fn_8001CE54();
}

// 0x800F8388
// Sets the names of its animations and what each does (which sets of bones, and how it blends)
void Struct_800F6150::fn_vt58() {
    unk39C[0].unk28 = "Idle";
    unk39C[0].unk14 = 2;
    unk39C[1].unk28 = "Run";
    unk39C[1].unk14 = 2;
    unk39C[2].unk28 = "Jump";
    unk39C[2].unk14 = 8;
    unk39C[2].unk18 = 0.0f;
    unk39C[2].unk1C = 20.0f;
    unk39C[3].unk28 = "Fall";
    unk39C[3].unk14 = 8;
    unk39C[3].unk18 = 0.1f;
    unk39C[3].unk1C = 0.4f;
    unk39C[4].unk28 = "PickUpKite";
    unk39C[4].unk14 = 8;
    unk39C[4].unk18 = 0.1f;
    unk39C[4].unk1C = 0.4f;
    unk39C[5].unk28 = "HoldKiteIdle";
    unk39C[5].unk14 = 2;
    unk39C[6].unk28 = "HoldKiteRun";
    unk39C[6].unk14 = 2;
    unk39C[7].unk28 = "Launch";
    unk39C[7].unk14 = 8;
    unk39C[7].unk18 = 0.1f;
    unk39C[7].unk1C = 0.4f;
}

// 0x800F84D0
// Starts the tumble
void Struct_800F6150::fn_800F84D0() {
    if (unk530 != 1) {
        unk68.fn_8001CE00(Struct_80023F8C::unk4->unk30);
        if (unk39C[3].unk10 < 0.0f && unk39C[3].unk0 != 0) {
            unk68.fn_8001D09C(0.1f);
            unk39C[3].unkC = 1.0f;
            unk530 = 1;
            Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
            if (script != 0 && gmCallScript::BeginObject("OnTumble", &script->unk18, script->fn_8004724C())) {
                gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                gmCallScript::End();
            }
        }
        unk68.fn_8001CE54();
    }
}

// 0x800F8764
// Whether it has the kite (it's picking it up, or holds it)
bool Struct_800F6150::fn_800F8764() {
    return unk530 == 3 || unk530 == 4;
}

// 0x800F8784
// Goes to pick up the kite (true once it's picking it up, and past the point where it has it)
bool Struct_800F6150::fn_800F8784() {
    if (unk530 == 0) {
        unk530 = 2;
        return false;
    }
    if (unk530 == 3 && unk39C[4].unk10 > 0.0f && unk39C[4].unk4 != 0 && unk39C[4].fn_phase() > unk548) {
        return true;
    }
    return false;
}

// 0x800F87F4
// Switches whether the walker with the given number is steered by a script (arg 0)
int fn_800F87F4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_800F6150* p = fn_walkerOf(o);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    p->unk52D = on != 0;
    return GM_OK;
}

// 0x800F88C4
// Hands the walker over to the script's own state, or back
int fn_800F88C4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_800F6150* p = fn_walkerOf(o);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    if ((on != 0) != (p->unk530 == 5)) {
        Struct_80031DC8* mover = p->Struct_80023F8C::unk4->unk28;
        if (on != 0) {
            p->unk534 = mover->fn_vt60();
            mover->fn_vt64(0x400);
            static_cast<Struct_800331EC*>(mover)->fn_vt98(p->unk144);
            p->unk530 = 5;
        } else {
            mover->fn_vt64(p->unk534);
            static_cast<Struct_800331EC*>(mover)->fn_vt98(0.0f);
            p->unk530 = 0;
        }
        mover->fn_vt54(0);
    }
    return GM_OK;
}

// 0x800F8A5C
// Starts the change over (if the script gave a true flag)
int fn_800F8A5C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_800F6150* p = fn_walkerOf(o);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    bool on = false;
    if (a_thread->GetNumParams() > 0) {
        GM_CHECK_INT_PARAM(flag, 0);
        on = flag != 0;
    }
    if (on) {
        p->unk550 = 1;
    }
    return GM_OK;
}

gmFunctionEntry lbl_8039B810[] = {
    {"TW_GroundPlayerSetControl", fn_800F87F4},
    {"TW_GroundPlayerSetScriptedState", fn_800F88C4},
    {"TW_GroundPlayerBeginChangeOver", fn_800F8A5C},
};

// 0x800F8B40
// Registers the scripts' functions for the walker
void fn_800F8B40(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039B810, 3);
}

// 0x800F8B80
// The array of animations the walker blends (and how many)
Struct_8001C9D4* Struct_800F6150::fn_vt54(int* count) {
    *count = 8;
    return unk39C;
}
