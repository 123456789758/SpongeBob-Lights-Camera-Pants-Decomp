// Jellyfish Swish: The player: the mode part of the object of type 0x7C. It runs the player around
// from a pad or by an AI, plays its animations, draws the net's beam, and jumps it off the edge to
// sling the jellyfish it has caught into the bins. The file name and the names in it are made up.

#include "game/system/unk_800CB2A0.h"
#include "game/minigames/jellyfishfields/jellyfishswish/unk_8024A39C.h"
#include "game/minigames/jellyfishfields/jellyfishswish/unk_80248AE4.h"
#include "game/minigames/bonus/motherofpearl/unk_8024E434.h"
#include "game/effects/unk_800A6FC4.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/system/unk_8002096C.h"
#include "engine/input/unk_80029550.h"
#include "engine/animation/unk_8001BE4C.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_800402B0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/camera/unk_8004FA34.h"
#include "engine/objects/parts/unk_80031170.h"
#include "engine/world/unk_8006E550.h"
#include "engine/math/unk_80093884.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_80007C74.h"
#include "engine/util/unk_800A61E8.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <new>

inline Struct_80007C74::Struct_80007C74() {}

extern signed char lbl_804E6938;

extern "C" RwMatrixTag* RwMatrixOptimize(RwMatrixTag* m, const void* tolerance);

// The manager's part, found through its handle (0 if it's gone or isn't a manager)
inline Struct_80248AE4* fn_findManager(const Struct_80026CAC& h) {
    Struct_80021F3C* m = fn_getObject(h);
    if (m != 0 && m->fn_vt44() == 0x7D) {
        return static_cast<Struct_80248AE4*>(m->unk34);
    }
    return 0;
}

// Whether a button is held
inline bool fn_held(Struct_80029550* pad, int i) {
    int b = pad->unkC != 0 ? pad->unkC[i] : i;
    return (pad->unk18 & (1 << b)) != 0;
}

// A RenderWare vector as the engine's own type
inline Struct_80007C74& fn_vector(RwV3d& v) {
    return *reinterpret_cast<Struct_80007C74*>(&v);
}

// How long an animation is, and how far through it is (0 to 1); 0 if it isn't there
inline float fn_length(const Struct_8001C9D4& a) {
    return a.unk0 != 0 ? a.unk0->unk8 : 0.0f;
}
inline float fn_phase(const Struct_8001C9D4& a) {
    return a.unk4 != 0 ? a.unk4->fn_phase() : 0.0f;
}

// Sets how fast an animation plays, if it's there
inline void fn_setRate(const Struct_8001C9D4& a, float rate) {
    if (a.unk4 != 0) {
        a.unk4->unk2C = rate;
    }
}

// Scales a matrix along its own axes
inline void fn_scale(RwMatrixTag* m, float x, float y, float z) {
    m->right.x *= x;
    m->right.y *= x;
    m->right.z *= x;
    m->up.x *= y;
    m->up.y *= y;
    m->up.z *= y;
    m->at.x *= z;
    m->at.y *= z;
    m->at.z *= z;
    RwMatrixOptimize(m, 0);
}

// Sets an object's matrix, and the same with its position changed first
inline void fn_setMatrix(Struct_80021F3C* o, RwMatrixTag* m) {
    m->flags &= ~0x20000;
    RwFrameTransform(o->unk6C, m, 0);
}
inline void fn_moveTo(Struct_80021F3C* o, RwMatrixTag* m, const Struct_80007C74& pos) {
    fn_vector(m->pos) = pos;
    fn_setMatrix(o, m);
}

// Constructor (inlined where the part is made)
Struct_8024E0BC::Struct_8024E0BC() {
}

// 0x8024A39C
Struct_8024E0BC::~Struct_8024E0BC() {
}

// Makes the player's part from its data
// 0x8024A420
Struct_8024E0BC* fn_8024A420(Struct_80021F3C* o, Struct_8024A420_Data* data) {
    Struct_8024E0BC* p = (Struct_8024E0BC*)fn_800959F4(sizeof(Struct_8024E0BC), 0);
    fn_construct(p);
    p->fn_vt10(o);
    p->fn_800BEBE8(data, true);
    p->unk39C = 0;
    p->unk660.unk0 = data->unkC4;
    p->unk660.unk4 = data->unkC8;
    p->unk660.unk8 = data->unkCC;
    p->unk660.unkC = data->unkD0;
    p->unk660.unk40 = fn_matrix(o);
    p->unk660.unk80 = data->unkD4;
    p->unk660.unk88 = data->unkD8;
    p->unk660.unk8C = data->unkDC;
    p->unk660.unk90 = data->unkE0;
    p->unk660.unk94 = data->unkE4;
    p->unk660.unk9C = data->unkE8;
    p->unk660.unkA0 = data->unkEC;
    p->unk660.unkA4 = data->unkF0;
    p->unk660.unkA8 = data->unkF4;
    p->unk660.unkAC = data->unkF8;
    p->unk660.unkB0 = data->unkFC;
    p->unk660.unkB4 = data->unk100;
    p->unk660.unkB8 = data->unk104;
    p->unk660.unkBC = data->unk108;
    p->unk660.unkC0 = data->unk10C;
    p->unk660.unkC4 = data->unk110;
    p->unk660.unkC8 = data->unk114;
    p->unk660.unkCC = data->unk118;
    p->unk660.unkE4 = data->unk11C;
    p->unk660.unkE8 = data->unk120;
    p->unk660.unkEC = data->unk124;
    p->unk660.unkF0 = data->unk128;
    p->unk660.unkF4 = data->unk12C;
    fn_8024E070(lbl_804E6770);
    return p;
}

