// Surface Tension: The players: a part that walks its character about steered by a pad (or by
// itself, going after the holes' bubbles), lets it wind up and dash, swipe at bubbles, fall down a
// hole and come out of it, get knocked about, trapped in a bubble and zapped, and keeps the score
// it earns. A state machine of 12 states runs it, each state blends its own animations, and the
// scripts of its object are told about everything that happens. Also the scripts' functions for it
// (the score, speeding it up, freezing it, making it invincible). The file name and the names in it
// are made up.
// NON-MATCHING: 19 functions
#include "game/system/unk_800CB2A0.h"
#include "game/minigames/chumbucket/surfacetension/unk_8012F5DC.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/minigames/chumbucket/surfacetension/unk_80127890.h"
#include "game/unk_ids.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/math/unk_80007C74.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_8001EBCC.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/system/unk_80020014.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80031170.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/sound/unk_80047788.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/files/unk_80097604.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <new>
#include "engine/physics/unk_800122D4.h"

// The vector's default constructor, inline here as in the original
inline Struct_80007C74::Struct_80007C74() {}

// A pad's button was pressed this frame, and let go of
static inline unsigned char fn_button(Struct_80029550* pad, unsigned char button) {
    return pad->unkC != 0 ? pad->unkC[button] : button;
}

static inline bool fn_pressed(Struct_80029550* pad, unsigned char button) {
    bool r = false;
    unsigned int m = 1 << fn_button(pad, button);
    if ((pad->unk18 & m) && !(pad->unk14 & m)) {
        r = true;
    }
    return r;
}

static inline bool fn_released(Struct_80029550* pad, unsigned char button) {
    bool r = false;
    unsigned int m = 1 << fn_button(pad, button);
    if (!(pad->unk18 & m) && (pad->unk14 & m)) {
        r = true;
    }
    return r;
}

// How far the pad's stick is along an axis (-1 to 1)
static inline float fn_stick(Struct_80029550* pad, int axis) {
    signed char v = pad->fn_80029FFC(axis);
    return v / 127.0f;
}

// The point t of the way from a to b
static inline Struct_80007C74 fn_between(const Struct_80007C74& a, const Struct_80007C74& b, float t) {
    return Struct_80007C74(a.x + t * (b.x - a.x), a.y + t * (b.y - a.y), a.z + t * (b.z - a.z));
}

// How far a probe goes the way of v
static inline float fn_along(const Struct_800BE874_Probe& probe, const Struct_80007C74& v) {
    return probe.unk0 * v.x + probe.unk4 * v.y + probe.unk8 * v.z;
}

// Sets where a matrix puts things
static inline void fn_moveTo(Struct_80104D88_Matrix& m, const Struct_80007C74& p) {
    m.unk0.unk30.x = p.x;
    m.unk0.unk30.y = p.y;
    m.unk0.unk30.z = p.z;
    m.unk0.unkC &= ~0x20000;
}

// Puts the object where p is
static inline void fn_placeAt(Struct_80021F3C* o, const Struct_80007C74& p) {
    Struct_80104D88_Matrix m = fn_matrix(o);
    fn_moveTo(m, p);
    RwFrameTransform(o->unk6C, &m.unk0, 0);
}

inline Struct_8012F5DC::Struct_8012F5DC() {
    // NON-MATCHING: first draft
    unk4B4 = false;
    unk4B8 = 0;
    unk4C0 = static_cast<Struct_80021F3C*>(0);
    unk3BC = 0.0f;
    unk3A0 = 1;
    unk3B4 = true;
    unk3A4 = static_cast<Struct_80021F3C*>(0);
    unk3A8 = 0.0f;
    unk428 = static_cast<Struct_80021F3C*>(0);
    unk42C = 0.0f;
    unk424 = 0.0f;
    unk44C = 0.0f;
    unk464 = 0.0f;
    unk46C = false;
    unk46D = false;
    unk470 = 0.0f;
    unk474 = 0.0f;
    unk3D8 = 0;
    unk3E0 = 0.0f;
    unk3F0 = 0;
    unk7F4 = 0;
}

// 0x8012F5DC
Struct_8012F5DC::~Struct_8012F5DC() {
}

// 0x8012F660
// Makes a player's part for o from its data
Struct_8012F5DC* fn_8012F660(Struct_80021F3C* o, Struct_8012F660_Data* data) {
    Struct_8012F5DC* p = (Struct_8012F5DC*)fn_800959F4(sizeof(Struct_8012F5DC), 0);
    new (p) Struct_8012F5DC;
    p->fn_vt10(o);
    p->fn_800BEBE8(data, true);
    p->unk478 = data->unkC4;
    p->unk47C = data->unkC8;
    p->unk480 = data->unkCC;
    p->unk484 = data->unkD0;
    p->unk3DC = data->unkD4;
    p->unk3E4 = data->unkD8;
    p->unk3E8 = data->unkDC;
    p->unk3F8 = data->unkE8;
    p->unk400 = data->unkEC;
    p->unk488 = data->unkE4;
    p->unk4BC = data->unkF0;
    p->unk48C = data->unkF4;
    p->unk490 = data->unkF8;
    p->unk494 = data->unkFC;
    p->unk498 = data->unk100;
    p->unk49C = data->unk104;
    p->unk4A0 = data->unk108;
    p->unk4A4 = data->unk10C;
    p->unk4A8 = data->unk110;
    p->unk4AC = data->unk114;
    p->unk4B0 = data->unk118;
    p->unk3C4 = data->unk11C;
    p->unk3B8 = data->unk120;
    p->unk3C0 = data->unk124;
    p->unk3CC = data->unk128;
    p->unk3B0 = data->unk12C;
    if (o->unk50->unk14 != 0) {
        if (data->unkE0 != 0) {
            p->unk3F0 = static_cast<Struct_8002A578*>(fn_80097834(data->unkE0));
        }
    }
    p->fn_8012FA80(0);
    fn_80136DD0(lbl_804E6770);
    return p;
}

// 0x8012F8C0
// Releases it
void Struct_8012F5DC::fn_vt0C() {
    this->~Struct_8012F5DC();
    fn_80095A24(this);
}

// The camera of the view its pad plays in (0 if there isn't one)
inline Struct_80023FF8* Struct_8012F5DC::fn_camera() const {
    Struct_8010BFDC* view = lbl_804E6A20->fn_get(unk14C);
    return view != 0 ? view->fn_8010C1A0() : 0;
}

// 0x8012F904
// Switches it on: finds the object that has the hole manager's part and lets it know about the
// player, and tunes what the data gave by the rumble curves
bool Struct_8012F5DC::fn_vt14() {
    // NON-MATCHING: first draft
    bool r = Struct_800BE874::fn_vt14();
    Struct_80021F3C* hole = fn_object()->unk50->fn_8005E4E0(unk4BC);
    if (hole != 0 && hole->fn_vt44() == 0x2Fu) {
        unk4C0 = hole->unk58;
        Struct_80127890* part = static_cast<Struct_80127890*>(hole->unk34);
        if (part != 0) {
            part->fn_80127D44(Struct_80026CAC(fn_object()->unk58));
        }
    }
    unk478 *= 1.0f + fn_801379E8(0);
    unk490 *= 1.0f + fn_801379E8(1);
    unk3D0 = (1.0f + fn_800BF968(2, false, unk150)) * 0.5f;
    unk3B8 *= 1.0f - fn_800BF968(3, false, unk150);
    unk3AC = (1.0f + fn_800BF968(4, false, unk150)) * 0.5f;
    if (unk3C4 <= 0.0f) {
        unk3C4 = 0.01f;
    }
    unk68.fn_8001D71C(1.0f);
    return r;
}

