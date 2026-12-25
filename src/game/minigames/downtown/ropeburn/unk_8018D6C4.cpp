// Rope Burn: The climber: a behaviour part for a character that climbs up and down the winches'
// ropes, jumps between two of them, stands on ledges it's told about, and plays the climbing
// animations and sounds, with the scripts' functions for it. The file name and the names in it are
// made up.
// NON-MATCHING: 4 functions
#include "game/minigames/downtown/ropeburn/unk_8018D6C4.h"
#include "game/minigames/downtown/ropeburn/unk_8019023C.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/sound/unk_80047788.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/system/unk_80020014.h"
#include "engine/math/unk_80093884.h"
#include "engine/memory/unk_8009597C.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <stdio.h>
#include <new>

extern "C" {
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrix* m, int op);
}

#pragma explicit_zero_data on
float lbl_804E5BC8 = 0.0f;
float lbl_804E5BCC = 1.0f;
#pragma explicit_zero_data reset

inline Struct_80007C74::Struct_80007C74()
{
}

// The climber the script function is for (0 if it isn't one)
static inline Struct_8018D6C4* fn_climber(gmThread* a_thread)
{
    Struct_80021F3C* o = static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks());
    if (o != 0 && o->fn_vt44() == 0x57u) {
        return static_cast<Struct_8018D6C4*>(o->unk34);
    }
    return 0;
}

// Sets what a sound calls when it's done
static inline void fn_setCallback(Struct_800477D4* s,
                                  void (*callback)(Struct_800477D4* s, void* data, int x),
                                  void* data)
{
    s->unk54 = callback;
    s->unk58 = data;
}

// Whether button was pressed this frame on pad (by its place in the button map)
static inline bool fn_pressed(const Struct_80029550* pad, int button)
{
    unsigned char b = pad->unkC != 0 ? pad->unkC[button] : button;
    return (pad->unk18 & (1 << b)) != 0 && (pad->unk14 & (1 << b)) == 0;
}

// 0x8018D6C4
Struct_8018D6C4::~Struct_8018D6C4()
{
}

// What the climber's doing, to begin with
inline Struct_8018D6C4_State::Struct_8018D6C4_State()
{
    unk0 = 0;
    unk4 = static_cast<Struct_80021F3C*>(0);
    unk8 = 1.0f;
    unk18 = 1.0f;
    unk1C = 0.0f;
    unk2C[1] = 0;
    unk2C[0] = 0;
    unk34[0] = unk34[1] = static_cast<Struct_80021F3C*>(0);
    unk3C = 10.0f;
    unk14 = -22.0f;
    unk40 = 1.0f;
    unk44 = 2.0f;
    unk48 = 1.0f;
    unk4C = -10.0f;
    unk54 = false;
    unk55 = false;
    unk50 = 0;
    unk5C = 0.0f;
    unk60 = 0;
    unk6D = false;
    unk6F = false;
    unk70 = false;
    unk6E = false;
    unk74 = 0.0f;
    unk64 = 0;
    unk68 = 0.0f;
    unk6C = false;
    unk78 = 0;
    unk7C = 0.0f;
    unk84 = 0;
    unk80 = 0;
    unk88 = 0.0f;
}

inline Struct_8018D6C4_Ledges::Struct_8018D6C4_Ledges()
{
    unk0 = 0.0f;
    unk25 = false;
    unk24 = false;
}

// Whether there's a ledge near p, reaching d above (below if d is negative)
inline bool Struct_8018D6C4_Ledges::fn_ledgeAt(const Struct_80007C74& p, float d) const
{
    for (unsigned int i = 0; i < unk4.unk4; i++) {
        Struct_80007C74 ledge = unk4.unk0[i];
        Struct_80007C74 size = unk14.unk0[i];
        if (fabsf(ledge.x - p.x) < size.x && fabsf(ledge.z - p.z) < size.z) {
            if (d > 0.0f) {
                if (p.y + d > ledge.y && p.y < ledge.y + size.y) {
                    return true;
                }
            } else if (p.y + d < ledge.y + size.y && p.y > ledge.y) {
                return true;
            }
        }
    }
    return false;
}

