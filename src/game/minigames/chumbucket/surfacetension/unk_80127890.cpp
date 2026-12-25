// Surface Tension: The manager's part, which keeps the bubbles the players pop (the ones worth
// points, the bad ones, and bubbles bursting from an explosion), spawns them from the data's names,
// moves them, finds the nearest to a point, tells the scripts when one is hit or expires, and runs
// the tornado that stuns the players. It also has the scripts' functions that add bubbles, start
// the tornado, freeze the players and clear the bubbles. The file name and the names in it are made
// up.
// NON-MATCHING: 9 functions
#include "game/minigames/chumbucket/surfacetension/unk_80127890.h"
#include "game/minigames/chumbucket/surfacetension/unk_8012F5DC.h"
#include "engine/objects/parts/unk_800402B0.h"
#include "engine/objects/parts/unk_8003CA18.h"
#include "engine/objects/unk_80027BDC.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/world/unk_8006E550.h"
#include "engine/math/unk_80093884.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_8001EBCC.h"
#include "gmCallScript.h"
#include "gmVector3Lib.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <new>
#include <math.h>

extern "C" {
RwMatrix* RwFrameGetLTM(RwFrame* frame);
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrix* m, int combine);
RwMatrix* RwMatrixOptimize(RwMatrix* m, const void* tolerance);
}

// unk_80007BC8.cpp (its header doesn't declare it)
bool fn_800083E4(float radius, const Struct_800059D4* p, const Struct_80007C78* box);

inline Struct_80007C74::Struct_80007C74() {}

// A vector's length, and making its length 1 (gives the length it had). They're the ones of
// unk_8004FA34.h (local copies until its fn_80051B94 gives the length back)
inline float fn_80051E04(const Struct_80007C74& v) {
    // NON-MATCHING: first draft
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}
inline float fn_80051B94(Struct_80007C74* v) {
    // NON-MATCHING: first draft
    float len = fn_80051E04(*v);
    if (len == 0.0f) {
        v->x = v->y = v->z = 0.0f;
    } else {
        float s = 1.0f / len;
        v->x *= s;
        v->y *= s;
        v->z *= s;
    }
    return len;
}

// The manager's part of an object of type 0x2F
static inline Struct_80127890* fn_managerPart(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x2Fu) {
        return 0;
    }
    return static_cast<Struct_80127890*>(o->unk34);
}

// The scripts' handle to the script an object has
static inline gmUserObject* fn_scriptUser(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->fn_80022D64());
    return script->fn_8004724C();
}

// v made a length of 1 (0 if it has none)
static inline Struct_80007C74 fn_normalized(const Struct_80007C74& v) {
    // NON-MATCHING: first draft
    float len = fn_80051E04(v);
    if (len == 0.0f) {
        return Struct_80007C74(0.0f, 0.0f, 0.0f);
    }
    float s = 1.0f / len;
    return Struct_80007C74(v.x * s, v.y * s, v.z * s);
}

// 0x8012F4B8
// Turns v by the rows of m
inline void fn_8012F4B8(const RwMatrix* m, Struct_80007C74* v) {
    float x = v->x * m->unk0.x + v->y * m->unk10.x + v->z * m->unk20.x;
    float y = v->x * m->unk0.y + v->y * m->unk10.y + v->z * m->unk20.y;
    float z = v->x * m->unk0.z + v->y * m->unk10.z + v->z * m->unk20.z;
    v->x = x;
    v->y = y;
    v->z = z;
}

// 0x8012F51C
// Makes m a turn by angle about the y axis
inline void fn_8012F51C(RwMatrix* m, float angle) {
    m->unk0.x = 1.0f;
    m->unk10.x = 0.0f;
    m->unk20.x = 0.0f;
    m->unk30.x = 0.0f;
    m->unk0.y = 0.0f;
    m->unk10.y = 1.0f;
    m->unk20.y = 0.0f;
    m->unk30.y = 0.0f;
    m->unk0.z = 0.0f;
    m->unk10.z = 0.0f;
    m->unk20.z = 1.0f;
    m->unk30.z = 0.0f;
    m->unkC = 0;
    m->unk1C = 0;
    m->unk2C = 0;
    m->unk3C = 0;
    float s = (float)sin(angle);
    float c = (float)cos(angle);
    m->unk0.x = c;
    m->unk20.z = c;
    m->unk20.x = s;
    m->unk0.z = -s;
}

// The object h is a handle to (0 if that's been freed)
static inline Struct_80021F3C* fn_handleObject(const Struct_80026CAC& h) {
    // NON-MATCHING: first draft
    Struct_80026ADC& slot = lbl_803ABC94.unk0[h.unk0s.unk2];
    if (slot.unk4 == h.unk0s.unk0) {
        return slot.unk0;
    }
    return 0;
}

// The i'th bubble of a list
static inline Struct_80127890_Bubble*
fn_bubble(const Struct_80009A94<Struct_80127890_Bubble*>& list, unsigned int i) {
    // NON-MATCHING: first draft
    return list.unk0[i];
}

// Puts a matrix at a place
static inline void fn_setPosition(RwMatrix* m, const Struct_80007C74& p) {
    // NON-MATCHING: first draft
    m->unk30.x = p.x;
    m->unk30.y = p.y;
    m->unk30.z = p.z;
}

// Makes a matrix's rows longer, each by its own amount
static inline void fn_scaleRows(RwMatrix* m, float x, float y, float z) {
    // NON-MATCHING: first draft
    m->unk0.x *= x;
    m->unk0.y *= x;
    m->unk0.z *= x;
    m->unk10.x *= y;
    m->unk10.y *= y;
    m->unk10.z *= y;
    m->unk20.x *= z;
    m->unk20.y *= z;
    m->unk20.z *= z;
}

// Gives a bubble's movement part a velocity (at once)
static inline void fn_setVelocity(Struct_8003D0B4* mover, const Struct_80007C74& v) {
    // NON-MATCHING: first draft
    mover->fn_vt90(0.0f, &v);
}

// Gives it a push (an acceleration)
static inline void fn_setPush(Struct_8003D0B4* mover, const Struct_80007C74& v) {
    // NON-MATCHING: first draft
    mover->fn_vt98(&v);
}

// The player's part of an object
static inline Struct_8012F5DC* fn_playerPart(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    return static_cast<Struct_8012F5DC*>(o->unk34);
}

// The manager's part: no players, no bubbles and no tornado
inline Struct_80127890::Struct_80127890() : Struct_8002CE84(0, 4, 0) {
    // NON-MATCHING: first draft
    unk28 = 0;
    unk124 = 0;
    unk128 = Struct_80026CAC();
    unk17C = 0.0f;
}

// 0x80127890
Struct_80127890::~Struct_80127890() {
}