// 0x8024A608
void Struct_8024E0BC::fn_vt0C() {
    this->~Struct_8024E0BC();
    fn_80095A24(this);
}

// Finds the objects it needs, registers its bin with the manager and takes the beam
// 0x8024A64C
bool Struct_8024E0BC::fn_vt14() {
    Struct_800BE874::fn_vt14();
    Struct_80021F3C* mark = fn_object()->unk50->fn_8005E4E0(unk660.unk0);
    if (mark != 0) {
        unk660.unk10 = fn_vector(mark->unk6C->unk10.pos);
    }
    mark = fn_object()->unk50->fn_8005E4E0(unk660.unk8);
    if (mark != 0) {
        unk660.unk1C = fn_vector(mark->unk6C->unk10.pos);
    }
    mark = fn_object()->unk50->fn_8005E4E0(unk660.unk4);
    if (mark != 0) {
        unk660.unk28 = fn_vector(mark->unk6C->unk10.pos);
    }
    mark = fn_object()->unk50->fn_8005E4E0(unk660.unkC);
    if (mark != 0) {
        unk660.unk34 = fn_vector(mark->unk6C->unk10.pos);
    }
    mark = fn_object()->unk50->fn_8005E4E0(unk660.unkC4);
    if (mark != 0) {
        unk660.unkD8 = fn_vector(mark->unk6C->unk10.pos);
    }
    Struct_80021F3C* manager = fn_object()->unk50->fn_8005E4E0(unk660.unk80);
    if (manager != 0 && manager->fn_vt44() == 0x7D) {
        unk660.unk84 = manager;
        Struct_80248AE4* part = static_cast<Struct_80248AE4*>(manager->unk34);
        part->fn_80248CFC(Struct_80026CAC(fn_object()));
    }
    if (unk660.unkCC != 0) {
        Struct_8006784C* r = fn_8006784C(unk660.unkCC);
        if (r != 0) {
            unk660.unkD0 = static_cast<Struct_800A76D8*>(r->fn_80067BF0());
        }
    }
    return true;
}

// 0x8024A800
void Struct_8024E0BC::fn_vt18() {
    unk660.unkD0 = 0;
    Struct_800BE874::fn_vt18();
}

// Draws the beam from the hand, through the net, back to the marked point
// 0x8024A828
void fn_8024A828(Struct_80042090* model) {
    Struct_80021F3C* o = model->Struct_80023F8C::unk4;
    Struct_8024E0BC* part = static_cast<Struct_8024E0BC*>(o->unk34);
    if (part->unk660.unkD0 != 0 && part->unk660.unkD4 >= 0 && o->unk30 != 0) {
        Struct_80021F3C* net = fn_getObject(part->unk3A0.unk44);
        if (net != 0) {
            Struct_80042090* netModel = net->unk38;
            if (netModel != 0) {
                Struct_80007C74 hand = o->unk30->fn_8002B0CC(part->unk660.unkD4, false);
                lbl_804E6938 = -1;
                bool hidden = !netModel->unk2C_80;
                if (!hidden) {
                    const RwMatrixTag& m = net->unk6C->unk10;
                    Struct_80007C74 mid = m.pos;
                    Struct_80007C74 up = m.up;
                    up *= 0.65f;
                    mid += up;
                    mid.z += 0.1f;
                    if (mid.y > hand.y) {
                        float width = part->unk660.unkD0->unk74;
                        Struct_80007C74 toMark(mid.x - part->unk660.unkD8.x, mid.y - part->unk660.unkD8.y, mid.z - part->unk660.unkD8.z);
                        Struct_80007C74 toHand;
                        toHand.z = hand.z - mid.z;
                        toHand.y = hand.y - mid.y;
                        toHand.x = hand.x - mid.x;
                        float d1 = fn_80051E04(toMark);
                        float d2 = fn_80051E04(toHand);
                        part->unk660.unkD0->unkDC = 0.0f;
                        part->unk660.unkD0->unk74 = width * (d1 / (d1 + d2));
                        part->unk660.unkD0->fn_800A76D8(&part->unk660.unkD8);
                        part->unk660.unkD0->fn_800A7704(reinterpret_cast<RwV3d*>(&mid));
                        part->unk660.unkD0->fn_vt14(0.001f);
                        part->unk660.unkD0->fn_vt18();
                        part->unk660.unkD0->unkDC = width * (d1 / (d1 + d2));
                        part->unk660.unkD0->unk74 = width * (d2 / (d1 + d2));
                        part->unk660.unkD0->fn_800A76D8(reinterpret_cast<RwV3d*>(&mid));
                        part->unk660.unkD0->fn_800A7704(reinterpret_cast<RwV3d*>(&hand));
                        part->unk660.unkD0->fn_vt14(0.001f);
                        part->unk660.unkD0->fn_vt18();
                        part->unk660.unkD0->unk74 = width;
                    } else {
                        hidden = true;
                    }
                }
                if (hidden) {
                    part->unk660.unkD0->unkDC = 0.0f;
                    part->unk660.unkD0->fn_800A76D8(&part->unk660.unkD8);
                    part->unk660.unkD0->fn_800A7704(reinterpret_cast<RwV3d*>(&hand));
                    part->unk660.unkD0->fn_vt14(0.001f);
                    part->unk660.unkD0->fn_vt18();
                }
                lbl_804E6938 = 0;
            }
        }
    }
}