// The factory inlines it (it has no address of its own)
inline Struct_8018D6C4::Struct_8018D6C4()
{
    unk574 = 0;
    unk570 = 0;
}

// 0x8018D780
// Makes a climber's part for o from its data
Struct_8018D6C4* fn_8018D780(Struct_80021F3C* o, Struct_8018D6C4_Data* data)
{
    Struct_8018D6C4* p = (Struct_8018D6C4*)fn_800959F4(sizeof(Struct_8018D6C4), 0);
    new (p) Struct_8018D6C4;
    p->fn_vt10(o);
    p->fn_800BEBE8(data, true);
    p->unk39C.unk58 = 0;
    p->unk39C.unk0 = data->unkC4;
    p->unk39C.unk8 = data->unkC8;
    p->unk39C.unk18 = data->unkD8;
    p->unk39C.unk2C[0] = data->unkDC;
    p->unk39C.unk2C[1] = data->unkE0;
    p->unk39C.unkC = data->unkCC;
    p->unk39C.unk10 = data->unkD0;
    p->unk39C.unk14 = data->unkD4;
    p->unk39C.unk20 = fn_posOf(o);
    p->unk39C.unk3C = data->unkE4;
    p->unk39C.unk40 = data->unkE8;
    p->unk39C.unk44 = data->unkEC;
    p->unk39C.unk48 = data->unkF0;
    p->unk39C.unk4C = data->unkF8;
    p->unk39C.unk50 = data->unkFC;
    fn_801901E4(lbl_804E6770);
    return p;
}

// 0x8018DA04
// Releases it
void Struct_8018D6C4::fn_vt0C()
{
    if (unk570 != 0) {
        fn_setCallback(unk570, 0, 0);
        unk570->fn_80047AB4(0.0f, false);
    }
    if (unk574 != 0) {
        fn_setCallback(unk574, 0, 0);
        unk574->fn_80047AB4(0.0f, false);
    }
    this->~Struct_8018D6C4();
    fn_80095A24(this);
}

// 0x8018DA9C
// Switches it on: finds its camera's object and its winches
bool Struct_8018D6C4::fn_vt14()
{
    Struct_800BE874::fn_vt14();
    Struct_80021F3C* t = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk39C.unk0);
    if (t != 0) {
        unk39C.unk4 = t;
    }
    for (int i = 0; i < 2; i++) {
        Struct_80021F3C* w = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk39C.unk2C[i]);
        if (w != 0) {
            unk39C.unk34[i] = w;
        }
    }
    return true;
}

// 0x8018DB3C
// Changes what it's doing (0 climbing, 1 jumping, 2 falling off)
void Struct_8018D6C4::fn_8018DB3C(int state)
{
    if (state != unk39C.unk58) {
        switch (unk39C.unk58) {
        case 0:
            unk39C.unk68 = -1.0f;
            break;
        default:
            break;
        }
        switch (state) {
        case 0:
            break;
        case 1:
            unk39C.unk78 = 0;
            if (unk570 != 0) {
                unk570->fn_80047AB4(0.1f, false);
                fn_setCallback(unk570, 0, 0);
                unk570 = 0;
            }
            if (unk574 != 0) {
                unk574->fn_80047AB4(0.1f, false);
                fn_setCallback(unk574, 0, 0);
                unk574 = 0;
            }
            break;
        case 2:
            unk39C.unk88 = unk39C.unk44;
            fn_8018F8B4("OnFallStart");
            if (unk570 != 0) {
                unk570->fn_80047AB4(0.1f, false);
                fn_setCallback(unk570, 0, 0);
                unk570 = 0;
            }
            if (unk574 != 0) {
                unk574->fn_80047AB4(0.1f, false);
                fn_setCallback(unk574, 0, 0);
                unk574 = 0;
            }
            break;
        default:
            break;
        }
        unk39C.unk58 = state;
    }
}