// 0x8012792C
// Makes the manager's part for o from its data
Struct_80127890* fn_8012792C(Struct_80021F3C* o, Struct_8012792C_Data* data) {
    Struct_80127890* p = (Struct_80127890*)fn_800959F4(sizeof(Struct_80127890), 0);
    new (p) Struct_80127890;
    p->fn_vt10(o);
    p->unk150 = data->unk64;
    p->unk154 = data->unk68;
    p->unk158 = data->unk6C;
    p->unk15C = data->unk70;
    p->unk160 = data->unk74;
    p->unk164 = data->unk78;
    for (int i = 0; i < 5; i++) {
        p->unk3C[i] = data->unk7C[i];
    }
    p->unk180 = data->unkCC;
    p->unk184 = data->unkD0;
    p->unk188 = data->unkD4;
    p->unk18C = data->unkD8;
    for (int i = 0; i < 5; i++) {
        p->unk8C[i] = data->unkDC[i];
    }
    p->unk134 = data->unk154;
    p->unk138 = data->unk158;
    p->unk168 = data->unk15C;
    p->unk16C = data->unk160;
    fn_8012F398(lbl_804E6770);
    return p;
}

// 0x80127B8C
// Lets go of a bubble: its object (if destroy), its extra part's object and the records
void Struct_80127890::fn_80127B8C(Struct_80127890_Bubble* b, bool destroy) {
    if (b != 0) {
        Struct_80021F3C* o = fn_handleObject(b->unk0);
        if (o != 0 && destroy) {
            o->fn_vt20();
        }
        if (b->unk2C != 0) {
            Struct_80021F3C* extra = fn_handleObject(b->unk2C->unk0);
            if (extra != 0) {
                extra->fn_vt20();
            }
            delete b->unk2C;
        }
        delete b;
    }
}

// 0x80127C74
// Releases it, with its bubbles
void Struct_80127890::fn_vt0C() {
    fn_8012DEF8(false);
    this->~Struct_80127890();
    fn_80095A24(this);
}

// 0x80127CC4
// Switches it on: where the tornado is to be is where the object named by the data is
bool Struct_80127890::fn_vt14() {
    unk130 = false;
    Struct_80021F3C* o = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk16C);
    if (o != 0) {
        RwMatrix* m = RwFrameGetLTM(o->unk6C);
        unk170.x = m->unk30.x;
        unk170.y = m->unk30.y;
        unk170.z = m->unk30.z;
    } else {
        unk170.z = 0.0f;
        unk170.y = 0.0f;
        unk170.x = 0.0f;
    }
    return true;
}

// 0x80127D44
// Adds a player's handle, if there's room
void Struct_80127890::fn_80127D44(const Struct_80026CAC& player) {
    if (unk28 < 4) {
        unk2C[unk28] = player;
        unk28++;
    }
}

// 0x80127D70
// The player nearest to pos that can be hit, other than the one with the handle exclude
Struct_80021F3C* Struct_80127890::fn_80127D70(const Struct_80007C74& pos,
                                              Struct_80026CAC exclude) {
    float best = 100000.0f;
    Struct_80021F3C* found = 0;
    for (int i = 0; i < 4; i++) {
        if (!(unk2C[i] == exclude)) {
            Struct_80021F3C* o = fn_handleObject(unk2C[i]);
            if (o != 0 && o->unk34 != 0 && fn_playerPart(o)->fn_80135E44()) {
                RwMatrix& m = o->unk6C->unk10;
                float dist = fn_distance(m.unk30, pos);
                if (dist < best) {
                    best = dist;
                    found = o;
                }
            }
        }
    }
    return found;
}

// 0x80127F64
// Steps it on: moves the bubbles worth points, then the bad ones and the tornado unless the
// players are frozen
void Struct_80127890::fn_vt2C(float dt) {
    fn_80127FCC(dt);
    if (!unk17C) {
        fn_801296A4(dt);
        fn_8012A4B0(dt);
    }
}