// 0x8024ACE8
void Struct_8024E0BC::fn_vt2C(float dt) {
    if (unk3A0.unk48) {
        fn_8024B818(dt);
    } else {
        switch (unk39C) {
            case 0:
                fn_8024AE30(dt);
                break;
            case 1:
            default:
                fn_8024B7B0(dt);
                break;
        }
        fn_8024D5D4(dt);
    }
    if (unk660.unkD4 < 0) {
        unk660.unkD4 = fn_object()->fn_80022E30()->fn_8002D820(unk660.unkC8);
    }
    if (fn_getObject(unk3A0.unk44) == 0) {
        Struct_80021F3C* net = fn_object()->unk50->fn_vt48(
            unk660.unkC0, 0, fn_object()->unk60[0]->unk2C->unk8, true);
        unk3A0.unk44 = net;
        if (net != 0 && net->unk38 != 0) {
            net->unk38->fn_80023FD4(false);
        }
    }
}

// The i'th view (0 if none)
static inline Struct_8010BFDC* fn_viewOf(int i) {
    return lbl_804E6A20->fn_get(i);
}

// 0x8024AE30
// Walks the player, pushed back by the players jumping next to it
void Struct_8024E0BC::fn_8024AE30(float dt) {
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* e;
    Struct_80030D80* collision;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    e = o->unk30;
    collision = o->unk2C;
    fn_800BF8D8(&unk3EC[2]);
    if (unk148 >= 0) {
        Struct_8010BFDC* view = fn_viewOf(unk14C);
        Struct_80023FF8* camera = view != 0 ? view->fn_8010C1A0() : 0;
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            float x = (float)pad->fn_80029FFC(0) / 127.0f;
            float y = (float)pad->fn_80029FFC(1) / 127.0f;
            if (camera != 0) {
                RwMatrixTag* ltm = RwFrameGetLTM(camera->unk6C);
                Struct_80007C74 right(ltm->right);
                Struct_80007C74 at(ltm->at);
                Struct_80007C74 move(0.0f, 0.0f, 0.0f);
                Struct_80007C74 flat;
                flat = at;
                flat.y = 0.0f;
                fn_normalize(flat);
                flat *= -y;
                move += flat;
                flat = right;
                flat.y = 0.0f;
                fn_normalize(flat);
                flat *= -x;
                move += flat;
                move *= unk144;
                float rate = unk68.unkD4;
                float speed = rate * sqrtf(move.fn_lengthSq());
                if (speed > unk144 * rate) {
                    speed = unk144 * rate;
                }
                if (speed < unk144 / 10.0f) {
                    speed = 0.0f;
                }
                fn_80051B94(&move);
                mover->fn_vt98(speed);
                bool boosted = false;
                if (!unk3A0.unk49 && fn_held(pad, 0x6B)) {
                    mover->fn_vt98(unk144);
                    boosted = true;
                    move = Struct_80007C74(0.0f, 0.0f, 1.0f);
                    speed = 1.0f;
                }
                if (!boosted && collision != 0) {
                    Struct_800CB2A0* world =
                        static_cast<Struct_800CB2A0*>(o->unk50);
                    for (int i = 0; i < world->unk18C.unk4; i++) {
                        Struct_80021F3C* other = fn_getObjectCopy(world->unk18C[i]);
                        if (other != 0 && other != o &&
                            fn_80031170(collision, other->unk2C) &&
                            static_cast<Struct_8024E0BC*>(other->unk34)->unk3A0.unk48) {
                            Struct_80007C74 push(0.0f, 0.0f, -unk660.unkF4);
                            push *= dt;
                            mover->fn_vt118(&push, 1);
                            if (move.z > 0.0f) {
                                move.z = 0.0f;
                            }
                        }
                    }
                }
                if (speed > 1e-6f) {
                    mover->fn_vt8C(&move);
                    mover->fn_vt54(1);
                } else if (mover->fn_vtAC() > 1e-6f) {
                    mover->fn_vt54(0);
                } else {
                    move = fn_vector(unk660.unk40.unk0.at);
                    mover->fn_vt8C(&move);
                    mover->fn_vt54(2);
                }
            }
            if (fn_held(pad, 0x6B)) {
                fn_8024D1C8();
            }
        } else {
            mover->fn_vt54(0);
        }
        unk68.fn_8001CE00(e);
        fn_8024D3B4(mover, e);
        unk68.fn_8001CE54();
    } else {
        fn_8024D614(dt);
        unk68.fn_8001CE00(e);
        fn_8024D3B4(mover, e);
        unk68.fn_8001CE54();
    }
}