// 0x8018DC84
// Steps it on by dt
void Struct_8018D6C4::fn_vt2C(float dt)
{
    switch (unk39C.unk58) {
    case 0:
    default:
        fn_8018DD14(dt);
        break;
    case 1:
        fn_8018E17C(dt);
        break;
    case 2:
        fn_8018E814(dt);
        break;
    }
    fn_8018EE2C();
    fn_vt70(dt);
}

// 0x8018DD14
// Climbs: moves up and down the rope as the pad says
void Struct_8018D6C4::fn_8018DD14(float dt)
{
    // NON-MATCHING: first draft
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_8001DA18* e = o->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    mover->fn_vt54(0);
    if (unk39C.unk54) {
        fn_8018DB3C(2);
    }
    float last = unk39C.unk5C;
    unk39C.unk74 = 0.0f;
    if (unk39C.unk68 > -1.0f) {
        unk39C.unk68 -= dt;
        if (unk39C.unk68 > 0.0f) {
            if (!unk39C.unk6C) {
                unk39C.unk5C = unk39C.unk8;
            } else {
                unk39C.unk5C = 0.0f;
            }
        } else {
            unk39C.unk6C = false;
            unk39C.unk5C = 0.0f;
        }
    } else {
        unk39C.unk5C = 0.0f;
        unk39C.unk64 = 0;
    }
    if (unk39C.unk55) {
        unk39C.unk5C = 0.0f;
        unk39C.unk64 = 0;
        float v = unk39C.unk5C;
        unk39C.unk5C *= 0.25f;
        unk39C.unk5C += 0.75f * last;
        if (fabsf(v) < 0.000001f && fabsf(unk39C.unk5C) < 0.01f) {
            unk39C.unk5C = 0.0f;
        }
        Struct_80007C74 d(0.0f, unk39C.unk5C * dt, 0.0f);
        mover->fn_vt118(&d, true);
        unk68.fn_8001CE00(e);
        fn_8018EAE8(o, e);
        unk68.fn_8001CE54();
        fn_8018EB90(true, dt);
        return;
    }
    if (unk148 >= 0) {
        Struct_8010BFDC* drawer = lbl_804E6A20->fn_get(unk14C);
        Struct_80023FF8* camera = drawer != 0 ? drawer->fn_8010C1A0() : 0;
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            pad->fn_80029FFC(0);
            float y = pad->fn_80029FFC(1) / 127.0f;
            if (camera != 0) {
                if (fn_pressed(pad, 0x57)) {
                    fn_8018DB3C(1);
                }
                if (y < -0.25f) {
                    unk39C.unk5C = unk39C.unk8;
                } else if (y > 0.25f) {
                    unk39C.unk5C = -unk39C.unkC;
                }
            }
        }
    } else {
        fn_8018EF98(dt);
    }
    float v = unk39C.unk5C;
    unk39C.unk5C *= 0.25f;
    unk39C.unk5C += 0.75f * last;
    if (fabsf(v) < 0.000001f && fabsf(unk39C.unk5C) < 0.01f) {
        unk39C.unk5C = 0.0f;
    }
    unk39C.unk6D = false;
    unk39C.unk6F = false;
    unk39C.unk70 = false;
    Struct_80007C74 d(0.0f, unk39C.unk5C * dt, 0.0f);
    float y = o->unk6C->unk10.unk30.y;
    if (y + d.y > unk39C.unk20.y + unk39C.unk3C) {
        d.y = unk39C.unk20.y + unk39C.unk3C - y;
        unk39C.unk6D = true;
        unk39C.unk6F = true;
    } else if (y + d.y < unk39C.unk20.y) {
        d.y = unk39C.unk20.y - y;
        unk39C.unk6D = true;
        unk39C.unk70 = true;
    }
    mover->fn_vt118(&d, true);
    unk68.fn_8001CE00(e);
    fn_8018EAE8(o, e);
    unk68.fn_8001CE54();
    fn_8018EB90(true, dt);
    fn_8018F644();
}