// 0x80127FCC
// Moves the bubbles worth points: they rise and sway, drift across at the top, and expire (telling
// the scripts) when they've left the box or lived long enough. While the tornado blows they're
// swirled round its target
void Struct_80127890::fn_80127FCC(float dt) {
    // NON-MATCHING: first draft
    if (unk130) {
        unk140 += dt;
        if (unk140 >= unk13C) {
            unk130 = false;
        }
    }
    for (int i = 0; i < (int)unk104.unk4; i++) {
        Struct_80127890_Bubble* b = fn_bubble(unk104, i);
        fn_8012ADA4(b);
        Struct_80021F3C* o = fn_handleObject(b->unk0);
        if (o == 0 || (unk17C && b->unk4 != 4)) {
            continue;
        }
        Struct_80007C74 pos(o->fn_matrix().unk30);
        Struct_8003D0B4* mover = static_cast<Struct_8003D0B4*>(o->unk28);
        switch (b->unk8) {
        case 0: {
            // Rising: it sways about, and its push dies away
            b->unk24 += unk15C * dt;
            float sway = unk158 * (float)cos(b->unk24);
            b->unkC += b->unk18 * dt;
            float speed = fn_80051E04(b->unkC);
            if (speed < 0.1f) {
                b->unk18.x = b->unk18.y = b->unk18.z = 0.0f;
                b->unkC.x = b->unkC.y = b->unkC.z = 0.0f;
            }
            fn_setVelocity(mover, b->unkC + Struct_80007C74(sway, unk3C[b->unk4].unk8, 0.0f));
            if (unk130 && pos.y > unk3C[b->unk4].unkC) {
                // The tornado's blowing: it's caught in it, and pushed round the target and a
                // little towards it
                b->unk8 = 2;
                fn_setVelocity(mover, Struct_80007C74(0.0f, 0.0f, 0.0f));
                Struct_80007C74 swirl(unk144.x - pos.x, 0.0f, unk144.z - pos.z);
                Struct_80007C74 way(swirl);
                swirl = Struct_80007C74(way.z, 0.0f, -way.x);
                fn_80051B94(&swirl);
                swirl *= 0.9f * unk134;
                swirl += way;
                fn_80051B94(&swirl);
                swirl *= unk138;
                mover->fn_vt98(&swirl);
            }
            if (unk3C[b->unk4].unk8 * dt + pos.y >= unk154) {
                // It's reached the top: it sets off across the middle, turned a little to either
                // side
                b->unk24 = 0.0f;
                fn_setPush(mover, Struct_80007C74(0.0f, 0.0f, 0.0f));
                if (b->unk4 == 3) {
                    b->unkC.x = b->unkC.y = b->unkC.z = 0.0f;
                } else {
                    b->unkC = unk170 - pos;
                    b->unkC.y = 0.0f;
                    fn_80051B94(&b->unkC);
                    b->unkC *= unk160;
                    float spread = 0.7853982f;
                    RwMatrix turn;
                    turn.unkC = 0;
                    fn_8012F51C(&turn, fn_randRange(-spread, spread));
                    fn_8012F4B8(&turn, &b->unkC);
                }
                pos.y = unk154;
                Struct_80031DC8_Matrix m = o->fn_matrix();
                pos = m.unk30;
                m.unkC &= 0xFFFDFFFF;
                RwFrameTransform(o->unk6C, &m, 0);
                b->unk8 = 1;
            }
            break;
        }
        case 1: {
            // Up at the top: it bobs about, until it's out of the box or its time's up
            bool done = false;
            if (b->unk4 == 3) {
                b->unk24 += dt;
                float sway = unk158 * (float)cos(unk15C * b->unk24);
                fn_setVelocity(mover, Struct_80007C74(sway, 0.0f, 0.0f));
                if (b->unk24 > unk164) {
                    done = true;
                }
            } else {
                b->unk24 += unk184 * dt;
                if (fn_8012DCE8(pos)) {
                    done = true;
                }
                float bob = unk180 * (float)cos(b->unk24);
                if (pos.y > unk154 + unk180) {
                    b->unkC.y = 2.0f * (unk154 - pos.y);
                } else if (pos.y < unk154 - unk180) {
                    b->unkC.y = 2.0f * (unk154 - pos.y);
                } else {
                    b->unkC.y *= 0.7f;
                }
                fn_setVelocity(mover, b->unkC + Struct_80007C74(0.0f, bob, 0.0f));
            }
            if (done) {
                unk104.fn_removeAt(i);
                Struct_8004729C* script =
                    static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
                if (script != 0) {
                    if (gmCallScript::BeginObject("OnPointBubbleExpire", &script->unk18,
                                                  script->fn_8004724C(), true)) {
                        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                        gmCallScript::AddParamUser(fn_scriptUser(o));
                        gmCallScript::AddParamInt(b->unk4);
                        gmCallScript::End();
                    }
                }
                fn_80127B8C(b, false);
                i--;
            } else if (unk130) {
                b->unk8 = 2;
                fn_setVelocity(mover, Struct_80007C74(0.0f, 0.0f, 0.0f));
                Struct_80007C74 swirl(unk144.x - pos.x, 0.0f, unk144.z - pos.z);
                Struct_80007C74 way(swirl);
                swirl = Struct_80007C74(way.z, 0.0f, -way.x);
                fn_80051B94(&swirl);
                swirl *= 0.9f * unk134;
                swirl += way;
                fn_80051B94(&swirl);
                swirl *= unk138;
                mover->fn_vt98(&swirl);
            }
            break;
        }
        case 2:
            // Being blown: it's let go when the tornado stops, and goes round once it's near
            if (!unk130) {
                fn_setPush(mover, Struct_80007C74(0.0f, 0.0f, 0.0f));
                b->unk8 = 0;
                b->unkC.x = b->unkC.y = b->unkC.z = 0.0f;
            } else {
                Struct_80007C74 d = unk144 - pos;
                d.y = 0.0f;
                float dist = fn_80051E04(d);
                if (dist <= unk134) {
                    b->unkC = *mover->fn_vt8C();
                    b->unk8 = 3;
                }
            }
            break;
        case 3:
            // Going round: pulled in with a force that follows how fast it goes
            if (!unk130) {
                fn_setPush(mover, Struct_80007C74(0.0f, 0.0f, 0.0f));
                b->unk8 = 0;
                b->unkC.x = b->unkC.y = b->unkC.z = 0.0f;
            } else {
                Struct_80007C74 d = unk144 - pos;
                d.y = 0.0f;
                float inv = 1.0f / unk134;
                float force = sqrtf(Struct_80007C74(b->unkC.x * b->unkC.x * inv,
                                                    b->unkC.y * b->unkC.y * inv,
                                                    b->unkC.z * b->unkC.z * inv)
                                        .fn_lengthSq());
                fn_80051B94(&d);
                d *= force;
                mover->fn_vt98(&d);
            }
            break;
        }
    }
}