// Plays the walking animations only
// 0x8024B7B0
void Struct_8024E0BC::fn_8024B7B0(float dt) {
    Struct_8001DA18* e = fn_object()->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
    unk68.fn_8001CE00(e);
    fn_8024D3B4(mover, e);
    unk68.fn_8001CE54();
}

// The jump: up off the edge with the net swinging, a swipe, down and back, then the sling
// 0x8024B818
void Struct_8024E0BC::fn_8024B818(float dt) {
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* e;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    e = o->unk30;
    mover->fn_vt54(0);
    Struct_80021F3C* net = fn_getObject(unk3A0.unk44);
    if (net == 0) {
        fn_setScripted(0);
        return;
    }
    switch (unk3A0.unk0) {
        case 0: {
            unk3A0.unk4 = fn_vector(o->unk6C->unk10.pos);
            unk3A0.unk10 = unk3A0.unk4;
            fn_moveTo(o, &unk660.unk40.unk0, unk3A0.unk4);
            Struct_80007C74 ahead = fn_vector(unk660.unk40.unk0.at);
            ahead *= unk660.unkA4;
            unk3A0.unk10 += ahead;
            unk3A0.unk30 = 0.0f;
            unk3A0.unk0 = 1;
            mover->fn_vt114(false);
            fn_start(unk3EC[6], e);
            fn_8024DC2C("OnJump");
            break;
        }
        case 1: {
            unk3A0.unk30 += dt;
            float t = unk3A0.unk30 / unk660.unkA8;
            if (t > 0.5f) {
                unk3A0.unk0 = 2;
                unk3A0.unk1C = unk3A0.unk10;
                unk3A0.unk28 = 0.0f;
                unk3A0.unk4A = false;
                Struct_80007C74 gravity = *mover->fn_vtF0();
                float g = fn_80051E04(gravity);
                float fall = sqrtf(fabsf(unk3A0.unk1C.y - unk660.unk34.y) / (0.5f * g));
                unk3A0.unk38 = fall * (g * fall);
            }
            Struct_80031DC8_Matrix m = unk660.unk40.unk0;
            fn_8024E204(&m, 3.1415927f * ((1.0f - cosf(3.1415927f * t)) / 2.0f));
            t /= 0.5f;
            if (t > 1.0f) {
                t = 1.0f;
            }
            fn_moveTo(o, &m, unk3A0.unk10 * t + unk3A0.unk4 * (1.0f - t));
            fn_play(unk3EC[6], e);
            m = net->fn_matrix();
            fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&m), 0);
            fn_vector(m.pos) = Struct_80007C74(unk3A0.unk4.x, unk3A0.unk4.y - 0.25f, unk3A0.unk4.z);
            if (t < 0.01f) {
                t = 0.01f;
            }
            fn_scale(&m, t, t, t);
            fn_setMatrix(net, &m);
            if (net->unk38 != 0) {
                net->unk38->fn_80023FD4(true);
            }
            break;
        }
        case 2: {
            unk3A0.unk30 += dt;
            float t = unk3A0.unk30 / unk660.unkA8;
            if (t > 1.0f) {
                if (unk148 > -1) {
                    Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
                    if (!fn_held(pad, 0x6B) && unk3EC[8].unk0 != 0) {
                        unk3A0.unk4A = true;
                        unk3A0.unk0 = 3;
                        fn_start(unk3EC[8], e);
                        fn_8024DC2C("OnSwipe");
                    }
                } else {
                    Struct_80021F3C* fish = fn_getObject(unk760.unk0);
                    Struct_80021F3C* manager;
                    if (fish != 0 && (manager = fn_getObject(unk660.unk84)) != 0 &&
                        manager->fn_vt44() == 0x7D) {
                        float y = unk3A0.unk1C.y;
                        float time = unk660.unkAC;
                        if (unk3EC[8].unk0 != 0) {
                            time = 0.5f * fn_length(unk3EC[8]) / unk660.unkF0;
                        }
                        y += 0.5f * unk3A0.unk28 * time;
                        y -= 1.2f;
                        if (y < fish->unk6C->unk10.pos.y &&
                            unk3EC[8].unk0 != 0) {
                            unk3A0.unk4A = true;
                            unk3A0.unk0 = 3;
                            unk68.fn_8001CE00(e);
                            unk68.fn_8001D09C(0.01f);
                            unk3EC[8].unkC = 1.0f;
                            fn_setRate(unk3EC[8], unk660.unkF0);
                            unk68.fn_8001CE54();
                            fn_8024DC2C("OnSwipe");
                        }
                    }
                }
                unk3A0.unk30 = unk660.unkA8;
                t = 1.0f;
                fn_play(unk3EC[7], e);
            } else {
                unk68.fn_8001CE00(e);
                unk3EC[6].unkC = 1.0f;
                if (unk3EC[6].unk4 != 0) {
                    unk3EC[6].unk4->fn_setPhase(t);
                }
                unk68.fn_8001CE54();
            }
            float g = fn_80051E04(*mover->fn_vtF0());
            unk3A0.unk28 -= dt * g;
            unk3A0.unk1C.y += unk3A0.unk28 * dt;
            Struct_80031DC8_Matrix m = unk660.unk40.unk0;
            fn_8024E204(&m, 3.1415927f * ((1.0f - cosf(3.1415927f * t)) / 2.0f));
            fn_moveTo(o, &m, unk3A0.unk1C);
            if (unk3A0.unk1C.y < unk660.unk34.y) {
                unk3A0.unk0 = 4;
                fn_8024DC2C("OnSlowToStop");
                fn_start(unk3EC[9], e);
            }
            if (unk3A0.unk0 != 2) {
                unk3A0.unk2C = unk3A0.unk28;
                unk3A0.unk38 = fabsf(unk3A0.unk28) / unk3A0.unk38;
            }
            fn_play(unk3EC[7], e);
            break;
        }
        case 3: {
            unk68.fn_8001CE00(e);
            unk3EC[8].unkC = 1.0f;
            fn_setRate(unk3EC[8], unk660.unkF0);
            unk68.fn_8001CE54();
            float phase = fn_phase(unk3EC[8]);
            if (phase > 0.975f) {
                unk3A0.unk0 = 5;
                fn_8024DC2C("OnRebound");
                phase = 1.0f;
            }
            float time = unk660.unkAC;
            if (unk3EC[8].unk0 != 0) {
                time = 0.5f * fn_length(unk3EC[8]) / unk660.unkF0;
            }
            float slowing = unk3A0.unk2C / time;
            unk3A0.unk28 -= slowing * dt;
            float s = sinf(3.1415927f * phase);
            unk3A0.unk1C.y += unk3A0.unk28 * dt;
            Struct_80031DC8_Matrix m = unk660.unk40.unk0;
            fn_8024E204(&m, 3.1415927f);
            fn_vector(m.pos) = unk3A0.unk1C;
            fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&m), 0);
            fn_scale(&m, 1.0f, unk3A0.unk38 * (s * unk660.unkB0) + 1.0f, 1.0f);
            fn_setMatrix(o, &m);
            if (unk3A0.unk40 >= 0) {
                if (phase > unk660.unkE4 && phase < unk660.unkE8) {
                    Struct_80007C74 pos = e->fn_8002B0CC(unk3A0.unk40, false);
                    float radius = unk660.unk90 + fn_800BF968(0, false, unk150);
                    Struct_80021F3C* manager = fn_getObject(unk660.unk84);
                    if (manager != 0 && manager->fn_vt44() == 0x7D) {
                        static_cast<Struct_80248AE4*>(manager->unk34)->fn_8024904C(radius, &pos, o);
                    }
                }
            } else {
                unk3A0.unk40 = o->fn_80022E30()->fn_8002D820(unk660.unk88);
            }
            break;
        }
        case 4: {
            fn_play(unk3EC[9], e);
            float phase = fn_phase(unk3EC[9]);
            if (phase > 0.975f) {
                unk3A0.unk0 = 5;
                fn_8024DC2C("OnRebound");
                phase = 1.0f;
            } else if (phase > 0.5f) {
                if (unk3A0.unk4B) {
                    unk3A0.unk4B = false;
                    fn_8024DC2C("OnBottomOut");
                }
            } else {
                unk3A0.unk4B = true;
            }
            float time = unk660.unkAC;
            if (unk3EC[9].unk0 != 0) {
                time = 0.5f * fn_length(unk3EC[9]);
            }
            float slowing = unk3A0.unk2C / time;
            unk3A0.unk28 -= slowing * dt;
            float s = sinf(3.1415927f * phase);
            unk3A0.unk1C.y += unk3A0.unk28 * dt;
            Struct_80031DC8_Matrix m = unk660.unk40.unk0;
            fn_8024E204(&m, 3.1415927f);
            fn_vector(m.pos) = unk3A0.unk1C;
            fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&m), 0);
            fn_scale(&m, 1.0f, s * unk660.unkB0 + 1.0f, 1.0f);
            fn_setMatrix(o, &m);
            break;
        }
        case 5: {
            unk3A0.unk28 += unk660.unkB4 * dt;
            unk3A0.unk1C.y += unk3A0.unk28 * dt;
            Struct_80031DC8_Matrix m = unk660.unk40.unk0;
            fn_8024E204(&m, 3.1415927f);
            fn_moveTo(o, &m, unk3A0.unk1C);
            if (unk3A0.unk1C.y > unk3A0.unk10.y) {
                unk3A0.unk0 = 6;
                unk3A0.unk2C = unk3A0.unk28;
                float time = unk660.unkB8;
                float slowing = fabsf(unk3A0.unk2C) / time;
                unk3A0.unk34 = unk3A0.unk28 * time - 0.5f * slowing * (time * time);
                unk3A0.unk34 += unk3A0.unk10.y;
                fn_8024DC2C("OnSlowToLand");
            }
            fn_play(unk3EC[10], e);
            break;
        }
        case 6: {
            float slowing = unk3A0.unk2C / unk660.unkB8;
            unk3A0.unk28 -= slowing * dt;
            unk3A0.unk1C.y += unk3A0.unk28 * dt;
            float t = (unk3A0.unk1C.y - unk3A0.unk10.y) / (unk3A0.unk34 - unk3A0.unk10.y);
            Struct_80007C74 pos = unk3A0.unk4 * t + unk3A0.unk10 * (1.0f - t);
            unk3A0.unk1C.x = pos.x;
            unk3A0.unk1C.z = pos.z;
            if (unk3A0.unk28 < 0.0f) {
                unk3A0.unk0 = 7;
                float height = fabsf(unk3A0.unk1C.y - unk3A0.unk4.y);
                float g = fn_80051E04(*mover->fn_vtF0());
                unk3A0.unk3C = sqrtf(height / (0.5f * g));
            }
            Struct_80031DC8_Matrix m = unk660.unk40.unk0;
            t *= 0.5f;
            t = 1.0f - t;
            fn_8024E204(&m, 3.1415927f * t);
            fn_moveTo(o, &m, unk3A0.unk1C);
            fn_play(unk3EC[10], e);
            break;
        }
        case 7: {
            float t = (unk3A0.unk1C.y - unk3A0.unk10.y) / (unk3A0.unk34 - unk3A0.unk10.y);
            if (t > 1.0f) {
                t = 1.0f;
            }
            float scale = t;
            if (scale < 0.01f) {
                scale = 0.01f;
            }
            Struct_80031DC8_Matrix m = unk660.unk40.unk0;
            t *= 0.5f;
            fn_8024E204(&m, 3.1415927f * t);
            float g = fn_80051E04(*mover->fn_vtF0());
            unk3A0.unk28 -= dt * g;
            unk3A0.unk1C.y += unk3A0.unk28 * dt;
            unk3A0.unk1C.x = unk3A0.unk4.x;
            unk3A0.unk1C.z = unk3A0.unk4.z;
            if (unk3A0.unk3C > 0.0f && unk3A0.unk3C < unk660.unkBC) {
                bool carrying = false;
                Struct_80021F3C* manager = fn_getObject(unk660.unk84);
                if (manager != 0 && manager->fn_vt44() == 0x7D) {
                    carrying = static_cast<Struct_80248AE4*>(manager->unk34)->fn_80249238(o);
                }
                if (carrying) {
                    fn_start(unk3EC[11], e);
                } else {
                    fn_start(unk3EC[12], e);
                }
                unk3A0.unk3C = -1.0f;
            } else if (unk3A0.unk1C.y < unk3A0.unk4.y) {
                if (net->unk38 != 0) {
                    net->unk38->fn_80023FD4(false);
                }
                unk3A0.unk1C = unk3A0.unk4;
                bool carrying = false;
                Struct_80021F3C* manager = fn_getObject(unk660.unk84);
                if (manager != 0 && manager->fn_vt44() == 0x7D) {
                    carrying = static_cast<Struct_80248AE4*>(manager->unk34)->fn_80249238(o);
                }
                fn_moveTo(o, &unk660.unk40.unk0, unk3A0.unk4);
                if (carrying) {
                    unk3A0.unk0 = 8;
                } else {
                    unk3A0.unk0 = 10;
                }
                fn_8024DC2C("OnLand");
            }
            if (unk3A0.unk3C > 0.0f) {
                unk3A0.unk3C -= dt;
                fn_play(unk3EC[10], e);
            }
            fn_moveTo(o, &m, unk3A0.unk1C);
            m = net->fn_matrix();
            fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&m), 0);
            fn_scale(&m, scale, scale, scale);
            fn_setMatrix(net, &m);
            break;
        }
        case 8:
            fn_play(unk3EC[11], e);
            if (fn_phase(unk3EC[11]) > unk660.unkEC) {
                Struct_80021F3C* manager = fn_getObject(unk660.unk84);
                if (manager != 0 && manager->fn_vt44() == 0x7D) {
                    static_cast<Struct_80248AE4*>(manager->unk34)->fn_802492B0(o);
                    fn_8024DC2C("OnFlick");
                }
                unk3A0.unk0 = 9;
            }
            break;
        case 9:
            fn_play(unk3EC[11], e);
            if (fn_phase(unk3EC[11]) > 0.975f) {
                mover->fn_vt114(true);
                unk3A0.unk48 = false;
                fn_8024DC2C("OnJumpFinished");
                unk760.unk0 = 0;
            }
            break;
        case 10:
            fn_play(unk3EC[12], e);
            if (fn_phase(unk3EC[12]) > 0.975f) {
                mover->fn_vt114(true);
                unk3A0.unk48 = false;
                fn_8024DC2C("OnJumpFinished");
                unk760.unk0 = 0;
            }
            break;
        default:
            unk3A0.unk48 = false;
            break;
    }
}