// 0x8018E17C
// Jumps from one rope to the other
void Struct_8018D6C4::fn_8018E17C(float dt)
{
    // NON-MATCHING: first draft
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_8001DA18* e = o->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    Struct_8019023C* winches[2];
    for (int i = 0; i < 2; i++) {
        winches[i] = 0;
        Struct_80021F3C* w = fn_getObject(unk39C.unk34[i]);
        if (w != 0 && w->fn_vt44() == 0x59u) {
            winches[i] = static_cast<Struct_8019023C*>(w->unk34);
        }
    }
    switch (unk39C.unk78) {
    case 0:
        unk39C.unk78 = 1;
        unk39C.unk7C = unk39C.unk40;
        unk39C.unk74 = -0.5f * (unk39C.unk14 * unk39C.unk40);
        unk39C.unk74 += -0.5f * (unk39C.unk14 * sqrtf(unk39C.unk48 / (-0.5f * unk39C.unk14)));
        unk39C.unk80 = unk39C.unk60;
        unk39C.unk84 = unk39C.unk80 ^ 1;
        unk548.unk25 = true;
        unk548.unk24 = true;
        fn_8018F8B4("OnJump");
        break;
    case 1: {
        unk39C.unk7C -= dt;
        if (unk39C.unk7C <= 0.0f) {
            unk39C.unk7C = 0.0f;
            unk39C.unk78 = 2;
        }
        float t = unk39C.unk7C / unk39C.unk40;
        Struct_80007C74 next(o->unk6C->unk10.unk30);
        next.y += unk39C.unk74 * dt;
        Struct_80007C74 from(o->unk6C->unk10.unk30);
        Struct_80007C74 to(o->unk6C->unk10.unk30);
        if (winches[unk39C.unk80] != 0) {
            winches[unk39C.unk80]->fn_801909F8(&from);
            from.y = next.y;
        }
        if (winches[unk39C.unk84] != 0) {
            winches[unk39C.unk84]->fn_801909F8(&to);
            to.y = next.y;
        }
        next.x = to.x * (1.0f - t) + from.x * t;
        next.z = unk39C.unk20.z;
        if (next.y > unk39C.unk20.y + unk39C.unk3C) {
            next.y = unk39C.unk20.y + unk39C.unk3C;
            if (unk39C.unk74 > 0.0f) {
                unk39C.unk74 = 0.0f;
            }
        }
        if (next.y < unk39C.unk20.y) {
            next.y = unk39C.unk20.y;
        }
        if (unk39C.unk54 && unk39C.unk74 > 0.0f) {
            fn_8018F8B4("OnHitHeadInJump");
            unk39C.unk74 = 0.0f;
        }
        from = fn_posOf(o);
        next -= from;
        mover->fn_vt118(&next, true);
        unk39C.unk74 += unk39C.unk14 * dt;
        if (unk39C.unk74 < unk39C.unk4C) {
            unk39C.unk74 = unk39C.unk4C;
        }
        break;
    }
    case 2:
        unk39C.unk60 = unk39C.unk84;
        fn_8018EB90(false, dt);
        if (!unk39C.unk54) {
            fn_8018F8B4("OnLand");
            Struct_8019023C* w = winches[unk39C.unk60];
            if (w != 0 && w->unk5C < 0.0f) {
                unk39C.unk68 = 0.5f;
            }
            fn_8018DB3C(0);
        } else {
            fn_8018F8B4("OnJumpedOntoLedge");
            Struct_80007C74 next(o->unk6C->unk10.unk30);
            next.y += unk39C.unk74 * dt;
            Struct_80007C74 p(o->unk6C->unk10.unk30);
            if (winches[unk39C.unk84] != 0) {
                winches[unk39C.unk84]->fn_801909F8(&p);
                p.y = next.y;
            }
            next.x = p.x;
            next.z = unk39C.unk20.z;
            if (next.y > unk39C.unk20.y + unk39C.unk3C) {
                next.y = unk39C.unk20.y + unk39C.unk3C;
                if (unk39C.unk74 > 0.0f) {
                    unk39C.unk74 = 0.0f;
                }
            }
            if (next.y < unk39C.unk20.y) {
                next.y = unk39C.unk20.y;
            }
            unk39C.unk74 += unk39C.unk14 * dt;
            if (unk39C.unk74 < unk39C.unk4C) {
                unk39C.unk74 = unk39C.unk4C;
            }
            p = fn_posOf(o);
            next -= p;
            mover->fn_vt118(&next, true);
            fn_8018DB3C(2);
        }
        break;
    }
    if (unk39C.unk58 == 1) {
        unk68.fn_8001CE00(e);
        if (unk39C.unk74 > 0.0f) {
            unk428[3].unkC = 1.0f;
        } else {
            unk428[5].unkC = 1.0f;
        }
        unk68.fn_8001CE54();
    } else {
        unk68.fn_8001CE00(e);
        if (!unk39C.unk54) {
            unk68.fn_8001D09C(0.01f);
            unk428[0].unkC = 1.0f;
        } else {
            unk428[5].unkC = 1.0f;
        }
        unk68.fn_8001CE54();
    }
}