// The compiler gave up on inlining the bigger helpers here (the script calls, the vector lengths):
// that's what its limit does once a function gets too big, but ours isn't big enough yet
// 0x801296A4
// Moves the bad bubbles: each is grown up to its height, then drifts across until it leaves the
// box, and traps or zaps a player that gets near it. A mine chases the nearest player instead, and
// explodes when it reaches one or its time's up
void Struct_80127890::fn_801296A4(float dt) {
    // NON-MATCHING: first draft
    for (int i = 0; i < (int)unk114.unk4; i++) {
        Struct_80127890_Bubble* b = fn_bubble(unk114, i);
        fn_8012ADA4(b);
        Struct_80021F3C* const o = fn_handleObject(b->unk0);
        if (o == 0) {
            continue;
        }
        Struct_80007C74 pos(o->fn_matrix().unk30);
        Struct_8003D0B4* mover = static_cast<Struct_8003D0B4*>(o->unk28);
        switch (b->unk8) {
        case 4: {
            // Coming in: it moves to its height, then sets off for the middle, turned a little to
            // either side
            b->unk24 += dt;
            float ease = (float)cos(1.5707964f * (b->unk24 / unk18C));
            float rise = (unk154 - unk188) * ease;
            pos.y = unk188 + rise;
            Struct_80031DC8_Matrix m = o->fn_matrix();
            fn_setPosition(&m, pos);
            m.unkC &= 0xFFFDFFFF;
            RwFrameTransform(o->unk6C, &m, 0);
            if (b->unk24 >= unk18C) {
                b->unk24 = 0.0f;
                b->unk8++;
                b->unkC = unk170 - pos;
                b->unkC.y = 0.0f;
                fn_80051B94(&b->unkC);
                b->unkC *= unk8C[b->unk4].unk4;
                Struct_80031DC8_Matrix turn;
                turn.unkC = 0;
                float spread = 1.0471976f;
                fn_8012F51C(&turn, fn_randRange(-spread, spread));
                fn_8012F4B8(&turn, &b->unkC);
            }
            break;
        }
        case 5: {
            // Drifting, bobbing up and down
            b->unk24 += unk184 * dt;
            if (fn_8012DCE8(pos)) {
                unk114.fn_removeAt(i);
                Struct_8004729C* script =
                    static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
                if (script != 0) {
                    if (gmCallScript::BeginObject("OnBadBubbleExpire", &script->unk18,
                                                  script->fn_8004724C(), true)) {
                        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                        gmCallScript::AddParamUser(fn_scriptUser(o));
                        gmCallScript::End();
                    }
                }
                fn_80127B8C(b, false);
                i--;
                break;
            }
            float bob = unk180 * (float)cos(b->unk24);
            fn_setVelocity(mover, b->unkC + Struct_80007C74(0.0f, bob, 0.0f));
            // The nearest player that's near enough to set it off
            int nearest = -1;
            float best;
            if (b->unk4 == 1 || b->unk4 == 2) {
                best = unk8C[b->unk4].unk14;
            } else {
                best = unk8C[b->unk4].unk8;
            }
            for (int j = 0; j < 4; j++) {
                Struct_80021F3C* player = fn_handleObject(unk2C[j]);
                if (player != 0) {
                    Struct_80007C74 d(player->fn_matrix().unk30);
                    d -= pos;
                    d.y = 0.0f;
                    float dist = fn_80051E04(d);
                    if (dist < best) {
                        best = dist;
                        nearest = j;
                    }
                }
            }
            if (nearest < 0) {
                break;
            }
            switch (b->unk4) {
            case 0:
            case 4: {
                // It traps the player
                Struct_80021F3C* player = fn_handleObject(unk2C[nearest]);
                if (player == 0) {
                    break;
                }
                Struct_8012F5DC* part = fn_playerPart(player);
                if (part != 0) {
                    part->fn_8013773C(unk8C[b->unk4].unk10, unk8C[0].unkC);
                    unk114.fn_removeAt(i);
                    Struct_8004729C* script =
                        static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
                    if (script != 0) {
                        if (gmCallScript::BeginObject("OnTrapPlayer", &script->unk18,
                                                      script->fn_8004724C(), true)) {
                            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                            gmCallScript::AddParamUser(fn_scriptUser(o));
                            gmCallScript::AddParamUser(fn_scriptUser(player));
                            gmCallScript::AddParamInt(b->unk4 == 0 ? 1 : 0);
                            gmCallScript::End();
                        }
                    }
                    fn_80127B8C(b, false);
                    i--;
                }
                break;
            }
            case 1: {
                // It zaps the player
                Struct_80021F3C* player = fn_handleObject(unk2C[nearest]);
                if (player != 0) {
                    Struct_8012F5DC* part = fn_playerPart(player);
                    if (part != 0) {
                        part->fn_80137660(unk8C[1].unkC);
                    }
                }
                unk114.fn_removeAt(i);
                Struct_8004729C* script =
                    static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
                if (script != 0) {
                    if (gmCallScript::BeginObject("OnZapPlayer", &script->unk18,
                                                  script->fn_8004724C(), true)) {
                        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                        gmCallScript::AddParamUser(fn_scriptUser(o));
                        gmCallScript::AddParamUser(fn_scriptUser(player));
                        gmCallScript::AddParamFloat(unk8C[1].unkC);
                        gmCallScript::End();
                    }
                }
                fn_80127B8C(b, false);
                i--;
                break;
            }
            case 2:
                // It's a mine: it starts to chase the player
                b->unk24 = 0.0f;
                b->unk8 = 6;
                break;
            }
            break;
        }
        case 6: {
            // Chasing the nearest player. How far each player is (-1 if it's out of the mine's
            // reach)
            b->unk24 += dt;
            float dist[4];
            float best = 10000.0f;
            Struct_80007C74 target(0.0f, 0.0f, 0.0f);
            for (int j = 0; j < 4; j++) {
                dist[j] = -1.0f;
                Struct_80021F3C* player = fn_handleObject(unk2C[j]);
                if (player != 0) {
                    Struct_80007C74 at(player->fn_matrix().unk30);
                    Struct_80007C74 d = at - pos;
                    d.y = 0.0f;
                    float len = fn_80051E04(d);
                    if (at.y > -1.0f && len < best) {
                        best = len;
                        target = at;
                    }
                    if (b->unk4 == 2) {
                        if (len < unk8C[b->unk4].unk14) {
                            dist[j] = len;
                        }
                    } else if (len < unk8C[b->unk4].unk8) {
                        b->unk8 = 5;
                    }
                }
            }
            b->unkC = target - pos;
            b->unkC.y = 0.0f;
            best = fn_80051B94(&b->unkC);
            b->unkC *= unk8C[b->unk4].unk4;
            fn_setVelocity(mover, b->unkC);
            if (b->unk4 == 2) {
                if (b->unk24 > unk8C[b->unk4].unkC || best < 0.25f) {
                    // It explodes, and pushes the players away (harder the nearer they are)
                    for (int j = 0; j < 4; j++) {
                        if (dist[j] >= 0.0f) {
                            Struct_80021F3C* player = fn_handleObject(unk2C[j]);
                            if (player != 0) {
                                Struct_8012F5DC* part = fn_playerPart(player);
                                if (part != 0) {
                                    Struct_80007C74 push(player->fn_matrix().unk30);
                                    push -= pos;
                                    push.y = 0.0f;
                                    float len = fn_80051B94(&push);
                                    push *= (1.0f - len / unk8C[b->unk4].unk14) *
                                            unk8C[b->unk4].unk10;
                                    part->fn_80135E0C(push, true);
                                }
                            }
                        }
                    }
                    unk114.fn_removeAt(i);
                    Struct_8004729C* script =
                        static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
                    if (script != 0) {
                        if (gmCallScript::BeginObject("OnMineExplode", &script->unk18,
                                                      script->fn_8004724C(), true)) {
                            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                            gmCallScript::AddParamUser(fn_scriptUser(o));
                            gmCallScript::End();
                        }
                    }
                    fn_80127B8C(b, false);
                    i--;
                }
            } else if (b->unk24 > unk8C[b->unk4].unkC) {
                b->unk8 = 5;
            }
            break;
        }
        }
    }
}