// 0x8024D1C8
void Struct_8024E0BC::fn_8024D1C8() {
    if (unk3A0.unk49) {
        unk3A0.unk0 = 0;
        unk3A0.unk48 = true;
    }
}

// The animations' names and flags
// 0x8024D1E8
void Struct_8024E0BC::fn_vt58() {
    unk3EC[0].unk14 = 2;
    unk3EC[0].unk28 = "Idle";
    unk3EC[1].unk14 = 2;
    unk3EC[1].unk28 = "Walk";
    unk3EC[2].unk14 = 2;
    unk3EC[2].unk28 = "Run";
    unk3EC[3].unk14 = 2;
    unk3EC[3].unk28 = "Turn";
    unk3EC[4].unk14 = 8;
    unk3EC[4].unk28 = "BumpL";
    unk3EC[4].unk1C = 0.25f;
    unk3EC[5].unk14 = 8;
    unk3EC[5].unk28 = "BumpR";
    unk3EC[5].unk1C = 0.25f;
    unk3EC[6].unk14 = 8;
    unk3EC[6].unk28 = "StartJump";
    unk3EC[6].unk1C = 0.5f;
    unk3EC[7].unk14 = 2;
    unk3EC[7].unk28 = "Fall";
    unk3EC[8].unk14 = 8;
    unk3EC[8].unk28 = "SwingNet";
    unk3EC[8].unk1C = 0.5f;
    unk3EC[9].unk14 = 8;
    unk3EC[9].unk28 = "EndBounce";
    unk3EC[9].unk1C = 0.5f;
    unk3EC[10].unk14 = 2;
    unk3EC[10].unk28 = "Rebound";
    unk3EC[11].unk14 = 8;
    unk3EC[11].unk28 = "Land";
    unk3EC[11].unk1C = 0.5f;
    unk3EC[12].unk14 = 8;
    unk3EC[12].unk28 = "LandNoThrow";
    unk3EC[12].unk1C = 0.5f;
}