// 0x8018E814
// Falls off the rope
void Struct_8018D6C4::fn_8018E814(float dt)
{
    // NON-MATCHING: first draft
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_8001DA18* e = o->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    unk39C.unk88 -= dt;
    if (unk39C.unk54) {
        unk39C.unk88 = unk39C.unk44;
    }
    if (unk39C.unk88 < 0.0f) {
        fn_8018F8B4("OnFallEnd");
        fn_8018DB3C(0);
        unk68.fn_8001CE00(e);
        unk68.fn_8001D09C(0.01f);
        unk428[0].unkC = 1.0f;
        unk68.fn_8001CE54();
        return;
    }
    unk68.fn_8001CE00(e);
    float t = fn_clamp(unk39C.unk88 / unk39C.unk44, lbl_804E5BC8, lbl_804E5BCC);
    if (unk428[4].unk4 != 0) {
        unk428[4].unk4->fn_setPhase(1.0f - t);
    }
    unk428[4].unkC = 1.0f;
    unk68.fn_8001CE54();
    Struct_80007C74 next(o->unk6C->unk10.unk30);
    next.y += unk39C.unk74 * dt;
    unk39C.unk74 = unk39C.unk14 * dt + unk39C.unk74;
    if (unk39C.unk74 < unk39C.unk4C) {
        unk39C.unk74 = unk39C.unk4C;
    }
    next -= Struct_80007C74(o->unk6C->unk10.unk30);
    mover->fn_vt118(&next, true);
    fn_8018EB90(false, dt);
}

// 0x8018EA10
// Names the climbing animations
void Struct_8018D6C4::fn_vt58()
{
    unk428[0].unk14 = 2;
    unk428[0].unk28 = "Idle";
    unk428[1].unk14 = 2;
    unk428[1].unk28 = "ClimbUp";
    unk428[2].unk14 = 2;
    unk428[2].unk28 = "ClimbDown";
    unk428[3].unk14 = 2;
    unk428[3].unk28 = "Jump";
    unk428[4].unk14 = 8;
    unk428[4].unk28 = "Fall";
    unk428[4].unk1C = 0.25f;
    unk428[5].unk14 = 2;
    unk428[5].unk28 = "JumpFall";
}

