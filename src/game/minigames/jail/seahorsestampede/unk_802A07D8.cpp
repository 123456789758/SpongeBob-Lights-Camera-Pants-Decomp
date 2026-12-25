// Seahorse Stampede: The players: a character steered by a pad or by the computer, which keeps away
// from the others, carries, passes and tackles for the ball, and jumps into the goal. Also the
// players' script functions (SeaHorseStampePlayer_*). The file name and the names in it are made
// up.
// NON-MATCHING: 7 functions

#include "game/minigames/jail/seahorsestampede/unk_802A07D8.h"
#include "game/rendering/unk_800AB6D8.h"

#include <math.h>
#include <string.h>

#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/camera/unk_8004FA34.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/math/unk_80093884.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/physics/unk_80013D40.h"
#include "game/rendering/unk_8010BC20.h"
#include "game/unk_ids.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <new>

extern "C" {
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrix* m, int combine);
RwMatrix* RwFrameGetLTM(RwFrame* frame);
}

inline Struct_80007C74::Struct_80007C74() {}

// Whether a button of pad was just pressed
inline bool fn_pressedButton(Struct_80029550* pad, int button) {
    // NON-MATCHING: first draft
    unsigned char mapped = pad->unkC != 0 ? pad->unkC[button] : button;
    int bit = 1 << mapped;
    return (pad->unk18 & bit) != 0 && (pad->unk14 & bit) == 0;
}

// 0x802A69C4
// Constructs a T in the memory given
template <class T>
T* fn_802A69C4(T* p) {
    return new (p) T;
}

// How far through its animation a is (0 if it isn't playing)
inline float fn_phaseOf(const Struct_8001C9D4& a) {
    float t = 0.0f;
    if (a.unk4 != 0) {
        t = a.unk4->fn_phase();
    }
    return t;
}

// Sets a row of a matrix
static inline void fn_setRow(RwV3d* row, const Struct_80007C74& v) {
    row->x = v.x;
    row->y = v.y;
    row->z = v.z;
}

extern gmFunctionEntry lbl_803A1AD8[10];

// 0x802A07D8
Struct_802A07D8::Struct_802A07D8() {
    unk62C = fn_randRange(0.0f, 1.0f) > 0.5f ? 1.0f : -1.0f;
    unk630 = fn_randRange(0.0f, 6.2831855f);
    unk634 = 0.0f;
    unk638 = 0.0f;
    unk39C = 0;
    unk420 = 0.0f;
    unk428 = -1.0f;
    unk42C = 0.0f;
}

// 0x802A0988
Struct_802A07D8::~Struct_802A07D8() {
}

// 0x802A0A0C
// Makes a new player for o from data
Struct_802A07D8* fn_802A0A0C(Struct_80021F3C* o, Struct_802A0A0C_Data* data) {
    Struct_802A07D8* p = static_cast<Struct_802A07D8*>(fn_800959F4(sizeof(Struct_802A07D8), 0));
    fn_802A69C4(p);
    p->fn_vt10(o);
    p->fn_800BEBE8(data, true);
    p->unk3A0.unk0 = data->unkC4;
    p->unk3A0.unk8 = data->unkC8;
    p->unk3A0.unkC = data->unkCC;
    p->unk3A0.unk10 = data->unkD0;
    p->unk3A0.unk14 = cos(0.017453292f * data->unkD4);
    p->unk3A0.unk18 = data->unkD8;
    p->unk3A0.unk1C = data->unkDC;
    p->unk3A0.unk24 = cos(0.017453292f * data->unkE0);
    p->unk3A0.unk28 = data->unkE4;
    p->unk3A0.unk2C = cos(0.017453292f * data->unkE8);
    p->unk3A0.unk30 = cos(0.017453292f * data->unkEC);
    p->unk620 = data->unkF0;
    p->unk624 = data->unkF4;
    p->unk628 = data->unkF8;
    if (o->unk28 != 0 && static_cast<Struct_800331EC*>(o->unk28)->fn_vt4C() == 3) {
        Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
        mover->fn_vt64(0x409);
        p->unk63C = mover->fn_vtB4();
    }
    fn_802A697C(lbl_804E6770);
    return p;
}

// 0x802A0B98
// Releases it
void Struct_802A07D8::fn_vt0C() {
    this->~Struct_802A07D8();
    fn_80095A24(this);
}

// 0x802A0BDC
bool Struct_802A07D8::fn_vt14() {
    Struct_800BE874::fn_vt14();
    return true;
}

// 0x802A0C00
// Sets what it's doing
void Struct_802A07D8::fn_802A0C00(int state) {
    if (state != unk39C) {
        switch (unk39C) {
        case 1: {
            Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
            mover->fn_vt64(0x409);
            mover->fn_vt98(0.0f);
            mover->fn_vt54(0);
            unk420 = mover->fn_vtAC();
            break;
        }
        }
        switch (state) {
        case 0:
            break;
        case 1: {
            Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
            mover->fn_vt64(0x400);
            float speed = unk470[2].unk0 != 0 ? unk470[2].unk0->unk14 : 0.0f;
            mover->fn_vt98(speed);
            mover->fn_vt54(0);
            mover->fn_vtDC(1.0f);
            mover->fn_vtB0(unk420);
            break;
        }
        case 2:
            unk448.unk0 = 0;
            break;
        }
        unk39C = state;
    }
}

// 0x802A0D7C
void Struct_802A07D8::fn_vt2C(float dt) {
}

// 0x802A0D80
// Steps it on by dt
void Struct_802A07D8::fn_802A0D80(float dt) {
    switch (unk39C) {
    case 0:
        fn_802A0E10(dt);
        break;
    default:
    case 1:
        fn_802A1FF4(dt);
        break;
    case 2:
        fn_802A205C(dt);
        break;
    }
    fn_vt70(dt);
}