// Blends idle, walk and run for the mover's speed (or turns)
// 0x8024D3B4
void Struct_8024E0BC::fn_8024D3B4(Struct_800331EC* mover, Struct_8001DA18* e) {
    const Struct_80007C74* v = mover->fn_vtFC();
    Struct_80007C74 flat(v->x, 0.0f, v->z);
    float speed = sqrtf(flat.fn_lengthSq());
    if (mover->fn_vt50() & 4) {
        unk3EC[3].unkC = 1.0f;
    } else if (unk68.fn_8001CF74(speed, &unk3EC[0], &unk3EC[1])) {
        if (speed > 0.001f) {
            unk3EC[1].unkC = 1.0f;
            unk3EC[0].unkC = -1.0f;
            e->fn_vt64(speed, 8);
        }
    } else if (!unk68.fn_8001CF74(speed, &unk3EC[1], &unk3EC[2]) &&
               unk68.fn_8001CF74(speed, &unk3EC[2], 0)) {
        e->fn_vt64(speed, 0x10);
    }
}

// Whether the player is at the edge
// 0x8024D5D4
void Struct_8024E0BC::fn_8024D5D4(float dt) {
    Struct_80021F3C* o = fn_object();
    Struct_80031DC8* mover = o->unk28;
    unk3A0.unk49 = false;
    if (mover != 0) {
        const RwMatrixTag& m = o->fn_matrix();
        if (m.pos.z > unk660.unk10.z - 0.02f) {
            unk3A0.unk49 = true;
        }
    }
}