// 0x8018EAE8
// Picks the climbing animation from the speed
void Struct_8018D6C4::fn_8018EAE8(Struct_80021F3C* o, Struct_8001DA18* e)
{
    if (unk39C.unk6D) {
        unk428[0].unkC = 1.0f;
    } else if (unk39C.unk5C > 0.000001f) {
        unk428[1].unkC = 1.0f;
        unk428[1].fn_setSpeed(unk39C.unk5C / unk39C.unk8);
    } else if (unk39C.unk5C < -0.000001f) {
        float speed = unk39C.unkC;
        if (unk39C.unk6E) {
            speed /= unk39C.unk10;
        }
        unk428[2].unkC = 1.0f;
        unk428[2].fn_setSpeed(-unk39C.unk5C / speed);
    } else {
        unk428[0].unkC = 1.0f;
    }
}

// 0x8018EB90
// Moves the climber along the rope it's on (with the winch's speed if move is set)
void Struct_8018D6C4::fn_8018EB90(bool move, float dt)
{
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    unk39C.unk6E = false;
    if (mover == 0) {
        return;
    }
    Struct_80007C74 pos = fn_posOf(o);
    Struct_80007C74 next;
    next.x = pos.x;
    next.y = pos.y;
    Struct_80021F3C* a = fn_getObject(unk39C.unk34[unk39C.unk60]);
    if (a != 0 && a->fn_vt44() == 0x59u) {
        Struct_8019023C* w = static_cast<Struct_8019023C*>(a->unk34);
        w->fn_801909F8(&next);
        next.y = pos.y;
        if (move) {
            float v = w->unk5C;
            if (unk39C.unk6F && v > 0.0f) {
                v = 0.0f;
            } else if (unk39C.unk70 && v < 0.0f) {
                v = 0.0f;
            }
            next.y += v * dt;
        }
        if (w->unk5C > 0.0f) {
            unk39C.unk6E = true;
        }
        w->unk50 = pos;
    }
    Struct_80021F3C* b = fn_getObject(unk39C.unk34[unk39C.unk60 ^ 1]);
    if (b != 0 && b->fn_vt44() == 0x59u) {
        static_cast<Struct_8019023C*>(b->unk34)->unk50 = pos;
    }
    next.z = unk39C.unk20.z;
    if (next.y < unk39C.unk20.y) {
        next.y = unk39C.unk20.y;
        unk39C.unk6D = true;
    } else if (next.y > unk39C.unk20.y + unk39C.unk3C) {
        next.y = unk39C.unk20.y + unk39C.unk3C;
        unk39C.unk6D = true;
    }
    next -= pos;
    mover->fn_vt118(&next, true);
}

// 0x8018EE2C
// Keeps the camera's object near the climber's height
void Struct_8018D6C4::fn_8018EE2C()
{
    Struct_80021F3C* t = fn_getObject(unk39C.unk4);
    if (t != 0) {
        Struct_80031DC8_Matrix m = t->unk6C->unk10;
        Struct_80007C74 p(m.unk30);
        float y = Struct_80023F8C::unk4->unk6C->unk10.unk30.y;
        y += unk39C.unk1C;
        bool moved = false;
        if (y < p.y) {
            p.y = y;
            moved = true;
        } else {
            float low = y - unk39C.unk18;
            if (low > p.y) {
                moved = true;
                p.y = low;
            }
        }
        if (moved) {
            m.unk30.x = p.x;
            m.unk30.y = p.y;
            m.unk30.z = p.z;
            m.unkC &= ~0x20000;
            RwFrameTransform(t->unk6C, &m, 0);
        }
    }
}