// 0x802A0E10
// Steers it from its pad (or the computer) and moves it
void Struct_802A07D8::fn_802A0E10(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* e = o->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    reinterpret_cast<Struct_8002CE84*>(e)->unk24 &= ~8;
    fn_800BF8D8(&unk470[2]);
    fn_clear(&unk430);
    unk424 = 0.0f;
    if (unk148 >= 0) {
        Struct_8010BFDC* view = lbl_804E6A20->fn_get(unk14C);
        Struct_80023FF8* camera = view != 0 ? view->fn_8010C1A0() : 0;
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            float stickX = pad->fn_80029FFC(0) / 127.0f;
            float stickY = pad->fn_80029FFC(1) / 127.0f;
            if (camera != 0) {
                RwMatrix* m = RwFrameGetLTM(reinterpret_cast<Struct_80021F3C*>(camera)->unk6C);
                Struct_80007C74 move(0.0f, 0.0f, 0.0f);
                Struct_80007C74 forward(m->unk20.x, 0.0f, m->unk20.z);
                Struct_80007C74 side(m->unk0.x, 0.0f, m->unk0.z);
                fn_80051B94(&forward);
                move += forward * -stickY;
                fn_80051B94(&side);
                move += side * -stickX;
                move *= unk144;
                float speed = unk68.unkD4;
                speed *= fn_80051E04(move);
                if (speed < unk144 / 10.0f) {
                    speed = 0.0f;
                }
                fn_80051B94(&move);
                unk430 = move;
                unk424 = speed;
                if (fn_pressedButton(pad, 0x7A) || fn_pressedButton(pad, 0x7B)) {
                    unk428 = 0.25f;
                    unk42C = stickY;
                } else if (fn_pressedButton(pad, 0x79)) {
                    if (!fn_802A19BC()) {
                        fn_802A1A90();
                    }
                }
            }
        }
        if (unk428 > 0.0f) {
            unk428 -= dt;
            Struct_80021F3C* ball = fn_ball();
            if (ball != 0 && ball->fn_vt44() == 0x89u &&
                static_cast<Struct_8029A7D0*>(ball->unk34)->fn_8029EE50(o)) {
                unk428 = -1.0f;
                fn_802A0C00(2);
            }
        }
        unk68.fn_8001CE00(e);
        fn_802A48DC(mover, e);
        unk68.fn_8001CE54();
    } else {
        fn_802A3748(dt);
        unk430 *= 0.5f;
        unk430 += unk43C * 0.5f;
        unk43C = unk430;
        unk68.fn_8001CE00(e);
        fn_802A48DC(mover, e);
        unk68.fn_8001CE54();
    }
    Struct_80021F3C* ball = fn_ball();
    if (ball != 0 && ball->fn_vt44() == 0x89u) {
        Struct_8029A7D0* game = static_cast<Struct_8029A7D0*>(ball->unk34);
        if (game->unk196) {
            unk424 = 0.0f;
        }
        if (game->unk197) {
            unk424 = unk144;
            fn_copy(&unk430, unk3A0.unk40.unk0.unk30);
            Struct_80007C74 pos = o->unk6C->unk10.unk30;
            Struct_80007C74 way = unk430 - pos;
            if (fn_80051E04(way) < 1.0f) {
                unk424 = 0.0f;
                unk420 *= 0.5f;
                fn_copy(&unk430, unk3A0.unk40.unk0.unk20);
                if (unk148 < 0) {
                    unk430 += pos;
                }
                mover->fn_vt8C(&unk430);
                mover->fn_vt54(2);
            } else {
                fn_802A2F48();
                if (unk148 >= 0) {
                    unk430 -= pos;
                }
            }
        }
    }
    fn_802A4BC8(dt);
}

// Has o shoot the ball it holds, and let go of it
static inline void fn_shoot(Struct_8029A7D0* game, Struct_80021F3C* o, Struct_802A07D8_Skill& skill, float s) {
    game->fn_8029E294(o, skill.unk8, skill.unk24, s);
    skill.fn_letGo();
}

// 0x802A19BC
// Passes the ball, if it has it
bool Struct_802A07D8::fn_802A19BC() {
    Struct_80021F3C* ball = fn_ball();
    if (ball != 0 && ball->fn_vt44() == 0x89u) {
        Struct_80021F3C* o;
        Struct_8029A7D0* game = static_cast<Struct_8029A7D0*>(ball->unk34);
        o = fn_object();
        if (game->fn_8029EE50(o)) {
            fn_shoot(game, o, unk3A0, 1.0f);
            return true;
        }
    }
    return false;
}