// The AI: runs under the jellyfish it's after, ahead of where they're going, and jumps
// 0x8024D614
void Struct_8024E0BC::fn_8024D614(float dt) {
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
    Struct_80007C74 pos = fn_vector(fn_object()->unk6C->unk10.pos);
    mover->fn_vt64(0x400);
    mover->fn_vt98(unk144);
    mover->fn_vtB8(540.0f);
    Struct_80021F3C* target = fn_getObject(unk760.unk0);
    fn_800C0580(mover);
    Struct_80021F3C* m = fn_getObject(unk660.unk84);
    if (m != 0 && m->fn_vt44() == 0x7D) {
        Struct_80248AE4* manager = static_cast<Struct_80248AE4*>(m->unk34);
        if (!manager->fn_80249478(target)) {
            unk760.unk0 = 0;
            target = 0;
        }
        if (target == 0) {
            unk760.unk0 = 0;
            unk760.unk0 = manager->fn_802493A0();
            mover->fn_vt54(0);
            return;
        }
        Struct_80007C74 velocity = fn_vector(target->unk6C->unk10.at);
        Struct_80007C74 aim = fn_vector(target->unk6C->unk10.pos);
        if (target->unk28->fn_vt4C() == 4) {
            velocity *= static_cast<Struct_80040560*>(target->unk28)->fn_vt88();
        }
        float time = unk660.unkAC;
        if (unk3EC[8].unk0 != 0) {
            time = 0.5f * fn_length(unk3EC[8]) / unk660.unkF0;
        }
        float total = unk660.unkA8 + time;
        float height = pos.y - aim.y;
        if (height < 1e-6f) {
            height = 1e-6f;
        }
        total += sqrtf(height / (0.5f * fabsf(mover->fn_vtF0()->y)));
        velocity *= total;
        velocity *= fn_800BF968(1, false, unk150);
        aim += velocity;
        aim.y = pos.y;
        aim.z = pos.z;
        if (aim.x < unk660.unk1C.x || aim.x > unk660.unk28.x) {
            unk760.unk0 = 0;
        }
        float d = fn_80051E04(aim - pos);
        if (d < fn_800BF968(2, false, unk150)) {
            if (unk3A0.unk49) {
                fn_8024D1C8();
            } else {
                aim.z = unk660.unk10.z;
                mover->fn_vt8C(&aim);
                mover->fn_vt54(1);
            }
        } else {
            mover->fn_vt8C(&aim);
            mover->fn_vt54(1);
            fn_800BFA38(mover, false, -1.0f);
        }
    }
}