// 0x8018EF98
// Works out what to do when no pad steers it
void Struct_8018D6C4::fn_8018EF98(float dt)
{
    // NON-MATCHING: first draft
    Struct_80007C74 pos = fn_posOf(Struct_80023F8C::unk4);
    unk548.unk0 -= dt;
    if (unk548.unk0 <= 0.0f) {
        unk548.unk0 = 1.0f - fn_800BF968(0, false, unk150);
        unk548.unk0 *= 0.25f;
        unk548.unk24 = !unk548.fn_ledgeAt(pos, unk39C.fn_jumpHeight());
        unk548.unk25 = !unk548.fn_ledgeAt(pos, -0.5f);
    }
    Struct_80021F3C* a = fn_getObject(unk39C.unk34[unk39C.unk60]);
    Struct_80021F3C* b = fn_getObject(unk39C.unk34[unk39C.unk60 ^ 1]);
    if (a != 0 && b != 0 && a->fn_vt44() == 0x59u && b->fn_vt44() == 0x59u) {
        Struct_8019023C* w = static_cast<Struct_8019023C*>(a->unk34);
        Struct_8019023C* other = static_cast<Struct_8019023C*>(b->unk34);
        if (w->unk5C > -0.000001f) {
            if (!unk548.unk24) {
                if (unk39C.unk50 != 0) {
                    if (other->unk5C > -0.000001f) {
                        fn_8018DB3C(1);
                    } else if (w->unk5C > 0.000001f) {
                        unk39C.unk5C = -unk39C.unkC;
                    } else {
                        unk39C.unk5C = 0.0f;
                    }
                } else {
                    fn_8018DB3C(1);
                }
            } else {
                unk39C.unk5C = unk39C.unk8;
                if (other->unk5C > w->unk5C) {
                    Struct_80007C74 q;
                    other->fn_801909F8(&q);
                    q.z = pos.z;
                    q.y = pos.y;
                    if (!unk548.fn_ledgeAt(q, unk39C.fn_jumpHeight())) {
                        fn_8018DB3C(1);
                    }
                }
            }
        } else {
            if (unk548.unk24) {
                unk39C.unk5C = unk39C.unk8;
            }
            if (other->unk5C > w->unk5C) {
                Struct_80007C74 q;
                other->fn_801909F8(&q);
                q.z = pos.z;
                q.y = pos.y;
                if (!unk548.fn_ledgeAt(q, unk39C.fn_jumpHeight())) {
                    fn_8018DB3C(1);
                }
            }
            if (!unk548.unk25 && w->unk5C < -unk39C.unk8) {
                fn_8018DB3C(1);
            }
        }
    }
}

// 0x8018F608
// A sound's callback: lets go of it once it's done
static void fn_8018F608(Struct_800477D4* s, void* data, int x)
{
    Struct_8018D6C4* c = static_cast<Struct_8018D6C4*>(data);
    if (x == 0 && c != 0) {
        if (s == c->unk570) {
            c->unk570 = 0;
        }
        if (s == c->unk574) {
            c->unk574 = 0;
        }
    }
}

// 0x8018F644
// Plays the sounds of climbing up and down
void Struct_8018D6C4::fn_8018F644()
{
    if (!unk39C.unk6F && unk39C.unk5C > 0.000001f) {
        if (unk574 != 0) {
            unk574->fn_80047AB4(0.1f, false);
            fn_setCallback(unk574, 0, 0);
            unk574 = 0;
        }
        if (unk570 == 0) {
            char name[0x40];
            sprintf(name, "%s_climbup", Struct_80023F8C::unk4->unk48.fn_80069074());
            Struct_800489D8* sounds = lbl_804E67C8->unk64;
            if (sounds != 0) {
                unk570 = sounds->fn_80048FD4(Struct_8009A2A8(name), false, 0.0f);
            }
            if (unk570 != 0) {
                fn_setCallback(unk570, fn_8018F608, this);
            }
        }
        if (unk570 != 0) {
            unk570->fn_80047C7C(unk39C.unk5C / unk39C.unk8);
        }
    } else if (!unk39C.unk70 && unk39C.unk5C < -0.000001f) {
        if (unk570 != 0) {
            unk570->fn_80047AB4(0.1f, false);
            fn_setCallback(unk570, 0, 0);
            unk570 = 0;
        }
        if (unk574 == 0) {
            char name[0x40];
            sprintf(name, "%s_climbdown", Struct_80023F8C::unk4->unk48.fn_80069074());
            Struct_800489D8* sounds = lbl_804E67C8->unk64;
            if (sounds != 0) {
                unk574 = sounds->fn_80048FD4(Struct_8009A2A8(name), false, 0.0f);
            }
            if (unk574 != 0) {
                fn_setCallback(unk574, fn_8018F608, this);
            }
        }
        if (unk574 != 0) {
            unk574->fn_80047C7C(fabsf(unk39C.unk5C) / unk39C.unkC);
        }
    } else {
        if (unk570 != 0) {
            unk570->fn_80047AB4(0.1f, false);
            fn_setCallback(unk570, 0, 0);
            unk570 = 0;
        }
        if (unk574 != 0) {
            unk574->fn_80047AB4(0.1f, false);
            fn_setCallback(unk574, 0, 0);
            unk574 = 0;
        }
    }
}