// 0x802A1A90
// Tackles the player with the ball
bool Struct_802A07D8::fn_802A1A90() {
    if (unk3A0.unk20 <= 0.0f) {
        Struct_80021F3C* ball = fn_ball();
        if (ball != 0 && ball->fn_vt44() == 0x89u) {
            Struct_80021F3C* o = fn_object();
            Struct_8029A7D0* game = static_cast<Struct_8029A7D0*>(ball->unk34);
            Struct_80007C74 pos = o->unk6C->unk10.unk30;
            if (!game->fn_8029EE50(o) && game->fn_8029EF84() && game->fn_8029E164(&pos, unk3A0.unk28)) {
                Struct_80007C74 ballPos = ball->unk6C->unk10.unk30;
                Struct_80031DC8_Matrix m = o->unk6C->unk10;
                Struct_80007C74 d = ballPos - pos;
                float len = fn_80051E04(d);
                if (len > 0.000001f) {
                    d *= 1.0f / len;
                    Struct_80007C74 at = m.unk20;
                    fn_80051B94(&at);
                    if (fn_dot(d, at) > unk3A0.unk2C) {
                        d = at * unk3A0.unk10;
                        d += pos;
                        d -= ballPos;
                        d.y = 0.0f;
                        Struct_80021F3C* other = 0;
                        for (int i = 0; i < 4; i++) {
                            Struct_80026CAC h = game->unk34[i];
                            Struct_80021F3C* o2 = fn_getObject(h);
                            if (o2 != o && game->fn_8029EE50(o2)) {
                                other = o2;
                                game->fn_8029EC74(o2, false);
                                Struct_802A07D8* part = static_cast<Struct_802A07D8*>(o2->unk34);
                                part->fn_letGo();
                            }
                        }
                        game->fn_8029E108(&d);
                        game->fn_8029EC74(o, true);
                        if (other != 0) {
                            game->fn_8029FE48("OnTackle", o, other);
                        }
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

// 0x802A1FF4
// Just animates
void Struct_802A07D8::fn_802A1FF4(float dt) {
    Struct_8001DA18* e = fn_object()->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
    unk68.fn_8001CE00(e);
    fn_802A48DC(mover, e);
    unk68.fn_8001CE54();
}

// 0x802A205C
// Jumps to the goal with the ball and scores
void Struct_802A07D8::fn_802A205C(float dt) {
    Struct_80021F3C* o = fn_object();
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    Struct_8001DA18* e = o->unk30;
    Struct_80007C74 pos = o->unk6C->unk10.unk30;
    Struct_80021F3C* ball = fn_ball();
    Struct_8029A7D0* game = 0;
    if (ball != 0 && ball->fn_vt44() == 0x89u) {
        game = static_cast<Struct_8029A7D0*>(ball->unk34);
        if (unk448.unk0 == 0) {
            if (!game->fn_8029EE50(o)) {
                game = 0;
            } else if (game->fn_8029EF48() > 1) {
                game = 0;
            }
        }
    }
    if (game == 0) {
        fn_clear(&unk430);
        if (unk148 < 0) {
            unk430 = pos;
        }
        unk424 = 0.0f;
        fn_802A4BC8(dt);
        fn_802A0C00(0);
        return;
    }
    unk420 = 0.0f;
    fn_letGo();
    switch (unk448.unk0) {
    case 0: {
        game->unk235 = false;
        fn_clear(&game->unk204);
        fn_clear(&game->unk210);
        fn_clear(&game->unk21C);
        unk448.unk24 = 0.0f;
        fn_copy(&unk448.unk4, ball->unk6C->unk10.unk30);
        Struct_80007C74 d = unk448.unk4 - pos;
        float length = fn_80051E04(d);
        game->fn_8029F11C(unk3A0.unk8, (RwV3d*)&d);
        d -= pos;
        fn_80051B94(&d);
        d *= length;
        d += pos;
        unk448.unk10 = d;
        unk448.unk10.y = unk448.unk4.y;
        unk448.unk1C = unk448.unk4.y;
        unk448.unk20 = 0.5f * (unk3A0.unk38 * -unk3A0.unk34);
        game->fn_8029F11C(unk3A0.unk8, (RwV3d*)&d);
        d -= pos;
        fn_80051B94(&d);
        Struct_80007C74 at = o->unk6C->unk10.unk20;
        fn_80051B94(&at);
        if (fn_dot(at, d) > unk3A0.unk30) {
            float side;
            if (unk148 >= 0) {
                side = unk42C;
            } else {
                float r = fn_randRange(0.0f, 1.0f) - fn_randRange(0.0f, 1.0f);
                if (r < -0.33f) {
                    side = -1.0f;
                } else if (r > 0.33f) {
                    side = 1.0f;
                } else {
                    side = 0.0f;
                }
            }
            game->fn_8029EC74(o, false);
            game->unk235 = true;
            game->fn_8029EA0C(side, o, unk3A0.unk8);
            fn_802A0C00(0);
            unk68.fn_8001CE00(e);
            unk68.fn_8001D09C(0.01f);
            unk470[4].unkC = 1.0f;
            unk68.fn_8001CE54();
            return;
        }
        unk448.unk0 = 1;
        break;
    }
    case 1: {
        Struct_80007C74 to;
        game->fn_8029F11C(unk3A0.unk8, (RwV3d*)&to);
        if (unk148 >= 0) {
            to -= pos;
        }
        mover->fn_vt8C(&to);
        mover->fn_vt54(2);
        unk448.unk24 += dt;
        float t = unk448.unk24 / unk3A0.unk34;
        if (t > 1.0f) {
            float side;
            if (unk148 >= 0) {
                side = unk42C;
            } else {
                float r = fn_randRange(0.0f, 1.0f) - fn_randRange(0.0f, 1.0f);
                if (r < -0.33f) {
                    side = -1.0f;
                } else if (r > 0.33f) {
                    side = 1.0f;
                } else {
                    side = 0.0f;
                }
            }
            game->unk235 = true;
            game->fn_8029EA0C(side, o, unk3A0.unk8);
            fn_802A0C00(0);
            unk68.fn_8001CE00(e);
            unk68.fn_8001D09C(0.01f);
            unk470[4].unkC = 1.0f;
            unk68.fn_8001CE54();
            return;
        }
        unk448.unk20 += unk3A0.unk38 * dt;
        unk448.unk1C += unk448.unk20 * dt;
        if (unk448.unk1C < unk448.unk10.y) {
            unk448.unk1C = unk448.unk10.y;
        }
        to = unk448.unk4 * (1.0f - t) + unk448.unk10 * t;
        to.y = unk448.unk1C;
        Struct_80104D88_Matrix m = fn_matrix(ball);
        m.fn_setPos(to);
        RwFrameTransform(ball->unk6C, &m.unk0, 0);
        unk68.fn_8001CE00(e);
        unk470[0].unkC = 1.0f;
        unk68.fn_8001CE54();
        break;
    }
    default:
        game->unk235 = true;
        fn_802A0C00(0);
        break;
    }
}

// 0x802A2DFC
// Sets up its animations
void Struct_802A07D8::fn_vt58() {
    unk470[0].unk14 = 2;
    unk470[0].unk28 = "Idle";
    unk470[1].unk14 = 2;
    unk470[1].unk28 = "Walk";
    unk470[2].unk14 = 2;
    unk470[2].unk28 = "Run";
    unk470[3].unk14 = 2;
    unk470[3].unk28 = "Turn";
    unk470[4].unk14 = 8;
    unk470[4].unk28 = "Bump";
    unk470[4].unk1C = 0.5f;
    unk470[5].unk14 = 8;
    unk470[5].unk28 = "ScoreGoal0";
    unk470[5].unk1C = 0.5f;
    unk470[6].unk14 = 8;
    unk470[6].unk28 = "ScoreGoal1";
    unk470[6].unk1C = 0.5f;
    unk470[7].unk14 = 8;
    unk470[7].unk28 = "Win";
    unk470[7].unk1C = 0.5f;
    unk470[8].unk14 = 8;
    unk470[8].unk28 = "Dissapointed";
    unk470[8].unk1C = 0.5f;
}

// 0x802A2F48
// Keeps away from the other players
void Struct_802A07D8::fn_802A2F48() {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_80007C74 pos = o->unk6C->unk10.unk30;
    Struct_80007C74 way = unk430;
    way -= pos;
    if (fn_80051E04(way) > 2.0f * unk3A0.unkC) {
        fn_80051B94(&way);
        way *= 2.0f * unk3A0.unkC;
    }
    Struct_80007C74 to = way + pos;
    Struct_80021F3C* ball = fn_ball();
    Struct_80007C74 push(0.0f, 0.0f, 0.0f);
    if (ball != 0 && ball->fn_vt44() == 0x89u) {
        Struct_8029A7D0* game = static_cast<Struct_8029A7D0*>(ball->unk34);
        for (int i = 0; i < 4; i++) {
            Struct_80026CAC h = game->unk34[i];
            Struct_80021F3C* o2 = fn_getObject(h);
            if (o2 != 0 && o2 != o) {
                Struct_80007C74 pos2 = o2->unk6C->unk10.unk30;
                Struct_80007C74 d = to - pos2;
                d.y = 0.0f;
                if (fn_80051E04(d) < 2.0f * unk3A0.unkC) {
                    Struct_80007C74 apart = pos - pos2;
                    float len = fn_80051E04(apart);
                    if (len > 0.000001f) {
                        push += apart * (1.0f / len);
                    }
                }
            }
        }
    }
    if (0.0f != fn_80051E04(push)) {
        fn_80051B94(&push);
        unk430 = pos + push;
    }
}

// 0x802A3748
// Steers it when nobody's pad does
void Struct_802A07D8::fn_802A3748(float dt) {
    Struct_80021F3C* o = fn_object();
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    mover->fn_vtB8(unk63C * fn_800BF968(1, false, unk150));
    unk630 += dt;
    unk630 = fmod(unk630, 6.2831855f);
    if ((float)cos(unk630) > 0.0f) {
        unk62C = 1.0f;
    } else {
        unk62C = -1.0f;
    }
    mover->fn_vt64(0x400);
    unk424 = 0.0f;
    if (fn_goForBall()) {
        fn_802A2F48();
        return;
    }
    Struct_80021F3C* b = fn_ball();
    if (b != 0 && b->fn_vt44() == 0x89u) {
        Struct_80021F3C* carrier = static_cast<Struct_8029A7D0*>(b->unk34)->fn_8029B498(o, unk3A0.unk8);
        if (carrier != 0) {
            Struct_802A07D8* part = static_cast<Struct_802A07D8*>(carrier->unk34);
            if (part->unk148 >= 0) {
                fn_802A4820(carrier, part, dt);
            } else {
                fn_802A3978(carrier, part, dt);
            }
        }
    }
}

// 0x802A3978
// The computer's steering, from where the carrier is
void Struct_802A07D8::fn_802A3978(Struct_80021F3C* carrier, Struct_802A07D8* carrierPart, float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_80007C74 pos = o->unk6C->unk10.unk30;
    Struct_80007C74 carrierPos = carrier->unk6C->unk10.unk30;
    Struct_80021F3C* ball = fn_ball();
    if (ball == 0) {
        return;
    }
    if (ball->fn_vt44() != 0x89u) {
        return;
    }
    Struct_8029A7D0* game = static_cast<Struct_8029A7D0*>(ball->unk34);
    Struct_80007C74 goal;
    game->fn_8029F11C(unk3A0.unk8, (RwV3d*)&goal);
    float max = game->unk1BC;
    float min = game->unk1C0;
    bool ourBall = false;
    bool myBall = false;
    if (game->fn_8029EE50(o)) {
        ourBall = true;
        myBall = true;
    }
    if (game->fn_8029EE50(carrier)) {
        ourBall = true;
    }
    if (ourBall) {
        if (myBall) {
            Struct_80007C74 d = pos - goal;
            if (fabsf(d.x) > unk628) {
                unk634 = fn_randRange(0.0f, 1.5f * fn_800BF968(0, false, unk150));
                d = goal - pos;
                float far = fn_80051E04(d);
                d = goal - carrierPos;
                float carrierFar = fn_80051E04(d);
                bool passed = false;
                if (carrierFar < far) {
                    d = carrierPos - pos;
                    if ((fn_80051E04(d) > unk624 * fn_800BF968(0, false, unk150) ||
                         carrierFar < unk628 * fn_800BF968(0, false, unk150)) &&
                        !game->fn_8029F140(unk620 * fn_800BF968(0, false, unk150), unk3A0.unk8, &pos,
                                           &carrierPos, 0)) {
                        unk424 = unk144;
                        unk430 = carrierPos;
                        fn_80051B94(&d);
                        Struct_80007C74 at = o->unk6C->unk10.unk20;
                        if (fn_dot(at, d) > 0.707f) {
                            passed = true;
                            fn_802A19BC();
                        }
                    }
                }
                if (!passed) {
                    unk424 = unk144;
                    Struct_80007C74 way = goal - pos;
                    fn_80051B94(&way);
                    way *= 0.75f * unk628 * fn_800BF968(0, false, unk150);
                    way += pos;
                    if (!game->fn_8029F140(2.0f, unk3A0.unk8, &pos, &way, 0)) {
                        unk430 = goal;
                    } else {
                        unk430 = pos;
                        if (goal.x > pos.x) {
                            unk430.x -= 1.0f;
                        } else {
                            unk430.x += 1.0f;
                        }
                        unk430.z += unk62C;
                        if (unk62C > 0.0f) {
                            if (pos.z > 0.8f * max) {
                                unk630 = 1.8849556f;
                            }
                        } else if (pos.z < 0.8f * min) {
                            unk630 = 5.0265484f;
                        }
                        Struct_80007C74 other;
                        game->fn_8029F11C(unk3A0.unk8 ^ 1, (RwV3d*)&other);
                        d = other - pos;
                        if (fn_80051E04(d) < unk628) {
                            unk430.x = pos.x;
                        }
                    }
                    fn_802A2F48();
                }
            } else {
                Struct_80007C74 spot(goal.x, goal.y, goal.z);
                d = pos - spot;
                if (d.x > 0.0f) {
                    spot.x += 0.75f * unk628;
                } else {
                    spot.x -= 0.75f * unk628;
                }
                float side = 1.0f;
                if (side * unk62C > 0.0f) {
                    spot.z += 0.5f * max;
                } else {
                    spot.z += 0.5f * min;
                }
                d = spot - pos;
                d.y = 0.0f;
                unk424 = unk144;
                if (fn_80051E04(d) > unk620 * fn_800BF968(0, false, unk150)) {
                    unk430 = spot;
                } else {
                    fn_copy(&unk430, o->unk6C->unk10.unk20);
                    unk430 += pos;
                }
                fn_802A2F48();
                bool done = false;
                unk634 += dt;
                if (unk634 > 2.0f * fn_800BF968(0, false, unk150)) {
                    Struct_80007C74 at = o->unk6C->unk10.unk20;
                    d = goal - pos;
                    fn_80051B94(&d);
                    if (fn_dot(at, d) > unk3A0.unk30) {
                        fn_802A0C00(2);
                        done = true;
                    } else {
                        d = carrierPos - pos;
                        fn_80051B94(&d);
                        if (fn_dot(at, d) > 0.707f) {
                            fn_802A19BC();
                            done = true;
                        }
                    }
                }
                if (!done) {
                    Struct_80021F3C* keeper = game->fn_goal(unk3A0.unk8 ^ 1);
                    if (keeper != 0) {
                        Struct_80007C74 keeperPos = keeper->unk6C->unk10.unk30;
                        d = goal - keeperPos;
                        float keeperFar = fn_80051E04(d);
                        d = goal - pos;
                        if (fn_80051E04(d) < keeperFar) {
                            fn_802A0C00(2);
                            return;
                        }
                        d = keeperPos - pos;
                        Struct_80007C74 way = goal - pos;
                        fn_80051B94(&way);
                        Struct_80007C74 up(0.0f, 1.0f, 0.0f);
                        Struct_80007C74 right = fn_cross(way, up);
                        if (fabsf(fn_dot(right, d)) > 0.6f) {
                            fn_copy(&d, o->unk6C->unk10.unk20);
                            if (fn_dot(d, way) > 0.707f) {
                                fn_802A0C00(2);
                            }
                        }
                    }
                }
            }
        } else {
            unk634 = 0.0f;
            Struct_80007C74 d = carrierPos - goal;
            if (fabsf(d.x) > unk628) {
                float side = 1.0f;
                Struct_80007C74 spot(goal.x, goal.y, goal.z);
                spot.x += d.x * 0.5f;
                if (side * (-1.0f * carrierPart->unk62C) > 0.0f) {
                    spot.z += 0.5f * max;
                } else {
                    spot.z += 0.5f * min;
                }
                d = spot - pos;
                d.y = 0.0f;
                unk424 = unk144;
                if (fn_80051E04(d) > unk620 * fn_800BF968(0, false, unk150)) {
                    unk430 = spot;
                } else {
                    fn_copy(&unk430, o->unk6C->unk10.unk20);
                    unk430 += pos;
                }
                fn_802A2F48();
            } else {
                Struct_80007C74 spot(goal.x, goal.y, goal.z);
                if (d.x > 0.0f) {
                    spot.x += 0.75f * unk628;
                } else {
                    spot.x -= 0.75f * unk628;
                }
                float side = 1.0f;
                if (side * (-1.0f * carrierPart->unk62C) > 0.0f) {
                    spot.z += 0.5f * max;
                } else {
                    spot.z += 0.5f * min;
                }
                d = spot - pos;
                d.y = 0.0f;
                unk424 = unk144;
                if (fn_80051E04(d) > unk620 * fn_800BF968(0, false, unk150)) {
                    unk430 = spot;
                } else {
                    fn_copy(&unk430, o->unk6C->unk10.unk20);
                    unk430 += pos;
                }
                fn_802A2F48();
            }
        }
    } else {
        unk424 = unk144;
        Struct_80007C74 ballPos = ball->unk6C->unk10.unk30;
        Struct_80007C74 d = carrierPos - ballPos;
        d.y = 0.0f;
        float carrierFar = fn_80051E04(d);
        d = pos - ballPos;
        d.y = 0.0f;
        float far = fn_80051E04(d);
        if (far < carrierFar) {
            unk430 = ballPos;
            if (far > 0.000001f) {
                d *= 1.0f / far;
                d *= 0.75f * unk3A0.unk10;
                unk430 += d;
            }
            unk638 += dt * fn_800BF968(0, false, unk150);
            if (unk638 > 0.5f) {
                unk638 = 0.0f;
                fn_802A1A90();
            }
        } else {
            bool middle = false;
            if (goal.x > pos.x) {
                if (ballPos.x < 2.0f + pos.x) {
                    unk430 = pos;
                    unk430.x = 2.0f + ballPos.x;
                } else {
                    middle = true;
                }
            } else if (ballPos.x > pos.x - 2.0f) {
                unk430 = pos;
                unk430.x = ballPos.x - 2.0f;
            } else {
                middle = true;
            }
            if (middle) {
                d = ballPos + goal;
                d *= 0.5f;
                unk430 = d;
            }
        }
        fn_802A2F48();
    }
}

// 0x802A4820
void Struct_802A07D8::fn_802A4820(Struct_80021F3C* carrier, Struct_802A07D8* carrierPart, float dt) {
    fn_802A3978(carrier, carrierPart, dt);
}

// 0x802A4840
// Lets go of the ball
void Struct_802A07D8::fn_802A4840() {
    Struct_80021F3C* ball = fn_ball();
    if (ball != 0 && ball->fn_vt44() == 0x89u) {
        static_cast<Struct_8029A7D0*>(ball->unk34)->fn_8029EC74(fn_object(), false);
        fn_letGo();
    }
}

// 0x802A48DC
// Picks the movement animation from how fast it's going
void Struct_802A07D8::fn_802A48DC(Struct_800331EC* mover, Struct_8001DA18* e) {
    if (unk470[8].unk10 > 0.0f) {
        if (fn_phaseOf(unk470[8]) < 0.975) {
            unk470[8].unkC = 1.0f;
            return;
        }
    } else if (unk470[5].unk10 > 0.0f) {
        if (fn_phaseOf(unk470[5]) < 0.975) {
            unk470[5].unkC = 1.0f;
            return;
        }
    } else if (unk470[6].unk10 > 0.0f) {
        if (fn_phaseOf(unk470[6]) < 0.975) {
            unk470[6].unkC = 1.0f;
            return;
        }
    } else if (unk470[7].unk10 > 0.0f) {
        if (fn_phaseOf(unk470[7]) < 0.975) {
            unk470[7].unkC = 1.0f;
            return;
        }
    } else if (unk470[4].unk10 > 0.0f) {
        if (fn_phaseOf(unk470[4]) < 0.975) {
            unk470[4].unkC = 1.0f;
            return;
        }
    }
    float run = 1.0f;
    float walk = 0.1f;
    if (unk470[2].unkC > 0.0f) {
        run -= 0.1f;
    } else if (unk470[2].unkC > 0.0f) {
        walk -= 0.05f;
    }
    Struct_80007C74 velocity = *mover->fn_vtFC();
    float speed = fn_80051E04(velocity);
    if (speed > run) {
        unk470[2].unkC = 1.0f;
    } else if (speed > walk) {
        unk470[1].unkC = 1.0f;
    } else {
        unk470[0].unkC = 1.0f;
    }
}

// 0x802A4BC8
// Moves it and picks up, carries and catches the ball
void Struct_802A07D8::fn_802A4BC8(float dt) {
    // NON-MATCHING: first draft
    if (unk470[4].unk10 > 0.0f) {
        if (fn_phaseOf(unk470[4]) < 0.975) {
            unk420 = 0.0f;
            return;
        }
    }
    Struct_80021F3C* o = fn_object();
    bool hasBall = false;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    Struct_80007C74 pos = o->unk6C->unk10.unk30;
    Struct_80007C74 head = pos;
    head.y += 0.05f + unk3A0.unkC;
    Struct_80021F3C* ball = fn_ball();
    if (ball == 0) {
        return;
    }
    if (ball->fn_vt44() != 0x89u) {
        return;
    }
    Struct_8029A7D0* game = static_cast<Struct_8029A7D0*>(ball->unk34);
    if (game->fn_8029E164(&pos, unk3A0.unkC) && game->fn_8029EEC0(o)) {
        game->fn_8029DF30(&pos, unk420);
    }
    float speed = unk424;
    if (game->fn_8029F0D8(o)) {
        speed = 0.0f;
        fn_copy(&unk430, ball->unk6C->unk10.unk30);
        Struct_80007C74 d = unk430 - pos;
        d.y = 0.0f;
        float len = fn_80051E04(d);
        if (len < 2.0f) {
            unk420 = 0.0f;
            if (len > 0.000001f) {
                d *= 1.0f / len;
                Struct_80007C74 up(0.0f, 1.0f, 0.0f);
                Struct_80007C74 right;
                fn_80051CE0(&right, up, d);
                Struct_80104D88_Matrix m = fn_matrix(o);
                fn_80051B94(&right);
                fn_setRow(&m.unk0.unk0, right);
                fn_80051B94(&up);
                fn_setRow(&m.unk0.unk10, up);
                fn_80051B94(&d);
                fn_setRow(&m.unk0.unk20, d);
                m.unk0.unkC &= ~0x20000;
                RwFrameTransform(o->unk6C, &m.unk0, 0);
            }
        } else {
            if (unk148 >= 0) {
                unk430 -= pos;
            }
            mover->fn_vt8C(&unk430);
            mover->fn_vt54(2);
            unk420 *= 0.75f;
        }
    }
    if (unk3A0.unk20 > 0.0f || game->unk197) {
        game->fn_8029EC74(o, false);
        unk3A0.unk20 -= dt;
        if (game->fn_8029EF48() != 0) {
            unk3A0.unk20 = -1.0f;
        }
    } else if ((game->fn_8029EE50(o) || !game->fn_8029EF84()) && game->fn_8029E164(&pos, unk3A0.unk10)
               && !game->unk196) {
        Struct_80007C74 ballPos = ball->unk6C->unk10.unk30;
        Struct_80031DC8_Matrix m = o->unk6C->unk10;
        Struct_80007C74 d = ballPos - pos;
        d.y = 0.0f;
        float len = fn_80051E04(d);
        if (len > 0.000001f) {
            d *= 1.0f / len;
            Struct_80007C74 at = m.unk20;
            fn_80051B94(&at);
            if (fn_dot(d, at) > unk3A0.unk14 || game->fn_8029EE50(o)) {
                if (game->fn_8029EE50(o)) {
                    hasBall = true;
                    Struct_80007C74 way = unk430;
                    if (unk148 < 0) {
                        way -= pos;
                        way.y = 0.0f;
                    }
                    Struct_80104D88_Matrix turned = fn_matrix(o);
                    turned.unk0.unk30.x = 0.0f;
                    turned.unk0.unk30.y = 0.0f;
                    turned.unk0.unk30.z = 0.0f;
                    fn_80094840(&turned.unk0);
                    fn_802A6AC4(&turned.unk0, &way);
                    way.y = 0.0f;
                    if (fabsf(way.z) <= 0.000001f) {
                        way.z = 0.000002f;
                    }
                    fn_80051B94(&way);
                    float angle = atan2(way.x, way.z);
                    float most = dt * (0.017453292f * mover->fn_vtB4());
                    float turn = dt * (unk144 / unk3A0.unk10);
                    if (turn < most) {
                        most = turn;
                    }
                    if (angle > most) {
                        angle = most;
                    } else if (angle < -most) {
                        angle = -most;
                    }
                    turned = fn_matrix(o);
                    fn_802A69F4(&turned.unk0, angle);
                    Struct_80007C74 up(0.0f, 1.0f, 0.0f);
                    Struct_80007C74 face = turned.unk0.unk20;
                    face.y = 0.0f;
                    fn_80051B94(&face);
                    Struct_80007C74 right;
                    fn_80051CE0(&right, up, face);
                    fn_80051B94(&right);
                    fn_setRow(&turned.unk0.unk0, right);
                    fn_80051B94(&up);
                    fn_setRow(&turned.unk0.unk10, up);
                    fn_80051B94(&face);
                    fn_setRow(&turned.unk0.unk20, face);
                    turned.unk0.unkC &= ~0x20000;
                    RwFrameTransform(o->unk6C, &turned.unk0, 0);
                }
                d = at * unk3A0.unk10;
                d += pos;
                d -= ballPos;
                d.y = 0.0f;
                if (!game->fn_8029EF84()) {
                    fn_clear(&game->unk204);
                    fn_clear(&game->unk210);
                    fn_clear(&game->unk21C);
                    if (unk148 < 0 && game->fn_8029F0D8(o)) {
                        Struct_80007C74 here = o->unk6C->unk10.unk30;
                        Struct_80007C74 goal;
                        game->fn_8029F11C(unk3A0.unk8, (RwV3d*)&goal);
                        Struct_80007C74 toGoal = goal - here;
                        if (fn_80051E04(toGoal) < unk628) {
                            fn_802A0C00(2);
                        }
                    }
                }
                if (!hasBall) {
                    Struct_80007C74 forward = o->unk6C->unk10.unk20;
                    forward *= unk420 * dt;
                    d += forward;
                    game->fn_8029E108(&d);
                }
                speed *= unk3A0.unk18;
                game->fn_8029EC74(o, true);
            } else {
                game->fn_8029EC74(o, false);
            }
        } else {
            game->fn_8029EC74(o, false);
        }
    } else {
        game->fn_8029EC74(o, false);
    }
    if (speed > 0.000001f) {
        if (!hasBall) {
            mover->fn_vt8C(&unk430);
            mover->fn_vt54(2);
        }
        if (unk420 < speed) {
            unk420 += dt * mover->fn_vt9C();
        } else {
            unk420 -= dt * mover->fn_vtA4();
        }
    } else if (unk420 > 0.000001f) {
        unk420 -= dt * mover->fn_vtA4();
        if (unk420 < 0.000001f) {
            unk420 = 0.0f;
        }
    }
    Struct_80007C74 step = o->unk6C->unk10.unk20;
    fn_80051B94(&step);
    step *= unk420 * dt;
    step.y = 0.0f;
    Struct_80007C74 to = head + step;
    if (hasBall) {
        Struct_80007C74 reach = o->unk6C->unk10.unk20;
        fn_80051B94(&reach);
        reach *= unk3A0.unk10;
        Struct_80007C74 ballPos = ball->unk6C->unk10.unk30;
        to = ballPos - reach;
        to.y = head.y;
        to += step;
    }
    Struct_80007C74 here = o->unk6C->unk10.unk30;
    for (int i = 0; i < 2; i++) {
        Struct_80026CAC h = game->unk16C[i];
        Struct_80021F3C* keeper = fn_getObject(h);
        if (keeper != 0) {
            Struct_80007C74 d = here - Struct_80007C74(keeper->unk6C->unk10.unk30);
            d.y = 0.0f;
            float len = fn_80051E04(d);
            if (len > 0.000001f) {
                float r = 0.25f + unk3A0.unkC;
                if (len < r) {
                    d *= 1.0f / len;
                    d *= r - len;
                    to += d;
                }
            }
        }
    }
    Struct_800146B8* space = o->unk50->unk58;
    Struct_8000A870 hit;
    if (space != 0 && space->fn_80015144(unk3A0.unkC, &head, &to, &hit, 6,
                                          (unsigned int)fn_object()->unk60[0])) {
        hit.unk18 *= 0.9f;
        float t = hit.unk18;
        to = head * (1.0f - t) + to * t;
        to += hit.unk0 * 0.01f;
    }
    if (hasBall) {
        fn_copy(&step, o->unk6C->unk10.unk20);
        fn_80051B94(&step);
        step *= unk3A0.unk10;
        step += to;
        Struct_80007C74 carry = step - Struct_80007C74(ball->unk6C->unk10.unk30);
        game->fn_8029E108(&carry);
    }
    to -= head;
    mover->fn_vt118(&to, true);
}

// The player of a script thread's object (0 if it isn't one)
inline Struct_802A07D8* fn_thisPlayer(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x8Au) {
        return 0;
    }
    return static_cast<Struct_802A07D8*>(o->unk34);
}

// 0x802A5C00
// SeaHorseStampePlayer_SetScriptedState(on): lets the script move the player
static int fn_802A5C00(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_802A07D8* part = fn_thisPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (on) {
        part->fn_802A0C00(1);
    } else {
        part->fn_802A0C00(0);
    }
    return GM_OK;
}

// 0x802A5E74
// SeaHorseStampePlayer_SetTeam(team)
static int fn_802A5E74(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(team, 0);
    Struct_802A07D8* part = fn_thisPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    Struct_80021F3C* ball = part->fn_ball();
    if (ball != 0 && ball->fn_vt44() == 0x89u) {
        static_cast<Struct_8029A7D0*>(ball->unk34)->fn_8029F000(part->fn_object(), team);
        part->unk3A0.unk8 = team;
    }
    return GM_OK;
}

// 0x802A5FB0
// SeaHorseStampePlayer_GetTeam()
static int fn_802A5FB0(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_802A07D8* part = fn_thisPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    Struct_80021F3C* ball = part->fn_ball();
    if (ball != 0) {
        if (ball->fn_vt44() == 0x89u) {
            a_thread->PushInt(static_cast<Struct_8029A7D0*>(ball->unk34)->fn_8029F064(part->fn_object()));
        } else {
            a_thread->PushInt(-1);
        }
    } else {
        a_thread->PushInt(-1);
    }
    return GM_OK;
}

// 0x802A6154
// SeaHorseStampePlayer_SetTeamColours()
static int fn_802A6154(gmThread* a_thread) {
    Struct_802A07D8* part = fn_thisPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    float team = part->unk3A0.unk8;
    Struct_80042090* model = part->fn_object()->unk38;
    fn_800AC244(model->fn_vt58(), "mx8_0045_seahorse_map128", team);
    model = part->fn_object()->unk38;
    fn_800AC244(model->fn_vt58(), "mx8_0045_seahorse_body", team);
    return GM_OK;
}

// 0x802A6268
// SeaHorseStampePlayer_SetStartPos(name): where it starts from (where the object name is, or where
// it is now)
static int fn_802A6268(gmThread* a_thread) {
    Struct_802A07D8* part = fn_thisPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_STRING_PARAM(name, 0, 0);
    if (name != 0) {
        Struct_80021F3C* o = part->fn_object()->unk50->fn_8005E4E0(name);
        if (o != 0) {
            part->unk3A0.unk40 = fn_matrix(o);
        } else {
            return GM_EXCEPTION;
        }
    } else {
        part->unk3A0.unk40 = fn_matrix(part->fn_object());
    }
    return GM_OK;
}

// 0x802A6474
// SeaHorseStampePlayer_RegisterWithBall()
static int fn_802A6474(gmThread* a_thread) {
    Struct_802A07D8* part = fn_thisPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    Struct_80021F3C* ball = part->fn_object()->unk50->fn_8005E4E0(part->unk3A0.unk0);
    if (ball != 0) {
        part->unk3A0.unk4 = ball;
        if (ball->fn_vt44() == 0x89u) {
            static_cast<Struct_8029A7D0*>(ball->unk34)->fn_8029B41C(part->fn_object(), part->unk3A0.unk8);
        }
    }
    return GM_OK;
}

// 0x802A6558
// SeaHorseStampePlayer_GetSpeed()
static int fn_802A6558(gmThread* a_thread) {
    Struct_802A07D8* part = fn_thisPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(part->unk420);
    return GM_OK;
}

// 0x802A6624
// SeaHorseStampePlayer_GetTopSpeed()
static int fn_802A6624(gmThread* a_thread) {
    Struct_802A07D8* part = fn_thisPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(part->unk144);
    return GM_OK;
}

// 0x802A66F0
// SeaHorseStampePlayer_GetAnimPlaying(): 0 idle, 1 walking, 2 running, 3 bumping, 4 the others
static int fn_802A66F0(gmThread* a_thread) {
    Struct_802A07D8* part = fn_thisPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    int anim = -1;
    if (part->unk470[4].unk10 > 0.0f) {
        anim = 3;
    } else if (part->unk470[2].unk10 > 0.0f) {
        anim = 2;
    } else if (part->unk470[1].unk10 > 0.0f) {
        anim = 1;
    } else if (part->unk470[0].unk10 > 0.0f) {
        anim = 0;
    } else if (part->unk470[5].unk10 > 0.0f || part->unk470[6].unk10 > 0.0f
               || part->unk470[7].unk10 > 0.0f || part->unk470[8].unk10 > 0.0f) {
        anim = 4;
    }
    a_thread->PushInt(anim);
    return GM_OK;
}

// 0x802A6844
// SeaHorseStampePlayer_PlayVictoryAnim(name)
static int fn_802A6844(gmThread* a_thread) {
    Struct_802A07D8* part = fn_thisPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(name, 0);
    Struct_8001C9D4* anim = 0;
    for (int i = 5; i < 9; i++) {
        if (strcmp(part->unk470[i].unk28.unk0, name) == 0) {
            anim = &part->unk470[i];
        }
    }
    if (anim != 0) {
        Struct_8001DA18* e = part->fn_object()->unk30;
        if (e != 0) {
            part->unk68.fn_8001CE00(e);
            part->unk68.fn_8001D09C(0.01f);
            anim->unkC = 1.0f;
            part->unk68.fn_8001CE54();
        }
    } else {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x802A697C
// Registers the players' script functions
void fn_802A697C(gmMachine* m) {
    m->RegisterTypeLibrary(lbl_804E6800, lbl_803A1AD8, 10);
}

// 0x802A69F4
// Turns a matrix about its up axis
void fn_802A69F4(RwMatrix* m, float angle) {
    // NON-MATCHING: first draft
    float s = sin(angle);
    float c = cos(angle);
    float right = m->unk0.x;
    m->unk0.x = right * c + m->unk20.x * -s;
    m->unk20.x = right * s + m->unk20.x * c;
    right = m->unk0.y;
    m->unk0.y = right * c + m->unk20.y * -s;
    m->unk20.y = right * s + m->unk20.y * c;
    right = m->unk0.z;
    m->unk0.z = right * c + m->unk20.z * -s;
    m->unk20.z = right * s + m->unk20.z * c;
}

// 0x802A6AC4
// Takes a point from a matrix's space into the world's
void fn_802A6AC4(const RwMatrix* m, Struct_80007C74* p) {
    float x = m->unk30.x + (p->x * m->unk0.x + p->y * m->unk10.x + p->z * m->unk20.x);
    float y = m->unk30.y + (p->x * m->unk0.y + p->y * m->unk10.y + p->z * m->unk20.y);
    float z = m->unk30.z + (p->x * m->unk0.z + p->y * m->unk10.z + p->z * m->unk20.z);
    p->x = x;
    p->y = y;
    p->z = z;
}

// 0x802A6B40
// Its animations
Struct_8001C9D4* Struct_802A07D8::fn_vt54(int* count) {
    *count = 9;
    return unk470;
}

// The players' script functions
gmFunctionEntry lbl_803A1AD8[10] = {
    {"SeaHorseStampePlayer_SetScriptedState", fn_802A5C00},
    {"SeaHorseStampePlayer_SetTeam", fn_802A5E74},
    {"SeaHorseStampePlayer_GetTeam", fn_802A5FB0},
    {"SeaHorseStampePlayer_SetTeamColours", fn_802A6154},
    {"SeaHorseStampePlayer_SetStartPos", fn_802A6268},
    {"SeaHorseStampePlayer_RegisterWithBall", fn_802A6474},
    {"SeaHorseStampePlayer_GetSpeed", fn_802A6558},
    {"SeaHorseStampePlayer_GetTopSpeed", fn_802A6624},
    {"SeaHorseStampePlayer_GetAnimPlaying", fn_802A66F0},
    {"SeaHorseStampePlayer_PlayVictoryAnim", fn_802A6844},
};