// 0x8012FA80
// Goes to a state: the one it leaves is told to the scripts (a wind-up that was stopped, a dash that
// ended), the mover is stopped, and what the new state starts with is set up
void Struct_8012F5DC::fn_8012FA80(int state) {
    // NON-MATCHING: first draft
    if (state == unk39C) {
        return;
    }
    Struct_80021F3C* o = fn_object();
    Struct_800331EC* mover = fn_mover();
    mover->fn_vt64(0);
    mover->fn_vt98(0.0f);
    mover->fn_vt54(0);
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (unk39C == 8 && unk3D8 == 0) {
        if (script != 0 &&
            gmCallScript::BeginObject("OnWindUpInterrupted", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::End();
        }
    }
    if (unk39C == 9 && unk3D8 != 0) {
        unk3D8 = 0;
        if (script != 0 &&
            gmCallScript::BeginObject("OnDashEnd", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::AddParamInt(1);
            gmCallScript::End();
        }
    }
    switch (state) {
    case 0:
        mover->fn_vt64(0x409);
        if (unk148 < 0) {
            unk3A0 = 3;
            unk3A4 = static_cast<Struct_80021F3C*>(0);
            unk3A8 = 0.0f;
            float mid = 1.0f + -1.0f * fn_800BF968(3, false, unk150);
            mid *= 0.5f;
            unk3D4 = fn_randRange(mid - 0.15f, mid + 0.15f);
        }
        unk4B4 = false;
        break;
    case 1:
        o->fn_80023934(true);
        mover->fn_vt64(0x400);
        mover->fn_vt98(unk4C4[2].unk0 != 0 ? unk4C4[2].unk0->unk14 : 0.0f);
        break;
    case 8:
        mover->fn_vt12C();
        mover->fn_vtB0(0.0f);
        mover->fn_vt64(0x401);
        break;
    case 9:
        mover->fn_vt64(0x401);
        mover->fn_vt98(unk3E8 * (unk4C4[12].unk0 != 0 ? unk4C4[12].unk0->unk14 : 0.0f));
        unk3E0 = 0.0f;
        break;
    case 2:
        unk408 = 0;
        break;
    case 3:
        unk408 = 0;
        break;
    case 4:
        unk430 = 0;
        break;
    case 5:
        unk444 = 0;
        break;
    case 6:
        mover->fn_vt12C();
        mover->fn_vtB0(0.0f);
        unk448 = 0;
        break;
    case 11:
        mover->fn_vt12C();
        mover->fn_vtB0(0.0f);
        mover->fn_vt114(true);
        unk45C = 0;
        break;
    case 7:
        mover->fn_vt12C();
        mover->fn_vtB0(0.0f);
        unk460 = 0;
        break;
    case 10:
        mover->fn_vt12C();
        mover->fn_vtB0(0.0f);
        break;
    }
    unk39C = state;
}

// 0x80130248
// Steps it on by dt: runs the state it's in, blinks it if it can't be hurt and steps the effects
void Struct_8012F5DC::fn_vt2C(float dt) {
    unk3BC -= dt;
    if (unk46C) {
        unk470 += dt;
        if (unk470 >= unk474) {
            unk46C = false;
            unk46D = false;
            unk68.fn_8001D71C(1.0f);
        }
    }
    switch (unk39C) {
    case 0:
        fn_801303DC(dt);
        break;
    case 1:
        fn_80131304(dt);
        break;
    case 8:
        fn_80131374(dt);
        break;
    case 9:
        fn_80132400(dt);
        break;
    case 2:
        fn_8013277C(dt);
        break;
    case 3:
        fn_80133378(dt);
        break;
    case 4:
        fn_80133894(dt);
        break;
    case 5:
        fn_80133CE0(dt);
        break;
    case 6:
        fn_80134140(dt);
        break;
    case 11:
        fn_80134C78(dt);
        break;
    case 7:
        fn_80134D84(dt);
        break;
    case 10:
        fn_80135138(dt);
        break;
    }
    fn_800BEE7C(true, dt);
    fn_vt70(dt);
}

// 0x801303DC
// Standing about: the pad (or its own mind) walks it, the buttons make it swipe or wind up
void Struct_8012F5DC::fn_801303DC(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_800331EC* mover = fn_mover();
    Struct_8001DA18* anim = o->unk30;
    fn_800BF8D8(&unk4C4[2]);
    if (!unk46D) {
        if (unk148 >= 0) {
            Struct_80023FF8* camera = fn_camera();
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            if (pad != 0) {
                float x = fn_stick(pad, 0);
                float y = fn_stick(pad, 1);
                if (camera != 0) {
                    const RwMatrix* m = RwFrameGetLTM(camera->unk6C);
                    Struct_80007C74 forward(m->unk20.x, 0.0f, m->unk20.z);
                    Struct_80007C74 right(m->unk0.x, 0.0f, m->unk0.z);
                    Struct_80007C74 dir(0.0f, 0.0f, 0.0f);
                    fn_normalize(forward);
                    dir += forward * -y;
                    fn_normalize(right);
                    dir += right * -x;
                    dir *= unk144;
                    float top = unk68.unkD4;
                    float speed = top * sqrtf(dir.fn_lengthSq());
                    if (speed > unk144 * top) {
                        speed = unk144 * top;
                    }
                    if (speed < unk144 / 10.0f) {
                        speed = 0.0f;
                    }
                    fn_normalize(dir);
                    mover->fn_vt98(speed);
                    if (speed > 0.000001f) {
                        mover->fn_vt8C(&dir);
                        mover->fn_vt54(1);
                    } else {
                        mover->fn_vt54(0);
                    }
                    if (fn_pressed(pad, 0x19)) {
                        fn_8012FA80(5);
                    }
                    if (fn_pressed(pad, 0x16) || fn_pressed(pad, 0x18)) {
                        fn_80136E00();
                    }
                }
            } else {
                mover->fn_vt54(0);
            }
        } else {
            fn_80130C20(dt);
        }
        fn_80135AC8();
        fn_801355E8();
        fn_8013736C();
    }
    unk68.fn_8001CE00(anim);
    fn_801360FC(mover, anim);
    unk68.fn_8001CE54();
}

// 0x80130C20
// Walks about by itself: it picks something to go after (a bubble, or another player to swipe at),
// turns to it, and swipes or winds up when it's near enough
void Struct_8012F5DC::fn_80130C20(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_800331EC* mover = fn_mover();
    fn_800C0580(mover);
    Struct_80007C74 pos = fn_posOf(o);
    unk3A8 += dt;
    if (unk3A0 == 3) {
        if (!(unk3A8 < unk3D4)) {
            unk3A8 = 0.0f;
            unk3A0 = 1;
            unk3A4 = static_cast<Struct_80021F3C*>(0);
        }
    } else {
        if (unk3A8 > 5.0f) {
            unk3A8 = 0.0f;
            if (unk3A0 == 2) {
                unk3A0 = 1;
                unk3A4 = static_cast<Struct_80021F3C*>(0);
            } else if (fn_randRange(0.0f, 1.0f) < unk3AC) {
                unk3A0 = 2;
                unk3A4 = static_cast<Struct_80021F3C*>(0);
            }
        }
        Struct_80021F3C* target = fn_getObject(unk3A4);
        if (target == 0) {
            Struct_80021F3C* hole = fn_getObject(unk4C0);
            if (hole != 0 && hole->fn_vt44() == 0x2Fu) {
                Struct_80127890* part = static_cast<Struct_80127890*>(hole->unk34);
                if (part != 0) {
                    if (unk3A0 == 2) {
                        target = part->fn_80127D70(pos, o->unk58);
                    } else {
                        target = part->fn_8012D4A4(pos, unk484 + unk480);
                    }
                    if (target != 0) {
                        unk3A4 = target->unk58;
                    }
                }
            }
        }
        if (target != 0) {
            Struct_80007C74 there = fn_posOf(target);
            if (unk3A0 == 2) {
                if (target->unk34 != 0 && !static_cast<Struct_8012F5DC*>(target->unk34)->fn_80135E44()) {
                    unk3A4 = static_cast<Struct_80021F3C*>(0);
                }
            } else if (there.y > (2.0f - unk3D0) * (unk484 + unk480)) {
                unk3A4 = static_cast<Struct_80021F3C*>(0);
            }
            Struct_80007C74 d = there - pos;
            d.y = 0.0f;
            float dist = sqrtf(d.fn_lengthSq());
            fn_normalize(d);
            float reach;
            float angle;
            if (unk3A0 == 2) {
                reach = unk3B0;
                angle = unk3E4;
            } else {
                reach = unk480;
                angle = unk47C;
            }
            if (dist < reach) {
                if (57.29578f * (float)acos(fn_dot(fn_facing(o), d)) < angle * 0.5f) {
                    if (unk3A0 == 2) {
                        fn_80136E00();
                        unk3A0 = 1;
                        unk3A4 = static_cast<Struct_80021F3C*>(0);
                        unk3A8 = 0.0f;
                        mover->fn_vt54(0);
                    } else {
                        fn_8012FA80(5);
                    }
                } else {
                    d *= dist;
                    mover->fn_vt8C(&d);
                    mover->fn_vt98(0.0f);
                    mover->fn_vt54(2);
                }
            } else {
                d *= dist;
                mover->fn_vt8C(&d);
                mover->fn_vt98(unk144 * unk68.unkD4);
                mover->fn_vt54(1);
            }
        }
        fn_80137A38(mover, dt);
    }
}

// 0x80131304
// Walking: only the animations
void Struct_8012F5DC::fn_80131304(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anim = o->unk30;
    Struct_800331EC* mover = fn_mover();
    fn_800BF8D8(&unk4C4[2]);
    unk68.fn_8001CE00(anim);
    fn_801360FC(mover, anim);
    unk68.fn_8001CE54();
}

// 0x80131374
// Winding up for a dash: the button held (or the time it's got) says how far the dash goes. The
// pad turns it; letting go starts the dash (or a failed one if it was started from being trapped)
void Struct_8012F5DC::fn_80131374(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anim = o->unk30;
    Struct_800331EC* mover = fn_mover();
    unk3E0 += dt;
    if (unk46D) {
        if (unk3F4 == 6) {
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0 &&
                gmCallScript::BeginObject("OnDashBreakoutFail", &script->unk18, script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::End();
            }
            unk448 = 1;
            unk39C = 6;
        } else {
            fn_8012FA80(0);
        }
    } else {
        bool release = false;
        Struct_80007C74 dir(0.0f, 0.0f, 0.0f);
        if (unk148 >= 0) {
            Struct_80023FF8* camera = fn_camera();
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            if (pad != 0) {
                if (fn_released(pad, 0x16) || fn_released(pad, 0x18)) {
                    release = true;
                } else {
                    float x = fn_stick(pad, 0);
                    float y = fn_stick(pad, 1);
                    if (camera != 0) {
                        const RwMatrix* m = RwFrameGetLTM(camera->unk6C);
                        Struct_80007C74 forward(m->unk20.x, 0.0f, m->unk20.z);
                        Struct_80007C74 right(m->unk0.x, 0.0f, m->unk0.z);
                        fn_normalize(forward);
                        dir += forward * -y;
                        fn_normalize(right);
                        dir += right * -x;
                    }
                }
            } else {
                mover->fn_vt54(0);
            }
        } else if (unk3E0 > unk3DC) {
            release = true;
        } else {
            Struct_80007C74 pos = fn_posOf(o);
            Struct_80021F3C* target = 0;
            Struct_80021F3C* hole = fn_getObject(unk4C0);
            if (hole != 0 && hole->fn_vt44() == 0x2Fu) {
                Struct_80127890* part = static_cast<Struct_80127890*>(hole->unk34);
                if (part != 0) {
                    target = part->fn_80127D70(pos, o->unk58);
                }
            }
            if (target != 0) {
                dir = fn_posOf(target) - pos;
            } else {
                dir = fn_facing(o);
            }
        }
        if (release) {
            if (unk3E0 > unk3DC) {
                unk3E0 = unk3DC;
            }
            float t = unk3E0 / unk3DC;
            unk3FC = t * unk3F8;
            unk3EC = unk3E8;
            if (unk3F4 == 6) {
                if (t < unk488) {
                    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                    if (script != 0 &&
                        gmCallScript::BeginObject("OnDashBreakoutFail", &script->unk18, script->fn_8004724C(), true)) {
                        gmCallScript::Thread()->m_user = (int)o;
                        gmCallScript::End();
                    }
                    unk448 = 1;
                    unk39C = 6;
                } else {
                    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                    if (script != 0 &&
                        gmCallScript::BeginObject("OnDashBreakout", &script->unk18, script->fn_8004724C(), true)) {
                        gmCallScript::Thread()->m_user = (int)o;
                        gmCallScript::End();
                    }
                    mover->fn_vt114(true);
                    unk3D8 = 1;
                    fn_8012FA80(9);
                }
            } else {
                Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                if (script != 0 &&
                    gmCallScript::BeginObject("OnDashStart", &script->unk18, script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)o;
                    gmCallScript::End();
                }
                unk3D8 = 1;
                fn_8012FA80(9);
            }
        } else {
            float len = fn_normalize(dir);
            mover->fn_vt98(0.0f);
            if (len > 0.000001f) {
                mover->fn_vt8C(&dir);
                mover->fn_vt54(2);
            } else {
                mover->fn_vt54(0);
            }
        }
    }
    unk68.fn_8001CE00(anim);
    if (unk404) {
        unk4C4[11].fn_setWeight(1.0f);
    } else {
        unk4C4[10].fn_setWeight(1.0f);
        if (fn_phase(10) > 0.9f) {
            unk4C4[11].fn_setWeight(1.0f);
            unk404 = true;
        }
    }
    unk68.fn_8001CE54();
    fn_8013736C();
}

// 0x80132400
// Dashing: it goes the way it faces, faster by the dash's curve, popping what it hits, until the
// time's up
void Struct_8012F5DC::fn_80132400(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anim = o->unk30;
    Struct_800331EC* mover = fn_mover();
    unk3E0 += dt;
    if (unk3E0 > unk3FC) {
        unk3D8 = 0;
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
        if (script != 0 &&
            gmCallScript::BeginObject("OnDashEnd", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::AddParamInt(0);
            gmCallScript::End();
        }
        fn_8012FA80(0);
    } else {
        unk3EC = fn_80138B58(unk3E0 / unk3FC) * (unk3E8 - 1.0f) + 1.0f;
        Struct_80007C74 dir = fn_facing(o) * 10.0f;
        mover->fn_vt8C(&dir);
        mover->fn_vtB0(unk3EC * (unk4C4[12].unk0 != 0 ? unk4C4[12].unk0->unk14 : 0.0f));
        mover->fn_vt54(1);
    }
    fn_801355E8();
    fn_8013736C();
    fn_80137088();
    unk68.fn_8001CE00(anim);
    fn_801360FC(mover, anim);
    unk68.fn_8001CE54();
}

// 0x8013277C
// Falling down a hole: it's drawn down to the hole's place by the fall animation; then it sits in
// the hole until it's pulled out (or, if it can't be hurt, climbs out at once)
void Struct_8012F5DC::fn_8013277C(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anim = o->unk30;
    Struct_800331EC* mover = fn_mover();
    switch (unk408) {
    case 0: {
        mover->fn_vt12C();
        mover->fn_vtB0(0.0f);
        unk68.fn_8001CE00(anim);
        unk68.fn_8001D09C(0.01f);
        unk4C4[5].fn_setWeight(1.0f);
        unk68.fn_8001CE54();
        unk418 = fn_posOf(o);
        mover->fn_vt8C(&unk40C);
        mover->fn_vt54(2);
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
        if (script != 0 &&
            gmCallScript::BeginObject("OnHoleFall", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::End();
        }
        unk408++;
        break;
    }
    case 1: {
        unk68.fn_8001CE00(anim);
        unk4C4[5].fn_setWeight(1.0f);
        float t = fn_phase(5);
        fn_placeAt(o, fn_between(unk418, unk40C, t));
        if (t > 0.9f) {
            if (fn_invincible()) {
                Struct_80007C74 back = unk418 - unk40C;
                back.y = 0.0f;
                unk418 += back;
                unk68.fn_8001D71C(1.0f);
                unk408 = 4;
                unk428 = static_cast<Struct_80021F3C*>(0);
                Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                if (script != 0 &&
                    gmCallScript::BeginObject("OnHoleInvincibleRecover", &script->unk18, script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)o;
                    gmCallScript::End();
                }
            } else {
                unk4C4[6].fn_setWeight(1.0f);
                unk424 = 0.0f;
                o->unk2C->fn_vt20(false);
                Struct_80007C74 push(0.0f, -5.0f, 0.0f);
                mover->fn_vt118(&push, false);
                mover->fn_vt114(false);
                unk408++;
            }
        }
        unk68.fn_8001CE54();
        break;
    }
    case 2:
        unk68.fn_8001CE00(anim);
        unk4C4[6].fn_setWeight(1.0f);
        unk68.fn_8001CE54();
        unk424 += dt;
        if (unk424 >= unk490 + unk42C) {
            unk424 = 0.0f;
            unk408++;
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0 &&
                gmCallScript::BeginObject("OnHoleFallFinish", &script->unk18, script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                Struct_80021F3C* hole = fn_getObject(unk428);
                if (hole != 0) {
                    gmCallScript::AddParamString(hole->unk48.fn_80069074());
                } else {
                    gmCallScript::AddParamString("");
                }
                gmCallScript::End();
            }
        }
        break;
    case 3:
        unk68.fn_8001CE00(anim);
        unk4C4[6].fn_setWeight(1.0f);
        unk68.fn_8001CE54();
        break;
    case 4: {
        unk68.fn_8001CE00(anim);
        unk4C4[5].fn_setWeight(1.0f);
        float t = fn_phase(5);
        fn_placeAt(o, fn_between(unk418, unk40C, t));
        if (t < 0.05f) {
            unk68.fn_8001D71C(1.0f);
            unk4C4[5].fn_setWeight(0.0f);
            unk4C4[0].fn_setWeight(1.0f);
            fn_8012FA80(0);
            if (unk46D) {
                if (unk470 < unk474) {
                    fn_80137890(unk474 - unk470);
                }
            }
        }
        unk68.fn_8001CE54();
        break;
    }
    }
}

// 0x80133378
// Being pulled out of a hole: it's thrown in an arc from the hole to where it lands (and trapped in
// a bubble when it lands)
void Struct_8012F5DC::fn_80133378(float dt) {
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anim = o->unk30;
    switch (unk408) {
    case 0: {
        unk68.fn_8001CE00(anim);
        unk4C4[6].fn_setWeight(1.0f);
        unk68.fn_8001CE54();
        unk408++;
        unk424 = 0.0f;
        Struct_80104D88_Matrix m = fn_matrix(o);
        unk40C.y = unk498;
        fn_moveTo(m, unk40C);
        RwFrameTransform(o->unk6C, &m.unk0, 0);
        unk418 -= unk40C;
        unk418.y = 0.0f;
        fn_normalize(unk418);
        unk418 *= unk4A8;
        unk418 += unk40C;
        unk418.y = unk49C;
        o->unk2C->fn_vt20(true);
        unk428 = static_cast<Struct_80021F3C*>(0);
        break;
    }
    case 1: {
        unk424 += dt;
        Struct_80104D88_Matrix m = fn_matrix(o);
        float t = unk424 / unk4A0;
        Struct_80007C74 p = unk40C * (1.0f - t);
        p += unk418 * t;
        float up = unk4A4 * (float)sin(3.1415927f * t);
        p.y += up;
        fn_moveTo(m, p);
        RwFrameTransform(o->unk6C, &m.unk0, 0);
        if (unk424 >= unk4A0) {
            unk450 = unk4AC;
            unk454 = unk4B0 * (1.0f + fn_801379E8(1));
            unk44C = 0.0f;
            unk448 = 1;
            unk39C = 6;
        }
        unk68.fn_8001CE00(anim);
        unk4C4[6].fn_setWeight(1.0f);
        unk68.fn_8001CE54();
        break;
    }
    }
}

// 0x80133894
// Being knocked: it's pushed along the way it was hit, with the animation of a hit (or a big one if
// the hit was by a dash), until it's slowed down
void Struct_8012F5DC::fn_80133894(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anim = o->unk30;
    Struct_800331EC* const mover = fn_mover();
    switch (unk430) {
    case 0: {
        mover->fn_vt12C();
        mover->fn_vt128(&unk434);
        unk68.fn_8001CE00(anim);
        unk68.fn_8001D09C(0.0f);
        anim->Struct_8002CE84::unk24 &= ~8;
        int hit = unk440 ? 4 : 13;
        unk4C4[hit].fn_setWeight(1.0f);
        unk68.fn_8001CE54();
        if (unk440) {
            unk430 = 1;
        } else {
            unk430 = 2;
        }
        Struct_80007C74 target = fn_posOf(o);
        target += unk434;
        mover->fn_vt8C(&target);
        mover->fn_vt54(2);
        break;
    }
    case 1:
        unk68.fn_8001CE00(anim);
        unk4C4[4].fn_setWeight(1.0f);
        unk68.fn_8001CE54();
        if (fn_phase(4) > 0.9f) {
            fn_8012FA80(0);
        }
        break;
    case 2: {
        Struct_80007C74 v = *mover->fn_vt100();
        float speed = sqrtf(v.fn_lengthSq());
        unk68.fn_8001CE00(anim);
        float t = speed / (0.5f * sqrtf(unk434.fn_lengthSq()));
        if (t < 1.0f) {
            unk4C4[13].fn_setWeight(t);
            unk4C4[0].fn_setWeight(1.0f - t);
        } else {
            unk4C4[13].fn_setWeight(1.0f);
        }
        unk68.fn_8001CE54();
        if (speed < unk400) {
            fn_8012FA80(0);
        }
        break;
    }
    }
    fn_80135AC8();
}

// 0x80133CE0
// Swiping at bubbles: it plays the swipe, pops what it's hit once the swipe's started, and is back to
// standing when the animation's over (or the stick's pushed)
void Struct_8012F5DC::fn_80133CE0(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anim = o->unk30;
    Struct_800331EC* mover = fn_mover();
    switch (unk444) {
    case 0: {
        mover->fn_vt12C();
        mover->fn_vtB0(0.0f);
        unk68.fn_8001CE00(anim);
        unk68.fn_8001D09C(0.0f);
        anim->Struct_8002CE84::unk24 &= ~8;
        unk4C4[3].fn_setWeight(1.0f);
        unk68.fn_8001CE54();
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
        if (script != 0 &&
            gmCallScript::BeginObject("OnSwipe", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::End();
        }
        unk444++;
        break;
    }
    case 1:
        unk68.fn_8001CE00(anim);
        unk4C4[3].fn_setWeight(1.0f);
        unk68.fn_8001CE54();
        if (fn_phase(3) > 0.1f) {
            fn_80137088();
            unk444++;
        }
        break;
    case 2: {
        unk68.fn_8001CE00(anim);
        bool moved = false;
        unk4C4[3].fn_setWeight(1.0f);
        if (unk148 >= 0) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            if (pad != 0) {
                float x = pad->fn_80029FFC(0) / 127.0f;
                float y = pad->fn_80029FFC(1) / 127.0f;
                if (fabsf(x) > 0.25f) {
                    moved = true;
                }
                if (fabsf(y) > 0.25f) {
                    moved = true;
                }
            }
        }
        if (fn_phase(3) > 0.9f || moved) {
            unk4C4[0].fn_setWeight(1.0f);
            fn_8012FA80(0);
        }
        unk68.fn_8001CE54();
        break;
    }
    }
    fn_8013736C();
}

// 0x80134140
// Trapped in a bubble: it floats about, pressing the buttons (or, by itself, now and then) makes the
// bubble weaker until it pops or the time's up
void Struct_8012F5DC::fn_80134140(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anim = o->unk30;
    Struct_800331EC* mover = fn_mover();
    switch (unk448) {
    case 0: {
        unk68.fn_8001CE00(anim);
        unk4C4[6].fn_setWeight(1.0f);
        unk68.fn_8001CE54();
        Struct_80007C74 up(0.0f, 1.0f, 0.0f);
        mover->fn_vt118(&up, false);
        mover->fn_vt114(false);
        unk44C = 0.0f;
        unk458 = 0.0f;
        unk3C8 = 0.0f;
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
        if (script != 0 &&
            gmCallScript::BeginObject("OnTrapped", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::End();
        }
        unk448++;
        break;
    }
    case 1: {
        unk68.fn_8001CE00(anim);
        unk4C4[6].fn_setWeight(1.0f);
        unk68.fn_8001CE54();
        float before = 0.2f * (float)sin(unk44C);
        unk44C += dt;
        Struct_80007C74 bob(0.0f, before - 0.2f * (float)sin(unk44C), 0.0f);
        mover->fn_vt118(&bob, false);
        if (unk44C > unk450) {
            mover->fn_vt114(true);
            unk4C4[0].fn_setWeight(1.0f);
            unk448 = 3;
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0 &&
                gmCallScript::BeginObject("OnTrapPop", &script->unk18, script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::End();
            }
        }
        if (unk148 >= 0) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            if (pad != 0) {
                if (fn_pressed(pad, 0x19)) {
                    unk458 += 1.0f;
                    unk448 = 2;
                }
                if (fn_pressed(pad, 0x16) || fn_pressed(pad, 0x18)) {
                    fn_80136E00();
                }
            }
        } else {
            unk3C8 += dt;
            if (unk3C8 > 1.0f / unk3C4) {
                unk3C8 = 0.0f;
                unk458 += 1.0f;
                unk448 = 2;
            }
        }
        break;
    }
    case 2:
        unk44C += dt;
        unk68.fn_8001CE00(anim);
        unk4C4[9].fn_setWeight(1.0f);
        if (unk148 >= 0) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            if (pad != 0) {
                if (fn_pressed(pad, 0x19)) {
                    unk458 += 1.0f;
                }
                if (fn_pressed(pad, 0x16) || fn_pressed(pad, 0x18)) {
                    fn_80136E00();
                }
            }
        } else {
            unk3C8 += dt;
            if (unk3C8 > 1.0f / unk3C4) {
                unk458 += 1.0f;
                unk3C8 = 0.0f;
            }
        }
        if (unk458 >= unk454 || unk44C > unk450) {
            unk4C4[9].fn_setWeight(0.0f);
            mover->fn_vt114(true);
            unk4C4[0].fn_setWeight(1.0f);
            unk448 = 3;
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0 &&
                gmCallScript::BeginObject("OnTrapPop", &script->unk18, script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::End();
            }
        } else if (fn_phase(9) > 0.9f) {
            unk448 = 1;
        }
        unk68.fn_8001CE54();
        break;
    case 3:
        unk68.fn_8001CE00(anim);
        unk4C4[0].fn_setWeight(1.0f);
        if (mover->fn_vt104()) {
            fn_8012FA80(0);
        }
        unk68.fn_8001CE54();
        break;
    }
}

// 0x80134C78
// Landing out of a bubble: it floats down until it's on the ground, then plays the landing
void Struct_8012F5DC::fn_80134C78(float dt) {
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anim = o->unk30;
    Struct_800331EC* mover = fn_mover();
    switch (unk45C) {
    case 0:
        unk68.fn_8001CE00(anim);
        unk4C4[6].fn_setWeight(1.0f);
        if (mover->fn_vt104()) {
            unk4C4[6].fn_setWeight(0.0f);
            unk4C4[7].fn_setWeight(1.0f);
            unk45C++;
        }
        unk68.fn_8001CE54();
        break;
    case 1:
        unk68.fn_8001CE00(anim);
        unk4C4[7].fn_setWeight(1.0f);
        if (fn_phase(7) >= 0.9f) {
            unk4C4[0].fn_setWeight(1.0f);
            fn_8012FA80(0);
        }
        unk68.fn_8001CE54();
        break;
    }
}

// 0x80134D84
// Being zapped: the zap animations play in turn (the start, a loop for as long as it lasts and the
// end), then it's back to standing
void Struct_8012F5DC::fn_80134D84(float dt) {
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anim = o->unk30;
    switch (unk460) {
    case 0: {
        unk68.fn_8001D09C(0.01f);
        unk68.fn_8001CE00(anim);
        unk4C4[14].fn_setWeight(1.0f);
        unk68.fn_8001CE54();
        unk460++;
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
        if (script != 0 &&
            gmCallScript::BeginObject("OnZapped", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::End();
        }
        break;
    }
    case 1:
        unk68.fn_8001CE00(anim);
        unk4C4[14].fn_setWeight(1.0f);
        if (fn_phase(14) > 0.9f) {
            unk464 = 0.0f;
            unk460++;
            unk4C4[15].fn_setWeight(1.0f);
        }
        unk68.fn_8001CE54();
        break;
    case 2:
        unk464 += dt;
        unk68.fn_8001CE00(anim);
        unk4C4[15].fn_setWeight(1.0f);
        if (unk464 >= unk468) {
            unk460++;
            unk4C4[16].fn_setWeight(1.0f);
        }
        unk68.fn_8001CE54();
        break;
    case 3:
        unk68.fn_8001CE00(anim);
        unk4C4[16].fn_setWeight(1.0f);
        if (fn_phase(16) > 0.9f) {
            unk4C4[0].fn_setWeight(1.0f);
            fn_8012FA80(0);
        }
        unk68.fn_8001CE54();
        break;
    }
}

// 0x80135138
// Dazed by a dirty bubble: the dazed animation plays once, then it's back to standing
void Struct_8012F5DC::fn_80135138(float dt) {
    unk68.fn_8001CE00(fn_object()->unk30);
    unk4C4[8].fn_setWeight(1.0f);
    unk68.fn_8001CE54();
    if (fn_phase(8) > 0.9f) {
        unk4C4[0].fn_setWeight(1.0f);
        fn_8012FA80(0);
    }
}

// 0x801351C4
// Hit by a dirty bubble that's at from: the scripts are told and it's pushed away from it
void Struct_8012F5DC::fn_801351C4(Struct_80007C74& from, float push) {
    if (!fn_invincible() && fn_80135E44()) {
        Struct_80021F3C* o = fn_object();
        if (o != 0) {
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0 &&
                gmCallScript::BeginObject("OnHitByDirtyBubble", &script->unk18, script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::End();
            }
            Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
            if (mover != 0) {
                Struct_80007C74 away = fn_posOf(o);
                away -= from;
                away.y = 0.0f;
                fn_normalize(away);
                away *= push;
                mover->fn_vt128(&away);
            }
        }
    }
}

// 0x801355E8
// Dashing into another player: the players it touches in front of it are knocked away from it and
// told to the scripts
void Struct_8012F5DC::fn_801355E8() {
    // NON-MATCHING: first draft
    if (unk3D8 != 0) {
        Struct_80021F3C* o = fn_object();
        Struct_80030D80* collision = o->unk2C;
        if (collision != 0) {
            Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(o->unk50);
            for (unsigned int i = 0; i < world->unk18C.unk4; i++) {
                Struct_80026CAC h = world->unk18C.unk0[i];
                if (h.unk0 != o->unk58.unk0) {
                    Struct_80021F3C* const other = fn_getObject(h);
                    if (other != 0 && other->unk2C != 0 && fn_80031170(collision, other->unk2C)) {
                        Struct_80007C74 way = fn_facing(o);
                        Struct_80007C74 dir = fn_posOf(other) - fn_posOf(o);
                        fn_normalize(dir);
                        if (57.29578f * (float)acos(fn_dot(way, dir)) < unk3E4 * 0.5f) {
                            static_cast<Struct_8012F5DC*>(other->unk34)->fn_80135E0C(dir, false);
                            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                            if (script != 0 &&
                                gmCallScript::BeginObject("OnChargePlayer", &script->unk18, script->fn_8004724C(), true)) {
                                gmCallScript::Thread()->m_user = (int)o;
                                gmCallScript::AddParamUser(
                                    static_cast<Struct_8004729C*>(other->fn_80022D64())->fn_8004724C());
                                gmCallScript::End();
                            }
                        }
                    }
                }
            }
        }
    }
}

// 0x80135AC8
// Near a hole: when it isn't dashing, the holes of the hole group are looked at, and the first one
// close enough drops it in (the state it falls in, the hole and what it's worth are kept)
void Struct_8012F5DC::fn_80135AC8() {
    // NON-MATCHING: first draft
    if (unk3D8 == 0) {
        Struct_80021F3C* o = fn_object();
        Struct_80007C74 pos = fn_posOf(o);
        if (o->unk2C != 0) {
            Struct_80021D14* group = o->unk50->fn_8005F140("HoleGroup");
            if (group != 0) {
                Struct_80009A94<Struct_80021F3C*> holes = group->unk8;
                for (unsigned int i = 0; i < holes.unk4; i++) {
                    Struct_80021F3C* hole = holes.unk0[i];
                    if (hole != 0) {
                        if (sqrtf((fn_posOf(hole) - pos).fn_lengthSq()) < unk48C) {
                            unk40C = fn_posOf(hole);
                            unk428 = hole->unk58;
                            int n = 0;
                            Struct_80021F3C* manager = fn_getObject(unk4C0);
                            if (manager != 0 && manager->fn_vt44() == 0x2Fu) {
                                Struct_80127890* part = static_cast<Struct_80127890*>(manager->unk34);
                                if (part != 0) {
                                    n = part->fn_8012DE10(unk428, o->unk58);
                                }
                            }
                            unk42C = (float)n * unk494;
                            fn_8012FA80(2);
                            return;
                        }
                    }
                }
            }
        }
    }
}

// 0x80135E0C
// Gets knocked the way dir goes (and whether the knock is by the character's own kind)
void Struct_8012F5DC::fn_80135E0C(Struct_80007C74& dir, bool dash) {
    unk434 = dir * unk478;
    unk4B4 = true;
    unk440 = dash;
}

// 0x80135E44
// Whether it can be knocked about: it's standing, swiping or dashing, or winding up for a dash that
// isn't a breakout
bool Struct_8012F5DC::fn_80135E44() {
    bool r = false;
    if (unk39C == 0 || unk39C == 5 || unk39C == 9 || (unk39C == 8 && unk3F4 != 6)) {
        r = true;
    }
    return r;
}

// 0x80135E84
// Adds n to the score (it can't go below 0) and tells the scripts
void Struct_8012F5DC::fn_80135E84(int n) {
    unk4B8 += n;
    if (unk4B8 < 0) {
        unk4B8 = 0;
    }
    Struct_80021F3C* o = fn_object();
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script != 0 && gmCallScript::BeginObject("OnScore", &script->unk18, script->fn_8004724C(), true)) {
        gmCallScript::Thread()->m_user = (int)o;
        gmCallScript::AddParamInt(unk4B8);
        gmCallScript::End();
    }
}

// 0x801360FC
// Blends the walking animations by how fast it's going: standing turns to walking to running, and
// the animation parts are told how long a step takes
void Struct_8012F5DC::fn_801360FC(Struct_800331EC* mover, Struct_8001DA18* anim) {
    // NON-MATCHING: first draft
    float speed = sqrtf(mover->fn_vtFC()->fn_lengthSq());
    if (unk3D8 != 0) {
        if (unk68.fn_8001CF74(speed, &unk4C4[12], 0)) {
            anim->fn_vt64(speed, 0x10);
        }
    } else {
        if (mover->fn_vt50() & 4) {
            unk4C4[0].fn_setWeight(1.0f);
        }
        if (unk68.fn_8001CF74(speed, &unk4C4[0], &unk4C4[1])) {
            if (speed > 0.001f) {
                unk4C4[1].fn_setWeight(1.0f);
                unk4C4[0].fn_setWeight(-1.0f);
                anim->fn_vt64(speed, 8);
            }
        } else if (!unk68.fn_8001CF74(speed, &unk4C4[1], &unk4C4[2]) &&
                   unk68.fn_8001CF74(speed, &unk4C4[2], 0)) {
            anim->fn_vt64(speed, 0x10);
        }
    }
}

// 0x80136374
// Names its animations, and how each one is played
void Struct_8012F5DC::fn_vt58() {
    unk4C4[0].unk14 = 2;
    unk4C4[0].unk28 = "Idle";
    unk4C4[1].unk14 = 2;
    unk4C4[1].unk28 = "Walk";
    unk4C4[2].unk14 = 2;
    unk4C4[2].unk28 = "Run";
    unk4C4[4].unk14 = 8;
    unk4C4[4].unk28 = "KnockedMine";
    unk4C4[4].unk1C = 0.25f;
    unk4C4[3].unk14 = 8;
    unk4C4[3].unk28 = "Swipe";
    unk4C4[3].unk1C = 0.25f;
    unk4C4[5].unk14 = 8;
    unk4C4[5].unk28 = "HoleFall";
    unk4C4[5].unk1C = 0.25f;
    unk4C4[6].unk14 = 2;
    unk4C4[6].unk28 = "BubbleIdle";
    unk4C4[7].unk14 = 8;
    unk4C4[7].unk28 = "BubbleDrop";
    unk4C4[7].unk1C = 0.25f;
    unk4C4[8].unk14 = 8;
    unk4C4[8].unk28 = "DirtyStun";
    unk4C4[8].unk1C = 0.25f;
    unk4C4[9].unk14 = 8;
    unk4C4[9].unk28 = "BubbleStruggle";
    unk4C4[9].unk1C = 0.25f;
    unk4C4[10].unk14 = 8;
    unk4C4[10].unk28 = "WindUpIntro";
    unk4C4[10].unk1C = 0.05f;
    unk4C4[11].unk14 = 2;
    unk4C4[11].unk28 = "WindUp";
    unk4C4[12].unk14 = 2;
    unk4C4[12].unk28 = "Dash";
    unk4C4[13].unk14 = 2;
    unk4C4[13].unk28 = "KnockedDash";
    unk4C4[14].unk14 = 8;
    unk4C4[14].unk28 = "ZapIntro";
    unk4C4[14].unk1C = 0.25f;
    unk4C4[15].unk14 = 2;
    unk4C4[15].unk28 = "ZapLoop";
    unk4C4[16].unk14 = 8;
    unk4C4[16].unk28 = "ZapOutro";
    unk4C4[16].unk1C = 0.25f;
}

// 0x801365C0
// A walking or running animation passed a footstep: one of the four sounds of its own is played,
// in turn
void Struct_8012F5DC::fn_vt5C(Struct_8001C9D4* s, const char* event) {
    Struct_800BE874::fn_vt5C(s, event);
    if (strcmp(event, "footsteps") == 0 && fn_mover()->fn_vt104()) {
        bool play = false;
        if (s == &unk4C4[1]) {
            if (unk4C4[2].unk4 == 0) {
                play = true;
            }
        } else if (s == &unk4C4[2]) {
            play = true;
        }
        if (play) {
            char sound[0x40];
            sprintf(sound, "%s_footstep_%d", unk40.fn_80069074(), unk7F4);
            static_cast<Struct_80047DF8*>(fn_object()->fn_80022EF4())->fn_80047F68(Struct_8009A2A8(sound), false, 0.0f);
            unk7F4++;
            if (unk7F4 > 3) {
                unk7F4 = 0;
            }
        }
    }
}

// The player's part of a script thread's object (0 if it isn't a player's object)
static inline Struct_8012F5DC* fn_scriptPlayer(gmThread* a_thread) {
    Struct_80021F3C* o = static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks());
    if (o == 0) {
        return 0;
    }
    if ((unsigned int)o->fn_vt44() != 0x2E) {
        return 0;
    }
    return static_cast<Struct_8012F5DC*>(o->unk34);
}

// 0x801366EC
// Script: gives back the player's score
int fn_801366EC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_8012F5DC* p = fn_scriptPlayer(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(p->unk4B8);
    return GM_OK;
}

// 0x801367CC
// Script: adds to the player's score
int fn_801367CC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(n, 0);
    Struct_8012F5DC* p = fn_scriptPlayer(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    p->fn_80135E84(n);
    return GM_OK;
}

// 0x8013689C
// Script: makes the player walk or stand about
int fn_8013689C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_8012F5DC* p = fn_scriptPlayer(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(enable, 0);
    if (enable == 0) {
        p->fn_8012FA80(0);
    } else {
        p->fn_8012FA80(1);
    }
    return GM_OK;
}

// 0x8013698C
// Script: speeds the player up for a time
int fn_8013698C(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(2);
    float speed;
    switch (a_thread->ParamType(0)) {
    case GM_FLOAT:
        speed = a_thread->Param(0).m_value.m_float;
        break;
    case GM_INT:
        speed = (float)a_thread->Param(0).m_value.m_int;
        break;
    default:
        return GM_EXCEPTION;
    }
    float time;
    switch (a_thread->ParamType(1)) {
    case GM_FLOAT:
        time = a_thread->Param(1).m_value.m_float;
        break;
    case GM_INT:
        time = (float)a_thread->Param(1).m_value.m_int;
        break;
    default:
        return GM_EXCEPTION;
    }
    Struct_8012F5DC* p = fn_scriptPlayer(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    p->fn_8013797C(speed, time);
    return GM_OK;
}

// 0x80136B04
// Script: freezes the player for a time
int fn_80136B04(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    float time;
    switch (a_thread->ParamType(0)) {
    case GM_FLOAT:
        time = a_thread->Param(0).m_value.m_float;
        break;
    case GM_INT:
        time = (float)a_thread->Param(0).m_value.m_int;
        break;
    default:
        return GM_EXCEPTION;
    }
    Struct_8012F5DC* p = fn_scriptPlayer(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    p->fn_80137890(time);
    return GM_OK;
}

// 0x80136C14
// Script: makes the player invincible for a time
int fn_80136C14(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    float time;
    switch (a_thread->ParamType(0)) {
    case GM_FLOAT:
        time = a_thread->Param(0).m_value.m_float;
        break;
    case GM_INT:
        time = (float)a_thread->Param(0).m_value.m_int;
        break;
    default:
        return GM_EXCEPTION;
    }
    Struct_8012F5DC* p = fn_scriptPlayer(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    p->unk28 = 0.0f;
    p->unk30 = time;
    return GM_OK;
}

// 0x80136D28
// Script: starts pulling the player out of its hole
int fn_80136D28(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_8012F5DC* p = fn_scriptPlayer(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    p->fn_8012FA80(3);
    return GM_OK;
}

gmFunctionEntry lbl_8039C2D0[] = {
    {"ST_GetScore", fn_801366EC},
    {"ST_AddToScore", fn_801367CC},
    {"ST_ScriptedStateEnable", fn_8013689C},
    {"ST_SpeedUp", fn_8013698C},
    {"ST_Freeze", fn_80136B04},
    {"ST_SetInvulnerable", fn_80136C14},
    {"ST_StartHoleRecovery", fn_80136D28},
};

// 0x80136DD0
// Registers the scripts' functions for the players
void fn_80136DD0(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039C2D0, 7);
}

// 0x80136E00
// Starts winding up for a dash: the state it was in is kept, and the scripts are told (and whether
// it's breaking out of a bubble)
void Struct_8012F5DC::fn_80136E00() {
    unk3F4 = unk39C;
    Struct_80021F3C* o = fn_object();
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script != 0 &&
        gmCallScript::BeginObject("OnStartWindUp", &script->unk18, script->fn_8004724C(), true)) {
        gmCallScript::Thread()->m_user = (int)o;
        gmCallScript::AddParamInt(unk39C == 6 ? 1 : 0);
        gmCallScript::End();
    }
    unk3E0 = 0.0f;
    unk404 = false;
    fn_8012FA80(8);
}

// 0x80137088
// Pops the bubbles it's hit in front of itself (all round it when it's dashing), and scores them
void Struct_8012F5DC::fn_80137088() {
    Struct_80021F3C* manager = fn_getObject(unk4C0);
    if (manager != 0 && manager->fn_vt44() == 0x2Fu) {
        Struct_80127890* part = static_cast<Struct_80127890*>(manager->unk34);
        if (part != 0) {
            int n;
            if (unk3D8 != 0) {
                n = part->fn_8012BDB8(fn_object(), 0.5f, 360.0f, unk484);
            } else {
                n = part->fn_8012BDB8(fn_object(), unk480, unk47C, unk484);
            }
            if (n > 0) {
                fn_80135E84(n);
                Struct_8004729C* script = static_cast<Struct_8004729C*>(fn_object()->unk24);
                if (script != 0 && gmCallScript::BeginObject("OnPop", &script->unk18, script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)fn_object();
                    gmCallScript::End();
                }
            }
        }
    }
}

// 0x8013736C
// Gets knocked about if it's been hit and can be
void Struct_8012F5DC::fn_8013736C() {
    if (unk4B4) {
        unk4B4 = false;
        if (fn_invincible() || unk46D || !fn_80135E44()) {
            return;
        }
        fn_8012FA80(4);
        Struct_80021F3C* o = fn_object();
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
        if (script != 0 &&
            gmCallScript::BeginObject("OnKnock", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::AddParamInt(unk440 != 0);
            gmCallScript::End();
        }
    }
}

// 0x80137660
// Starts being zapped, for a time (longer by the rumble curve)
void Struct_8012F5DC::fn_80137660(float t) {
    if (fn_invincible() || unk39C == 9) {
        return;
    }
    if (fn_80135E44()) {
        unk464 = 0.0f;
        unk468 = t * (1.0f + fn_801379E8(1));
        fn_8012FA80(7);
    }
}

// 0x8013773C
// Gets trapped in a bubble: how hard it is to get out of (by the rumble curve) and how long it lasts
void Struct_8012F5DC::fn_8013773C(float t, float stun) {
    if (fn_invincible() || unk39C == 9) {
        return;
    }
    if (fn_80135E44()) {
        unk450 = stun;
        unk454 = t * (1.0f + fn_801379E8(1));
        fn_8012FA80(6);
    }
}

// 0x80137814
// Lands out of its bubble, if it's in one
void Struct_8012F5DC::fn_80137814() {
    if (fn_80137854()) {
        fn_8012FA80(11);
    }
}

// 0x80137854
// Whether it's in a bubble (or winding up to break out of one)
bool Struct_8012F5DC::fn_80137854() {
    // NON-MATCHING: first draft
    bool r = false;
    if ((unk39C == 6 && unk448 != 3) || (unk3F4 == 6 && unk39C == 8)) {
        r = true;
    }
    return r;
}

// 0x80137890
// Freezes it for a time (in a hole, only its blinking starts)
void Struct_8012F5DC::fn_80137890(float t) {
    if (unk39C == 3 || unk39C == 2) {
        unk470 = 0.0f;
        unk474 = t;
        unk46C = true;
        unk46D = true;
    } else {
        unk68.fn_8001D71C(0.0001f);
        Struct_800331EC* mover = fn_mover();
        if (mover != 0) {
            mover->fn_vt12C();
            mover->fn_vtB0(0.0f);
            mover->fn_vt54(0);
        }
        unk46C = true;
        unk46D = true;
        unk470 = 0.0f;
        unk474 = t;
    }
}

// 0x8013797C
// Speeds it up (its animations too) for a time, unless it's frozen
void Struct_8012F5DC::fn_8013797C(float speed, float t) {
    if (!unk46D) {
        unk68.fn_8001D71C(speed);
        unk46C = true;
        unk46D = false;
        unk470 = 0.0f;
        unk474 = t;
    }
}

// 0x801379E8
// How much a rumble curve gives it now (negated for one that isn't steered by a pad)
float Struct_8012F5DC::fn_801379E8(int curve) {
    float r = fn_800BF968(curve, false, unk150);
    if (!(unk148 >= 0)) {
        r *= -1.0f;
    }
    return r;
}

// 0x80137A38
// Steers it (by itself) from 16 probes around it: the probes that are blocked by walls, other
// players or (when it's after a bubble) steps are left out, and it heads where one is clear and
// closest to the way it was told to head, keeping away from dirty bubbles
void Struct_8012F5DC::fn_80137A38(Struct_800331EC* mover, float dt) {
    // NON-MATCHING: first draft
    bool full = false;
    if (unk3BC <= 0.0f || unk3B4) {
        full = true;
    }
    if (!(mover->fn_vt50() & 1)) {
        return;
    }
    if (dt >= 0.0f && unk334 >= 0.0f) {
        unk334 -= dt;
    }
    Struct_8001ED98* world = fn_object()->unk50->unk58;
    if (world == 0) {
        return;
    }
    float room = unk320 - unk324;
    Struct_80104D88_Matrix m = fn_matrix(fn_object());
    Struct_80007C74 pos(m.unk0.unk30.x, m.unk0.unk30.y, m.unk0.unk30.z);
    Struct_80007C74 dir(*mover->fn_vt80());
    float length = sqrtf(dir.fn_lengthSq());
    float ahead = unk3C0 < length - unk324 ? unk3C0 : length - unk324;
    if (length - unk324 < room) {
        room = length - unk324;
    }
    if (room <= 0.0f) {
        return;
    }
    fn_normalize(dir);
    Struct_80021F3C* bubble = 0;
    Struct_80021F3C* manager = fn_getObject(unk4C0);
    if (manager != 0 && manager->fn_vt44() == 0x2Fu) {
        Struct_80127890* part = static_cast<Struct_80127890*>(manager->unk34);
        if (part != 0) {
            bubble = part->fn_8012D9D0(pos, unk3CC);
        }
    }
    if (bubble != 0) {
        Struct_80007C74 away = fn_normalized(pos - fn_posOf(bubble));
        dir += away;
        dir *= 0.5f;
        fn_normalize(dir);
    }
    for (int i = 0; i < 16; i++) {
        unk190[i].unk14 = true;
        unk190[i].unkC = fn_along(unk190[i], dir);
        unk190[i].unk10 = room;
    }
    Struct_80009DAC* body = fn_object()->unk2C->unk14;
    int mask = body->unk5C;
    body->unk5C = 0;
    bool allBlocked = true;
    bool allClear = true;
    bool near = false;
    for (int j = 0; j < 16; j++) {
        Struct_800BE874_Probe* probe = &unk190[j];
        float dist = ahead;
        bool clear = true;
        Struct_80007C74 from(pos);
        from.y += 0.3f;
        Struct_80007C74 to;
        probe->fn_way(&to);
        to *= room;
        to += from;
        from.y += unk324;
        to.y += unk324;
        Struct_80007C74 a(pos);
        Struct_80007C74 b;
        probe->fn_way(&b);
        b *= ahead;
        b += pos;
        if (full) {
            Struct_80021D14* group = fn_object()->unk50->fn_8005F140("HoleGroup");
            if (group != 0) {
                Struct_80009A94<Struct_80021F3C*> others = group->unk8;
                for (unsigned int k = 0; k < others.unk4; k++) {
                    Struct_80021F3C* other = others.unk0[k];
                    if (other != 0) {
                        Struct_80007C74 centre = fn_posOf(other);
                        float t;
                        Struct_80007C74 closest;
                        if (fn_800133E4(reinterpret_cast<Struct_800059D4*>(&centre),
                                        reinterpret_cast<Struct_800059D4*>(&a),
                                        reinterpret_cast<Struct_800059D4*>(&b), &t,
                                        reinterpret_cast<Struct_800059D4*>(&closest),
                                        unk48C)) {
                            near = true;
                            clear = false;
                            a -= closest;
                            dist = sqrtf(a.fn_lengthSq());
                            break;
                        }
                    }
                }
            }
        }
        float free = room;
        bool open = true;
        if (unk3A0 == 1) {
            Struct_8000A870 hit;
            if (world->fn_80015144(unk324, &from, &to, &hit, 6,
                                   (unsigned int)fn_object()->unk60[0]) &&
                fabsf(hit.unk0.y) < 0.5f) {
                open = false;
                from -= hit.unkC;
                free = sqrtf(from.fn_lengthSq());
            }
        }
        if (full) {
            probe->unk14 = open && clear;
            probe->unk10 = free < dist ? free : dist;
        } else {
            probe->unk14 = open;
            probe->unk10 = free;
        }
        allClear &= probe->unk14;
        allBlocked &= !probe->unk14;
    }
    if (near) {
        unk3B4 = true;
    } else {
        unk3B4 = false;
        if (full) {
            unk3BC = unk3B8;
        }
    }
    fn_object()->unk2C->unk14->unk5C = mask;

    if (allClear) {
        if (dt >= 0.0f && !unk3B4 && unk334 > 0.0f) {
            Struct_80007C74 want(*mover->fn_vt80());
            unk310 = want;
            unk31C = true;
            Struct_80007C74 step = want - unk328;
            step *= 2.0f * dt;
            step += unk328;
            mover->fn_vt8C(&step);
            unk328 = step;
        }
        return;
    }
    int best = -1;
    if (allBlocked) {
        float bestDist = -1.0f;
        for (int k = 0; k < 16; k++) {
            if (unk190[k].unk10 > bestDist) {
                best = k;
                bestDist = unk190[k].unk10;
            }
        }
    } else {
        float bestDot = -1.5f;
        for (int k = 0; k < 16; k++) {
            if (unk190[k].unk14 && unk190[k].unkC > bestDot) {
                best = k;
                bestDot = unk190[k].unkC;
            }
        }
    }
    if (best >= 0) {
        Struct_80007C74 way;
        unk190[best].fn_way(&way);
        way *= 2.0f * unk320;
        unk310 = *mover->fn_vt80();
        unk31C = true;
        if (dt >= 0.0f && !unk3B4) {
            if (unk334 <= 0.0f) {
                unk328 = unk310;
            }
            unk334 = 0.5f;
            Struct_80007C74 step = way - unk328;
            step *= 2.0f * dt;
            step += unk328;
            mover->fn_vt8C(&step);
            unk328 = step;
        } else {
            mover->fn_vt8C(&way);
        }
    }
}

// 0x80138B58
// The weight of the dash's curve at t (1 if it hasn't one)
float Struct_8012F5DC::fn_80138B58(float t) {
    float w = 1.0f;
    if (unk3F0 != 0) {
        w = unk3F0->fn_8002A578(t);
    }
    return w;
}

// 0x80138BA8
// The animations the character part blends (and how many)
Struct_8001C9D4* Struct_8012F5DC::fn_vt54(int* count) {
    *count = 17;
    return unk4C4;
}