// 0x8012A4B0
// Runs the tornado: it stuns the players it passes over (telling the scripts), and when it's got to
// the end of its path tells them it's finished and lets go of it. The second object turns to face
// the camera from where the tornado is
void Struct_80127890::fn_8012A4B0(float dt) {
    // NON-MATCHING: first draft
    if (unk124 == 0) {
        return;
    }
    fn_8012ADA4(unk124);
    unk124->unk24 += dt;
    Struct_80021F3C* tornado = fn_handleObject(unk124->unk0);
    Struct_80021F3C* face = fn_handleObject(unk128);
    if (tornado == 0 || face == 0) {
        return;
    }
    tornado->unk38->unk2C_80 = false;
    Struct_80031DC8_Matrix m = tornado->fn_matrix();
    Struct_80007C74 pos(m.unk30);
    Struct_80040560* path = static_cast<Struct_80040560*>(tornado->unk28);
    switch (unk124->unk8) {
    case 0:
        // It's just been made
        unk124->unk8++;
        break;
    case 1: {
        // Going along its path
        for (int i = 0; i < 4; i++) {
            Struct_80021F3C* player = fn_handleObject(unk2C[i]);
            if (player != 0 && player->unk2C != 0) {
                if (player->unk2C->unk14->fn_8000A5A4(&pos.x, 0, unk8C[3].unk8) &&
                    player->unk34 != 0) {
                    fn_playerPart(player)->fn_801351C4(pos, unk8C[3].unk10);
                    Struct_8004729C* script =
                        static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
                    if (script != 0) {
                        if (gmCallScript::BeginObject("OnDirtyStun", &script->unk18,
                                                      script->fn_8004724C(), true)) {
                            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                            gmCallScript::AddParamUser(fn_scriptUser(face));
                            gmCallScript::AddParamUser(fn_scriptUser(player));
                            gmCallScript::End();
                        }
                    }
                }
            }
        }
        float end = 0.0f;
        Struct_80027BDC* line = path->fn_800406E8();
        if (line != 0) {
            end = (float)(line->unk74 - 1) - 0.25;
        }
        if (path->fn_vt98() >= end) {
            Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
            if (script != 0) {
                if (gmCallScript::BeginObject("OnDirtyFinish", &script->unk18,
                                              script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                    gmCallScript::AddParamUser(fn_scriptUser(face));
                    gmCallScript::End();
                }
            }
            fn_80127B8C(unk124, true);
            unk124 = 0;
        }
        break;
    }
    }
    Struct_80007C74 target;
    Struct_80021F3C* camera = Struct_80023F8C::unk4->unk50->fn_8005E4E0("CAM_01");
    if (camera != 0) {
        target = camera->fn_matrix().unk30;
    }
    Struct_80007C74 up(0.0f, 1.0f, 0.0f);
    fn_800941A4(reinterpret_cast<Struct_80007BC8*>(&m), &pos, &target, &up);
    m.unkC &= 0xFFFDFFFF;
    RwFrameTransform(face->unk6C, &m, 0);
}

// 0x8012ADA4
// Makes the bubble's extra part (its shadow, on the ground under it) follow it
void Struct_80127890::fn_8012ADA4(Struct_80127890_Bubble* b) {
    Struct_80021F3C* o = fn_handleObject(b->unk0);
    if (o != 0 && b->unk2C != 0) {
        Struct_80021F3C* extra = fn_handleObject(b->unk2C->unk0);
        if (extra != 0) {
            Struct_80031DC8_Matrix m = o->fn_matrix();
            Struct_80007C74 pos(m.unk30);
            b->unk2C->unk4++;
            if (b->unk2C->unk4 >= 10) {
                // Every tenth step it looks for the ground again, and takes the bubble's size
                float ground = 0.0f;
                b->unk2C->unk4 = 0;
                Struct_8001ED98* collision = Struct_80023F8C::unk4->unk50->unk58;
                if (collision != 0) {
                    Struct_8000A870 hit;
                    Struct_80007C74 bottom(pos);
                    bottom.y = -100.0f;
                    if (collision->fn_80015018(&pos, &bottom, &hit, 2,
                                               (unsigned int)Struct_80023F8C::unk4->unk60[0])) {
                        ground = hit.unkC.y;
                    }
                }
                pos.y = ground;
                fn_setPosition(&m, pos);
                fn_scaleRows(&m, 2.0f * b->unk2C->unk8, 1.0f, 2.0f * b->unk2C->unk8);
                RwMatrixOptimize(&m, 0);
                m.unkC &= 0xFFFDFFFF;
                RwFrameTransform(extra->unk6C, &m, 0);
            } else {
                Struct_80031DC8_Matrix e = extra->fn_matrix();
                Struct_80007C74 at(e.unk30);
                at.x = pos.x;
                at.z = pos.z;
                fn_setPosition(&e, at);
                e.unkC &= 0xFFFDFFFF;
                RwFrameTransform(extra->unk6C, &e, 0);
            }
        } else {
            // It has no extra object yet: one's made if the bubble is above the ground
            Struct_80031DC8_Matrix m = o->fn_matrix();
            Struct_80007C74 pos(m.unk30);
            float ground = 0.0f;
            Struct_8001ED98* collision = Struct_80023F8C::unk4->unk50->unk58;
            if (collision != 0) {
                Struct_8000A870 hit;
                Struct_80007C74 bottom(pos);
                bottom.y = -100.0f;
                if (collision->fn_80015018(&pos, &bottom, &hit, 2,
                                           (unsigned int)Struct_80023F8C::unk4->unk60[0])) {
                    ground = hit.unkC.y;
                }
            }
            if (pos.y >= ground) {
                Struct_80021F3C* made = Struct_80023F8C::unk4->unk50->fn_vt48(
                    unk168, 0, Struct_80023F8C::unk4->unk60[0]->unk2C->unk8, false);
                if (made != 0) {
                    pos.y = ground;
                    fn_setPosition(&m, pos);
                    fn_scaleRows(&m, 2.0f * b->unk2C->unk8, 1.0f, 2.0f * b->unk2C->unk8);
                    RwMatrixOptimize(&m, 0);
                    m.unkC &= 0xFFFDFFFF;
                    RwFrameTransform(made->unk6C, &m, 0);
                    b->unk2C->unk0 = made->unk58;
                }
            }
        }
    }
}

// 0x8012B318
// Makes a bubble worth points where the object called name is: the data's kind is made from the
// world, put there and counted; gives the name of its object ("" if it couldn't be made)
Struct_8009A2A8 Struct_80127890::fn_8012B318(const char* name, int kind, int tag) {
    // NON-MATCHING: first draft
    Struct_8009A2A8 none("");
    if (kind < 0 || kind >= 5) {
        return none;
    }
    Struct_80021F3C* where = Struct_80023F8C::unk4->unk50->fn_8005E4E0(name);
    if (where != 0) {
        Struct_80021F3C* o =
            Struct_80023F8C::unk4->unk50->fn_vt48(
                unk3C[kind].unk0, 0, Struct_80023F8C::unk4->unk60[0]->unk2C->unk8, false);
        if (o != 0) {
            Struct_80031DC8_Matrix m = where->fn_matrix();
            fn_setPosition(&m, Struct_80007C74(m.unk30.x, -unk150, m.unk30.z));
            m.unkC &= 0xFFFDFFFF;
            RwFrameTransform(o->unk6C, &m, 0);
            Struct_80127890_Bubble* b = new Struct_80127890_Bubble;
            b->unk0 = o->unk58;
            b->unk4 = kind;
            b->unk28 = tag;
            b->unk24 = 0.0f;
            b->unk2C = new Struct_80127890_Extra(unk3C[kind].unkC);
            unk104.fn_80009A94(b);
            return Struct_8009A2A8(o->unk48);
        }
    }
    return none;
}

// 0x8012B5D4
// Makes a bad bubble at pos; gives the name of its object ("" if it couldn't be made)
Struct_8009A2A8 Struct_80127890::fn_8012B5D4(Struct_80007C74& pos, int kind) {
    Struct_8009A2A8 none("");
    if (kind < 0 || kind >= 5) {
        return none;
    }
    Struct_80021F3C* o = Struct_80023F8C::unk4->unk50->fn_vt48(
        unk8C[kind].unk0, 0, Struct_80023F8C::unk4->unk60[0]->unk2C->unk8, true);
    if (o != 0) {
        Struct_80031DC8_Matrix m = o->fn_matrix();
        m.unk30.x = pos.x;
        m.unk30.y = pos.y;
        m.unk30.z = pos.z;
        m.unkC &= 0xFFFDFFFF;
        RwFrameTransform(o->unk6C, &m, 0);
        Struct_80127890_Bubble* b = new Struct_80127890_Bubble;
        b->unk0 = o->unk58;
        b->unk4 = kind;
        b->unk28 = -1;
        b->unk8 = 4;
        b->unkC.x = 0.0f;
        b->unkC.y = 0.0f;
        b->unkC.z = 0.0f;
        b->unk24 = 0.0f;
        b->unk2C = new Struct_80127890_Extra(unk8C[kind].unk8);
        unk114.fn_80009A94(b);
        return Struct_8009A2A8(o->unk48);
    }
    return none;
}

// 0x8012B888
// Makes count bubbles of a kind at pos that burst out: each flies off along dir (or a random way
// across the ground if it has no length) at the given speed, turning at spin
void Struct_80127890::fn_8012B888(int count, Struct_80007C74& pos, int kind, int tag,
                                  Struct_80007C74* dir, float speed, float spin) {
    if (kind < 0 || kind >= 5) {
        return;
    }
    for (int i = 0; i < count; i++) {
        Struct_80021F3C* o =
            Struct_80023F8C::unk4->unk50->fn_vt48(
                unk3C[kind].unk0, 0, Struct_80023F8C::unk4->unk60[0]->unk2C->unk8, false);
        if (o != 0) {
            Struct_80031DC8_Matrix m = o->fn_matrix();
            m.unk30.x = pos.x;
            m.unk30.y = pos.y;
            m.unk30.z = pos.z;
            m.unkC &= 0xFFFDFFFF;
            RwFrameTransform(o->unk6C, &m, 0);
            Struct_80127890_Bubble* b = new Struct_80127890_Bubble;
            b->unk0 = o->unk58;
            b->unk4 = kind;
            b->unk28 = tag;
            b->unk24 = 0.0f;
            b->unk2C = new Struct_80127890_Extra(unk3C[kind].unkC);
            float rz = fn_randRange(-1.0f, 1.0f);
            float rx = fn_randRange(-1.0f, 1.0f);
            Struct_80007C74 v(rx, 0.0f, rz);
            dir->y = 0.0f;
            if (sqrtf(dir->fn_lengthSq()) > 0.000001f) {
                v = *dir;
            }
            fn_80051B94(&v);
            b->unkC.x = v.x * speed;
            b->unkC.y = v.y * speed;
            b->unkC.z = v.z * speed;
            b->unk18.x = v.x * -spin;
            b->unk18.y = v.y * -spin;
            b->unk18.z = v.z * -spin;
            unk104.fn_80009A94(b);
        }
    }
}

// 0x8012BDB8
// Pops the bubbles worth points in a cone in front of a player: the ones within range, and
// within the cone's angle (in degrees) of where the player faces, are let go of, telling the
// scripts which each was (and which trapper or dirty bubble it was); gives what they were
// worth added up, or -1 if none were popped
int Struct_80127890::fn_8012BDB8(Struct_80021F3C* player, float range, float angle, float height) {
    // NON-MATCHING: first draft
    int total = -1;
    Struct_80031DC8_Matrix m = player->fn_matrix();
    Struct_80007C74 way(m.unk20);
    Struct_80007C74 from(m.unk30);
    from.y += height;
    for (int i = 0; i < (int)unk104.unk4; i++) {
        Struct_80127890_Bubble* b = fn_bubble(unk104, i);
        Struct_80021F3C* o = fn_handleObject(b->unk0);
        if (o != 0) {
            // How far it is, and how far off the way the player faces (in degrees). One that's
            // partly in the cone counts
            Struct_80007C74 d(o->fn_matrix().unk30);
            d -= from;
            float dist = fn_80051E04(d);
            if (dist < range + unk3C[b->unk4].unkC) {
                Struct_80007C74 to = fn_normalized(d);
                float off = 57.295776f * (float)acos(fn_dot(way, to));
                if (off < 90.0f) {
                    float over = off - angle / 2.0f;
                    if (over < 0.0f ||
                        dist * (float)sin(0.017453292f * over) < unk3C[b->unk4].unkC) {
                        if (total == -1) {
                            total = unk3C[b->unk4].unk4;
                        } else {
                            total += unk3C[b->unk4].unk4;
                        }
                        unk104.fn_removeAt(i);
                        Struct_8004729C* script =
                            static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
                        if (script != 0) {
                            if (gmCallScript::BeginObject("OnBubblePlayerPop", &script->unk18,
                                                          script->fn_8004724C(), true)) {
                                gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                                gmCallScript::AddParamUser(fn_scriptUser(o));
                                gmCallScript::AddParamUser(
                                    static_cast<Struct_8004729C*>(player->unk24)->fn_8004724C());
                                gmCallScript::AddParamInt(b->unk28);
                                gmCallScript::AddParamInt(b->unk4);
                                gmCallScript::End();
                            }
                        }
                        fn_80127B8C(b, false);
                        i--;
                    }
                }
            }
        }
    }
    // The tornado takes a few hits before it pops
    bool hit = false;
    if (unk124 != 0) {
        Struct_80021F3C* o = fn_handleObject(unk124->unk0);
        if (o != 0) {
            Struct_80007C74 d(o->fn_matrix().unk30);
            d -= from;
            float dist = fn_80051E04(d);
            if (dist < range + unk8C[3].unk8) {
                Struct_80007C74 to = fn_normalized(d);
                float off = 57.295776f * (float)acos(fn_dot(way, to));
                if (off < 90.0f) {
                    float over = off - angle / 2.0f;
                    if (over < 0.0f || dist * (float)sin(0.017453292f * over) < unk8C[3].unk8) {
                        hit = true;
                    }
                }
            }
        }
    }
    if (hit) {
        Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
        Struct_80021F3C* face = fn_handleObject(unk128);
        unk12C++;
        if (unk12C >= (int)unk8C[3].unkC) {
            if (total == -1) {
                total = (int)unk8C[3].unk14;
            } else {
                total += (int)unk8C[3].unk14;
            }
            if (script != 0 && face != 0) {
                if (gmCallScript::BeginObject("OnPopDirtyBubble", &script->unk18,
                                              script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                    gmCallScript::AddParamUser(fn_scriptUser(face));
                    gmCallScript::End();
                }
            }
            fn_80127B8C(unk124, true);
            unk124 = 0;
        } else {
            if (script != 0 && face != 0) {
                if (gmCallScript::BeginObject("OnHitDirtyBubble", &script->unk18,
                                              script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                    gmCallScript::AddParamUser(fn_scriptUser(face));
                    gmCallScript::End();
                }
            }
        }
    }
    // The players that are trapped in a bubble
    for (int i = 0; i < 4; i++) {
        Struct_80021F3C* o = fn_handleObject(unk2C[i]);
        if (o != 0) {
            Struct_8012F5DC* part = fn_playerPart(o);
            if (part != 0 && part->fn_80137854()) {
                Struct_80007C74 d(o->fn_matrix().unk30);
                d -= from;
                float dist = fn_80051E04(d);
                if (dist < range + unk8C[0].unk8) {
                    Struct_80007C74 to = fn_normalized(d);
                    float off = 57.295776f * (float)acos(fn_dot(way, to));
                    if (off < 90.0f) {
                        float over = off - angle / 2.0f;
                        if (over < 0.0f || dist * (float)sin(0.017453292f * over) < unk8C[0].unk8) {
                            part->fn_80137814();
                            if (total == -1) {
                                total = (int)unk8C[0].unk14;
                            } else {
                                total += (int)unk8C[0].unk14;
                            }
                            Struct_8004729C* script =
                                static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
                            if (script != 0) {
                                if (gmCallScript::BeginObject("OnTrapperPlayerPop", &script->unk18,
                                                              script->fn_8004724C(), true)) {
                                    gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                                    gmCallScript::AddParamUser(fn_scriptUser(o));
                                    gmCallScript::AddParamUser(
                                        static_cast<Struct_8004729C*>(player->unk24)
                                            ->fn_8004724C());
                                    gmCallScript::End();
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return total;
}

// 0x8012D4A4
// The bubble nearest to pos that's off the ground and lower than height: of the bubbles worth
// points, the tornado, and the players that can be hit
Struct_80021F3C* Struct_80127890::fn_8012D4A4(const Struct_80007C74& pos, float height) {
    float best = 100000.0f;
    Struct_80021F3C* found = 0;
    for (int i = 0; i < (int)unk104.unk4; i++) {
        Struct_80021F3C* o = fn_handleObject(fn_bubble(unk104, i)->unk0);
        if (o != 0) {
            const Struct_80007C74 at(o->unk6C->unk10.unk30);
            if (at.y > 0.0f && at.y < height) {
                float dist = fn_distance(at, pos);
                if (dist < best) {
                    best = dist;
                    found = o;
                }
            }
        }
    }
    if (unk124 != 0) {
        Struct_80021F3C* o = fn_handleObject(unk124->unk0);
        if (o != 0) {
            const Struct_80007C74 at(o->unk6C->unk10.unk30);
            if (at.y > 0.0f && at.y < height) {
                float dist = fn_distance(at, pos);
                if (dist < best) {
                    best = dist;
                    found = o;
                }
            }
        }
    }
    for (int i = 0; i < 4; i++) {
        Struct_80021F3C* o = fn_handleObject(unk2C[i]);
        if (o != 0 && o->unk34 != 0 && fn_playerPart(o)->fn_80137854()) {
            const Struct_80007C74 at(o->unk6C->unk10.unk30);
            if (at.y > 0.0f && at.y < height) {
                float dist = fn_distance(at, pos);
                if (dist < best) {
                    best = dist;
                    found = o;
                }
            }
        }
    }
    return found;
}

// 0x8012D9D0
// The bad bubble nearest to pos within dist (or the tornado, if it's that close)
Struct_80021F3C* Struct_80127890::fn_8012D9D0(const Struct_80007C74& pos, float dist) {
    float best = dist;
    Struct_80021F3C* found = 0;
    for (int i = 0; i < (int)unk114.unk4; i++) {
        Struct_80021F3C* o = fn_handleObject(fn_bubble(unk114, i)->unk0);
        if (o != 0) {
            RwMatrix& m = o->unk6C->unk10;
            float len = fn_distance(m.unk30, pos);
            if (len < best) {
                best = len;
                found = o;
            }
        }
    }
    if (unk124 != 0) {
        Struct_80021F3C* o = fn_handleObject(unk124->unk0);
        if (o != 0) {
            RwMatrix& m = o->unk6C->unk10;
            if (fn_distance(m.unk30, pos) < best) {
                found = o;
            }
        }
    }
    return found;
}

// 0x8012DCE8
// Whether pos is out of the box of the object called WorldBox (true if there's no such object)
bool Struct_80127890::fn_8012DCE8(const Struct_80007C74& pos) {
    Struct_80021F3C* box = Struct_80023F8C::unk4->unk50->fn_8005E4E0("WorldBox");
    if (box != 0) {
        const Struct_80007C74 at(box->unk6C->unk10.unk30);
        Struct_80007C78 b;
        b.unk30.x = at.x;
        b.unk30.y = at.y;
        b.unk30.z = at.z;
        b.unk0[0] = Struct_80007C74(1.0f, 0.0f, 0.0f);
        b.unk0[1] = Struct_80007C74(0.0f, 1.0f, 0.0f);
        b.unk0[2] = Struct_80007C74(0.0f, 0.0f, 1.0f);
        const Struct_80007C74* extent = box->unk2C->unk14->fn_extent();
        b.unk24.x = extent->x;
        b.unk24.y = extent->y;
        b.unk24.z = extent->z;
        return !fn_800083E4(0.0001f, reinterpret_cast<const Struct_800059D4*>(&pos), &b);
    }
    return true;
}

// 0x8012DE10
// How many of the players other than the one with the handle exclude are down the hole
int Struct_80127890::fn_8012DE10(Struct_80026CAC hole, Struct_80026CAC exclude) {
    int count = 0;
    for (int i = 0; i < 4; i++) {
        if (!(unk2C[i] == exclude)) {
            Struct_80021F3C* o = fn_handleObject(unk2C[i]);
            if (o != 0) {
                Struct_8012F5DC* part = fn_playerPart(o);
                if (part != 0 && hole == part->unk428) {
                    count++;
                }
            }
        }
    }
    return count;
}

// 0x8012DEF8
// Lets go of every bubble (and the tornado), telling the scripts about the ones worth points and
// the bad ones if tell
void Struct_80127890::fn_8012DEF8(bool tell) {
    // NON-MATCHING: first draft
    unsigned int i;
    for (i = 0; i < unk104.unk4; i++) {
        if (tell) {
            Struct_8004729C* script =
                static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
            Struct_80021F3C* o = fn_handleObject(fn_bubble(unk104, i)->unk0);
            if (script != 0 && o != 0) {
                if (gmCallScript::BeginObject("OnPointBubbleForceDestroy", &script->unk18,
                                              script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                    gmCallScript::AddParamUser(fn_scriptUser(o));
                    gmCallScript::AddParamInt(fn_bubble(unk104, i)->unk4);
                    gmCallScript::End();
                }
            }
            fn_80127B8C(fn_bubble(unk104, i), false);
        } else {
            fn_80127B8C(fn_bubble(unk104, i), true);
        }
    }
    if (unk104.unk0 != 0) {
        delete[] unk104.unk0;
        unk104.unk0 = 0;
    }
    unk104.unk8 = 0;
    unk104.unk4 = 0;
    for (i = 0; i < unk114.unk4; i++) {
        if (tell) {
            Struct_8004729C* script =
                static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
            Struct_80021F3C* o = fn_handleObject(fn_bubble(unk114, i)->unk0);
            if (script != 0 && o != 0) {
                if (gmCallScript::BeginObject("OnBadBubbleForceDestroy", &script->unk18,
                                              script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                    gmCallScript::AddParamUser(fn_scriptUser(o));
                    gmCallScript::AddParamInt(fn_bubble(unk114, i)->unk4);
                    gmCallScript::End();
                }
            }
            fn_80127B8C(fn_bubble(unk114, i), false);
        } else {
            fn_80127B8C(fn_bubble(unk114, i), true);
        }
    }
    if (unk114.unk0 != 0) {
        delete[] unk114.unk0;
        unk114.unk0 = 0;
    }
    unk114.unk8 = 0;
    unk114.unk4 = 0;
    if (unk124 != 0) {
        fn_80127B8C(unk124, true);
        Struct_80021F3C* face = fn_handleObject(unk128);
        if (face != 0) {
            face->fn_vt20();
        }
    }
    unk124 = 0;
}

// 0x8012E8F8
// AddPointBubble(name, kind, tag): makes a bubble worth points where the object called name is,
// and gives the name of its object
int fn_8012E8F8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    Struct_80127890* m = fn_managerPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (m == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_INT_PARAM(kind, 1);
    GM_INT_PARAM(tag, 2, -1);
    a_thread->PushNewString(m->fn_8012B318(name, kind, tag).fn_80069074());
    return GM_OK;
}

// 0x8012EA68
// AddBadBubble(position, kind): makes a bad bubble there, and gives the name of its object
int fn_8012EA68(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    Struct_80127890* m = fn_managerPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (m == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, pos, 0);
    GM_CHECK_INT_PARAM(kind, 1);
    a_thread->PushNewString(m->fn_8012B5D4(*pos, kind).fn_80069074());
    return GM_OK;
}

// 0x8012EBB0
// AddBubbleExplosion(count, position, kind, speed, spin, direction): bubbles burst from a point
int fn_8012EBB0(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(6);
    Struct_80127890* m = fn_managerPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (m == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(count, 0);
    GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, pos, 1);
    GM_CHECK_INT_PARAM(kind, 2);
    GM_CHECK_FLOAT_PARAM(speed, 3);
    GM_CHECK_FLOAT_PARAM(spin, 4);
    GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, dir, 5);
    if (dir != 0) {
        m->fn_8012B888(count, *pos, kind, -1, dir, speed, spin);
    } else {
        Struct_80007C74 none(0.0f, 0.0f, 0.0f);
        m->fn_8012B888(count, *pos, kind, -1, &none, speed, spin);
    }
    return GM_OK;
}

// 0x8012EDB0
// SpawnDirtyBubble(path): makes the tornado, which follows the path of the given name, and the
// object that turns to face the camera with it
int fn_8012EDB0(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    Struct_80021F3C* owner = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_80127890* m = fn_managerPart(owner);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(path, 0);
    const char* room = m->Struct_80023F8C::unk4->unk60[0]->unk2C->unk8;
    Struct_8009A2A8 second(m->unk8C[3].unk0);
    second += "1";
    Struct_80021F3C* a = m->Struct_80023F8C::unk4->unk50->fn_vt48(m->unk8C[3].unk0, 0, room, false);
    Struct_80021F3C* b =
        m->Struct_80023F8C::unk4->unk50->fn_vt48(second.fn_80069074(), 0, room, false);
    m->unk124 = 0;
    if (a != 0 && b != 0) {
        m->unk124 = new Struct_80127890_Bubble;
        m->unk124->unk0 = a->unk58;
        m->unk128 = b->unk58;
        a->unk38->unk2C_80 = false;
        m->unk124->unk4 = 3;
        m->unk124->unkC = Struct_80007C74(0.0f, 0.0f, 0.0f);
        m->unk124->unk8 = 0;
        m->unk124->unk24 = 0.0f;
        m->unk124->unk2C = 0;
        if (a->unk28 != 0) {
            static_cast<Struct_80040560*>(a->unk28)->fn_vt84(path);
        }
    }
    m->unk12C = 0;
    return GM_OK;
}

// 0x8012F010
// StartTornado(time, target): the bubbles are blown towards a place for a time
int fn_8012F010(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    Struct_80127890* m = fn_managerPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (m == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(time, 0);
    GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, target, 1);
    m->unk130 = true;
    m->unk13C = time;
    m->unk140 = 0.0f;
    m->unk144.x = target->x;
    m->unk144.y = target->y;
    m->unk144.z = target->z;
    return GM_OK;
}

// 0x8012F16C
// BM_Freeze(on): freezes (or unfreezes) the bubbles and the players
int fn_8012F16C(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    Struct_80127890* m = fn_managerPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (m == 0) {
        return GM_EXCEPTION;
    }
    int i;
    GM_CHECK_INT_PARAM(on, 0);
    m->unk17C = (float)(on == 1);
    for (i = 0; i < 4; i++) {
        Struct_80021F3C* o = fn_handleObject(m->unk2C[i]);
        if (o != 0 && o->unk34 != 0) {
            if (on == 1) {
                fn_playerPart(o)->fn_80137890(10000.0f);
            } else {
                fn_playerPart(o)->fn_80137890(0.01f);
            }
        }
    }
    return GM_OK;
}

// 0x8012F2F0
// DestroyAllBubbles(): lets go of all the bubbles, telling the scripts
int fn_8012F2F0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80127890* m = fn_managerPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (m == 0) {
        return GM_EXCEPTION;
    }
    m->fn_8012DEF8(true);
    return GM_OK;
}

// The scripts' functions for the manager, by their names
gmFunctionEntry lbl_8039C1F8[] = {
    {"ST_AddPointBubble", fn_8012E8F8},
    {"ST_AddBadBubble", fn_8012EA68},
    {"ST_AddBubbleExplosion", fn_8012EBB0},
    {"ST_SpawnDirtyBubble", fn_8012EDB0},
    {"ST_StartTornado", fn_8012F010},
    {"ST_BM_Freeze", fn_8012F16C},
    {"ST_DestroyAllBubbles", fn_8012F2F0},
};

// 0x8012F398
// Registers the scripts' functions for the manager
void fn_8012F398(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039C1F8, 7);
}