// 0x8018F8B4
// Runs the script function name of the object
void Struct_8018D6C4::fn_8018F8B4(const char* name)
{
    Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
            gmCallScript::End();
        }
    }
}

// 0x8018FAE4
// Says whether the climber is in a ledge zone
int fn_8018FAE4(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(flag, 0);
    Struct_8018D6C4* c = fn_climber(a_thread);
    if (c == 0) {
        return GM_EXCEPTION;
    }
    c->unk39C.unk54 = flag == 1;
    return GM_OK;
}

// 0x8018FBB4
// Adds the trigger object with the given name as a ledge
int fn_8018FBB4(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    Struct_8018D6C4* c = fn_climber(a_thread);
    if (c == 0) {
        return GM_EXCEPTION;
    }
    if (name != 0) {
        Struct_80021F3C* t = c->Struct_80023F8C::unk4->unk50->fn_8005E4E0(name);
        if (t != 0) {
            Struct_80007C74 v = fn_posOf(t);
            c->unk548.unk4.fn_80009A94(v);
            fn_80094F10(&t->unk6C->unk10, &v);
            c->unk548.unk14.fn_80009A94(v);
        } else {
            return GM_EXCEPTION;
        }
    }
    return GM_OK;
}

// 0x8018FD70
// Takes away the ledge at the trigger object with the given name
int fn_8018FD70(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    Struct_8018D6C4* c = fn_climber(a_thread);
    if (c == 0) {
        return GM_EXCEPTION;
    }
    if (name != 0) {
        Struct_80021F3C* t = c->Struct_80023F8C::unk4->unk50->fn_8005E4E0(name);
        if (t != 0) {
            Struct_80007C74 p = fn_posOf(t);
            for (unsigned int i = 0; i < c->unk548.unk4.unk4; i++) {
                if (fn_distance(c->unk548.unk4.unk0[i], p) < 0.000001f) {
                    c->unk548.unk4.fn_removeAt(i);
                    c->unk548.unk14.fn_removeAt(i);
                    break;
                }
            }
        } else {
            return GM_EXCEPTION;
        }
    }
    return GM_OK;
}

// 0x80190050
// Says whether a script moves the climber
int fn_80190050(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(flag, 0);
    Struct_8018D6C4* c = fn_climber(a_thread);
    if (c == 0) {
        return GM_EXCEPTION;
    }
    c->unk39C.unk55 = flag == 1;
    return GM_OK;
}

// 0x80190120
// The climber's climbing height
int fn_80190120(gmThread* a_thread)
{
    Struct_8018D6C4* c = fn_climber(a_thread);
    if (c == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(c->unk39C.unk3C);
    return GM_OK;
}

// The scripts' functions
gmFunctionEntry lbl_8039D7F0[] = {
    {"RB_Climber_SetInLedgeZone", fn_8018FAE4},
    {"RB_Climber_MarkLedgeTrigger", fn_8018FBB4},
    {"RB_Climber_UnmarkLedgeTrigger", fn_8018FD70},
    {"RB_Climber_SetScriptedState", fn_80190050},
    {"RB_Climber_GetClimbHeight", fn_80190120},
};

// 0x801901E4
void fn_801901E4(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039D7F0, 5);
}