// Calls the object's script function
// 0x8024DC2C
void Struct_8024E0BC::fn_8024DC2C(const char* name) {
    Struct_8004729C* script = fn_object()->unk24;
    if (script != 0 &&
        gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
        gmCallScript::Thread()->m_user = (int)fn_object();
        gmCallScript::End();
    }
}

// The object a script's function was called on
static inline Struct_80021F3C* fn_thisObject(gmThread* a_thread) {
    return static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks());
}

// The part of the object a script's function was called on (0 if it isn't of this kind)
static inline Struct_8024E0BC* fn_thisClam(gmThread* a_thread) {
    Struct_80021F3C* o = fn_thisObject(a_thread);
    if (o != 0 && o->fn_vt44() == 0x7C) {
        return static_cast<Struct_8024E0BC*>(o->unk34);
    }
    return 0;
}

// YoinkPlayer_SetScriptedState(scripted)
// 0x8024DE5C
int fn_8024DE5C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(scripted, 0);
    Struct_8024E0BC* part = fn_thisClam(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (scripted) {
        part->fn_setScripted(1);
    } else {
        part->fn_setScripted(0);
    }
    return GM_OK;
}

static gmFunctionEntry lbl_804E5FE0[] = {
    { "YoinkPlayer_SetScriptedState", fn_8024DE5C },
};

// Registers the script function
// 0x8024E070
void fn_8024E070(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_804E5FE0, 1);
}
