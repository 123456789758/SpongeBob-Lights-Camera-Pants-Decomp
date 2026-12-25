// Order Up: The restaurant customer's behaviour part: it keeps the three seats' places, walks the
// customer along the waypoints to a free seat the manager gives it, sits it down, has it wait for
// its order and its food (nodding off if it takes long), eat what it's served and walk out again,
// calling the scripts at each step, and blends its walking animation by how fast it goes. The file
// name and the names in it are made up.
// NON-MATCHING: 7 functions
#include "game/minigames/krustykrab/orderup/unk_80172180.h"
#include "game/minigames/krustykrab/orderup/unk_80161FC4.h"
#include "game/unk_ids.h"
#include "engine/system/unk_80020014.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/rendering/unk_80062F18.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_800604C0.h"
#include "engine/memory/unk_8009597C.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>

// How far through its animation a is (0 if it isn't playing)
static inline float fn_progress(const Struct_8001C9D4& a) {
    // NON-MATCHING: first draft
    return a.unk4 != 0 ? a.unk4->fn_phase() : 0.0f;
}

// Plays a in full
static inline void fn_play(Struct_8001C9D4& a) {
    // NON-MATCHING: first draft
    a.unkC = 1.0f;
}

// A seat is at the origin until its object is found
Struct_80172180_Seat::Struct_80172180_Seat(const char* name) {
    // NON-MATCHING: first draft
    unk0 = name;
    unk10.fn_set(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    unk10.fn_setFlags(0);
}

inline Struct_80172180::Struct_80172180() {
    // NON-MATCHING: first draft
    unk39C = 2;
    unk3B0 = 0;
    unk3C0 = -1;
    unk3D4 = 10.0f;
    unk3E0 = 0;
    unk3F4 = 0.0f;
}

// Where in a clump its data is (RenderWare's plugin offset)
// unk_800AB6D8.cpp
extern int lbl_804E6944;
// The frame's time
// unk_80020014.cpp
extern unsigned int lbl_804E6784;
// The customer's script functions, registered for its type (the table is below)
extern gmFunctionEntry lbl_8039D18C[];

// 0x80172180
Struct_80172180::~Struct_80172180() {
}

// 0x80172204
// Makes the part for o from its data: it takes the object, finds its seats' names and the manager
// it belongs to, and puts its scripts' functions in
Struct_80172180* fn_80172204(Struct_80021F3C* o, Struct_80022270* data) {
    // NON-MATCHING: first draft
    Struct_80172180_Data* d = static_cast<Struct_80172180_Data*>(data);
    Struct_80172180* part = (Struct_80172180*)fn_800959F4(sizeof(Struct_80172180), 0);
    new (part) Struct_80172180;
    part->fn_vt10(o);
    part->fn_80172390(d);
    part->unk3B8 = d->unkC4;
    for (int i = 0; i < 3; i++) {
        part->unk3A0[i] = new Struct_80172180_Seat(d->unkC8[i]);
    }
    part->unk3EC = d->unkD4;
    part->unk3AC = d->unkD8;
    part->unk3F0 = d->unkDC;
    fn_8017598C(lbl_804E6770);
    return part;
}

// 0x80172390
// Sets it up from its data: it sets up its animations, lets the object walk without stopping,
// keeps its top speed, and takes its name and distances
void Struct_80172180::fn_80172390(Struct_80172180_Data* data) {
    fn_800BF7F4();
    if (fn_object()->unk28 != 0 && fn_object()->unk28->fn_vt4C() == 3) {
        static_cast<Struct_800331EC*>(fn_object()->unk28)->fn_vt64(9);
        unk144 = static_cast<Struct_800331EC*>(fn_object()->unk28)->fn_vt94();
        static_cast<Struct_800331EC*>(fn_object()->unk28)->fn_vt98(0.0f);
    }
    memcpy(&unk140, &data->unk78, 4);
    unk40 = data->unkB8;
    unk320 = data->unkA4;
    unk324 = data->unkA8;
}

// 0x80172470
// Releases it
void Struct_80172180::fn_vt0C() {
    for (int i = 0; i < 3; i++) {
        delete unk3A0[i];
    }
    this->~Struct_80172180();
    fn_80095A24(this);
}

// 0x801724E8
// Switches it on, and puts each seat where its object is
bool Struct_80172180::fn_vt14() {
    // NON-MATCHING: first draft
    bool on = Struct_800BE874::fn_vt14();
    for (int i = 0; i < 3; i++) {
        Struct_80172180_Seat* seat = unk3A0[i];
        Struct_80021F3C* o = lbl_804E67C8->fn_8005E4E0(seat->unk0);
        if (o != 0) {
            seat->unk10 = Struct_80104D88_Matrix(*RwFrameGetLTM(o->unk6C));
        }
    }
    return on;
}

// 0x8017266C
// Changes what it does: each state starts its own animations and puts the object where it belongs
void Struct_80172180::fn_8017266C(int state, bool force) {
    if (state == 2) {
        state = 0;
    }
    if (!force && unk39C == 2) {
        unk3B0 = state;
        return;
    }
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
    if (state != unk39C) {
        switch (state) {
        case 1:
            unk3B4 = unk39C;
            mover->fn_vt64(0);
            mover->fn_vt54(0);
            break;
        case 3:
            unk3C4 = 0;
            mover->fn_vt54(0);
            mover->fn_vt98(unk144 * unk68.unkD4);
            mover->fn_vt64(0x408);
            break;
        case 6:
            unk3C4 = 0;
            mover->fn_vt54(0);
            mover->fn_vt98(unk144 * unk68.unkD4);
            mover->fn_vt64(0x408);
            break;
        case 4:
            unk3C4 = 0;
            unk3D8 = 0.0f;
            unk3F4 = 0.0f;
            unk3C8 = 4;
            mover->fn_vt64(0);
            mover->fn_vt54(0);
            fn_object()->unk2C->fn_vt20(false);
            fn_place(fn_object(), unk3A0[unk3C0]->unk10);
            break;
        default:
            unk3C4 = 0;
            unk3D8 = 0.0f;
            unk3F4 = 0.0f;
            unk3C8 = 4;
            mover->fn_vt64(0);
            mover->fn_vt54(0);
            break;
        }
        unk39C = state;
    }
}

// 0x801728F0
// Steps it on by dt: plays what its state has it doing
void Struct_80172180::fn_vt2C(float dt) {
    // NON-MATCHING: first draft
    switch (unk39C) {
    case 0:
        fn_80172A2C();
        break;
    case 1:
        fn_80172A74();
        break;
    case 2: {
        Struct_80021F3C* o = fn_object();
        unk68.fn_8001CE00(o->unk30);
        unk3F8[0].unkC = 1.0f;
        unk68.fn_8001CE54();
        Struct_80021F3C* manager = o->unk50->fn_8005E4E0(unk3B8);
        if (manager != 0 && manager->fn_vt44() == 0x4D) {
            Struct_8016275C* mgr = static_cast<Struct_8016275C*>(manager->unk34);
            if (mgr != 0 && mgr->unk48 && unk3F8[1].unk0 != 0) {
                unk3BC = manager->fn_80061590();
                fn_8017266C(unk3B0, true);
            }
        }
        break;
    }
    case 3:
        fn_80172AA0(dt);
        break;
    case 4:
        fn_80172DB8(dt);
        break;
    case 5:
        fn_801730FC(dt);
        break;
    case 6:
        fn_8017396C(dt);
        break;
    }
    fn_vt70(dt);
}

// 0x80172A2C
// Idle: plays the idle animation
void Struct_80172180::fn_80172A2C() {
    unk68.fn_8001CE00(fn_object()->unk30);
    unk3F8[0].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x80172A74
// Scripted: blends the walking animations by how fast it goes
void Struct_80172180::fn_80172A74() {
    Struct_80021F3C* o = fn_object();
    fn_80174F30(static_cast<Struct_800331EC*>(o->unk28), o->unk30);
}

// 0x80172AA0
// Walking in: it walks to a seat, then sits down; once it's down it waits for its order and tells
// the scripts it's sat
void Struct_80172180::fn_80172AA0(float dt) {
    if (unk3C4 == 0) {
        if (fn_80173D44(dt)) {
            unk3C4++;
        }
    } else {
        unk68.fn_8001CE00(fn_object()->unk30);
        if (fn_progress(unk3F8[2]) > 0.9f) {
            unk3F8[4].unkC = 1.0f;
            Struct_8016275C* mgr = fn_801759BC();
            if (mgr != 0) {
                Struct_80026CAC h = fn_object()->fn_80061590();
                mgr->fn_80164840(unk3C0, &h);
            }
            unk3DC = false;
            fn_8017266C(4, false);
            Struct_80021F3C* o = fn_object();
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0 && gmCallScript::BeginObject("OnSit", &script->unk18,
                                                          script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::AddParamInt(unk3C0);
                gmCallScript::End();
            }
        }
        unk3F8[2].unkC = 1.0f;
        unk68.fn_8001CE54();
    }
}

// 0x80172DB8
// Waiting: it plays the waiting animation (the sleepy one after a while, which it tells the
// scripts)
void Struct_80172180::fn_80172DB8(float dt) {
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anim = o->unk30;
    unk3F4 += dt;
    if (unk3C8 == 8 || unk3C8 == 3) {
        if (fn_progress(unk3F8[unk3C8]) > 0.9f) {
            unk3F4 = 0.0f;
            if (unk3DC) {
                unk3C8 = 6;
            } else {
                unk3C8 = 4;
            }
        }
    } else if (unk3C8 == 4 || unk3C8 == 6) {
        if (unk3F4 > unk3F0) {
            unk3C8++;
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0 && gmCallScript::BeginObject("OnWaitingSleepy", &script->unk18,
                                                          script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::AddParamInt(unk3C8 != 4);
                gmCallScript::End();
            }
        }
    }
    unk68.fn_8001CE00(anim);
    fn_play(unk3F8[unk3C8]);
    unk68.fn_8001CE54();
}

// 0x801730FC
// Eating: it takes an item every so often (telling the scripts), and when it's had the last it
// stands up to go
void Struct_80172180::fn_801730FC(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anim = o->unk30;
    unk3D8 += dt;
    if (unk3D8 > unk3D4 / (float)unk3E4) {
        unk3D8 = 0.0f;
        unk3E8++;
        int index = 0;
        Struct_80021F3C* item = fn_getObject(unk3E0->fn_801622DC(&index));
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
        if (script != 0 && gmCallScript::BeginObject("OnEatItem", &script->unk18,
                                                      script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::AddParamInt(unk3C0);
            gmCallScript::AddParamInt(index);
            gmCallScript::End();
        }
        item->fn_vt20();
        if (unk3E8 == unk3E4) {
            unk3E0 = 0;
            Struct_8016275C* mgr = fn_801759BC();
            if (mgr != 0) {
                mgr->fn_80164914(unk3C0, true);
            }
            fn_80173C88(false);
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0 && gmCallScript::BeginObject("OnFinishedEating", &script->unk18,
                                                          script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::AddParamInt(unk3C0);
                gmCallScript::End();
            }
        } else {
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0 && gmCallScript::BeginObject("OnStartEating", &script->unk18,
                                                          script->fn_8004724C(), true)) {
                const Struct_80161FC4_Item& next =
                    unk3E0->unk18.unk0[unk3E0->unk0[0] + unk3E0->unk0[1] + unk3E0->unk0[2] - 1];
                int kind = next.unk4;
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::AddParamInt(unk3C0);
                gmCallScript::AddParamInt(kind);
                gmCallScript::End();
            }
        }
    }
    unk68.fn_8001CE00(anim);
    unk3F8[9].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x8017396C
// Walking out: it stands up first, then walks to the door and tells the scripts it's gone
void Struct_80172180::fn_8017396C(float dt) {
    if (unk3C4 == 0 && unk3C0 >= 0) {
        unk68.fn_8001CE00(fn_object()->unk30);
        unk3F8[10].unkC = 1.0f;
        if (fn_progress(unk3F8[10]) > 0.9f) {
            unk3F8[10].unkC = 0.0f;
            unk3F8[0].unkC = 1.0f;
            unk3C4++;
            fn_object()->unk2C->fn_vt20(true);
        }
        unk68.fn_8001CE54();
        return;
    }
    if (fn_80173D44(dt)) {
        fn_8017266C(0, false);
        Struct_80021F3C* o = fn_object();
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
        if (script != 0 && gmCallScript::BeginObject("OnFinishMoveOut", &script->unk18,
                                                      script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::AddParamInt(unk3C0);
            gmCallScript::End();
        }
    }
}

// 0x80173C88
// Sends it to a seat (in) or to the door (out): it looks for the waypoint nearest it, or the one
// it leaves by
void Struct_80172180::fn_80173C88(bool in) {
    unk3D0 = in;
    Struct_80021F3C* o = fn_object();
    Struct_80062440* waypoints = o->unk50->unk5C;
    if (waypoints != 0) {
        if (in) {
            Struct_80007C74 pos = o->unk6C->unk10.unk30;
            unk3CC = waypoints->fn_800626D4(&pos, 0, -1, true);
        } else {
            unk3CC = waypoints->fn_80062820(unk3EC);
        }
    }
    if (unk3D0) {
        fn_8017266C(3, false);
    } else {
        fn_8017266C(6, false);
    }
}

// 0x80173D44
// Walks it along the waypoints: at each it picks the next (a free seat's, where the way splits, if
// it's going in), and it stops when the way ends
bool Struct_80172180::fn_80173D44(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    bool arrived = false;
    Struct_80031DC8* base = o->unk28;
    Struct_8001DA18* anim = o->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(base);
    if (base != 0) {
        fn_800C0580(static_cast<Struct_800331EC*>(base));
        if (mover->fn_vt50() == 0) {
            Struct_80062440* waypoints = fn_object()->unk50->unk5C;
            if (waypoints != 0) {
                Struct_80062440_Point* point = &waypoints->unk14[(unsigned short)unk3CC];
                const RwV3d& pos = o->unk6C->unk10.unk30;
                if (sqrtf(Struct_80007C74(point->unk0 - pos.x, point->unk4 - pos.y, point->unk8 - pos.z).fn_lengthSq()) < 0.3f) {
                    point = &waypoints->unk14[(unsigned short)unk3CC];
                    int links = point->unk10;
                    if (links > 0) {
                        unsigned int next = waypoints->unk2C[point->unk12];
                        if (unk3D0 && links > 1) {
                            int seat = -1;
                            Struct_8016275C* mgr = fn_801759BC();
                            if (mgr != 0) {
                                seat = mgr->fn_801646E0();
                            }
                            if (seat >= 0 && seat < 3) {
                                unk3C0 = seat;
                                Struct_80007C74 p(unk3A0[seat]->unk10.unk0.unk30);
                                next = waypoints->fn_800626D4(&p, 0, -1, true);
                            } else {
                                Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                                if (script != 0 && gmCallScript::BeginObject("OnNoFreeSeat", &script->unk18,
                                                                              script->fn_8004724C(), true)) {
                                    gmCallScript::Thread()->m_user = (int)o;
                                    gmCallScript::End();
                                }
                                next = waypoints->fn_80062820(unk3EC);
                                unk3D0 = false;
                                fn_8017266C(6, false);
                            }
                        }
                        if (next != 0xFFFFFFFF) {
                            unk3CC = next;
                            mover->fn_vt8C(reinterpret_cast<const Struct_80007C74*>(&waypoints->unk14[(unsigned short)next]));
                            mover->fn_vt54(1);
                        }
                    } else {
                        arrived = true;
                        if (unk3D0) {
                            fn_place(o, unk3A0[unk3C0]->unk10);
                        }
                    }
                } else {
                    mover->fn_vt8C(reinterpret_cast<const Struct_80007C74*>(&waypoints->unk14[(unsigned short)unk3CC]));
                    mover->fn_vt54(1);
                }
            }
        } else if (!unk3D0) {
            Struct_80062440* waypoints = fn_object()->unk50->unk5C;
            if (waypoints != 0) {
                Struct_80062440_Point* point = &waypoints->unk14[(unsigned short)unk3CC];
                const RwV3d& pos = o->unk6C->unk10.unk30;
                if (sqrtf(Struct_80007C74(point->unk0 - pos.x, point->unk4 - pos.y, point->unk8 - pos.z).fn_lengthSq()) < 0.5f) {
                    mover->fn_vt54(0);
                }
            }
        }
        fn_800BFA38(static_cast<Struct_800331EC*>(base), false, dt);
    }
    fn_80174F30(mover, anim);
    return arrived;
}

// 0x80174450
// Starts it eating what it's served: it takes the entries and the last one's value, then eats
void Struct_80172180::fn_80174450(Struct_80161FC4* order) {
    // NON-MATCHING: first draft
    int last;
    if (order != 0) {
        unk3E0 = order;
        unk3E4 = order->unk0[0] + order->unk0[1] + order->unk0[2];
        const Struct_80161FC4_Item& item = unk3E0->unk18.unk0[unk3E4 - 1];
        last = item.unk4;
    } else {
        last = 0;
        unk3E4 = 1;
    }
    unk3E8 = 0;
    Struct_80021F3C* o = fn_object();
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script != 0 && gmCallScript::BeginObject("OnStartEating", &script->unk18,
                                                  script->fn_8004724C(), true)) {
        gmCallScript::Thread()->m_user = (int)o;
        gmCallScript::AddParamInt(unk3C0);
        gmCallScript::AddParamInt(last);
        gmCallScript::End();
    }
    fn_8017266C(5, false);
}

// 0x8017474C
// Has it wait for its food (it's been given its order)
void Struct_80172180::fn_8017474C() {
    unk3DC = true;
    Struct_80021F3C* o = fn_object();
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script != 0 && gmCallScript::BeginObject("OnGiveOrder", &script->unk18,
                                                  script->fn_8004724C(), true)) {
        gmCallScript::Thread()->m_user = (int)o;
        gmCallScript::AddParamInt(unk3C0);
        gmCallScript::End();
    }
    unk3C8 = 3;
}

// 0x801749B4
// Has it shake its head (its order wasn't right)
void Struct_80172180::fn_801749B4() {
    unk3C8 = 8;
    Struct_80021F3C* o = fn_object();
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script != 0 && gmCallScript::BeginObject("OnGiveOrderIncorrect", &script->unk18,
                                                  script->fn_8004724C(), true)) {
        gmCallScript::Thread()->m_user = (int)o;
        gmCallScript::AddParamInt(0);
        gmCallScript::End();
    }
}

// 0x80174C28
// Sits it at a free seat of the manager's, if there is one
bool Struct_80172180::fn_80174C28() {
    // NON-MATCHING: first draft
    int seat = -1;
    Struct_8016275C* mgr = fn_801759BC();
    if (mgr != 0) {
        seat = mgr->fn_801646E0();
    }
    if (seat >= 0 && seat < 3) {
        Struct_80021F3C* o = fn_object();
        Struct_8001DA18* anim = o->unk30;
        unk3C0 = seat;
        o->unk50->fn_8005F8B8(o, o->unk60[0], &unk3A0[unk3C0]->unk10.unk0);
        unk68.fn_8001CE00(anim);
        unk3F8[4].unkC = 1.0f;
        unk68.fn_8001CE54();
        Struct_80026CAC h = fn_object()->fn_80061590();
        mgr->fn_80164840(unk3C0, &h);
        unk3DC = false;
        fn_8017266C(4, false);
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
        if (script != 0 && gmCallScript::BeginObject("OnSit", &script->unk18,
                                                      script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::AddParamInt(unk3C0);
            gmCallScript::End();
        }
        return true;
    }
    return false;
}

// 0x80174F30
// Blends the walking animations by how fast it goes: it walks (faster) when it moves, and plays
// the idle one when it's still
void Struct_80172180::fn_80174F30(Struct_800331EC* mover, Struct_8001DA18* anim) {
    fn_800BF8D8(&unk3F8[1]);
    unk68.fn_8001CE00(anim);
    const Struct_80007C74* v = mover->fn_vtFC();
    float speed = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    if (mover->fn_vt50() & 4) {
        unk3F8[0].unkC = 1.0f;
    } else if (unk68.fn_8001CF74(speed, &unk3F8[0], &unk3F8[1])) {
        if (speed > 0.001f) {
            unk3F8[1].unkC = 1.0f;
            unk3F8[0].unkC = -1.0f;
            anim->fn_vt64(speed, 8);
        }
    } else if (unk68.fn_8001CF74(speed, &unk3F8[1], 0)) {
        anim->fn_vt64(speed, 8);
    }
    unk68.fn_8001CE54();
}

// 0x80175160
// Names the animations the customer plays and how each is played
void Struct_80172180::fn_vt58() {
    unk3F8[0].unk14 = 2;
    unk3F8[0].unk28 = "Idle";
    unk3F8[1].unk14 = 2;
    unk3F8[1].unk28 = "Walk";
    unk3F8[2].unk14 = 8;
    unk3F8[2].unk28 = "Sit";
    unk3F8[2].unk20 = 0.25f;
    unk3F8[3].unk14 = 8;
    unk3F8[3].unk28 = "Order";
    unk3F8[3].unk20 = 0.25f;
    unk3F8[4].unk14 = 2;
    unk3F8[4].unk28 = "WaitOrder";
    unk3F8[5].unk14 = 2;
    unk3F8[5].unk28 = "WaitOrderSleepy";
    unk3F8[6].unk14 = 2;
    unk3F8[6].unk28 = "WaitFood";
    unk3F8[7].unk14 = 2;
    unk3F8[7].unk28 = "WaitFoodSleepy";
    unk3F8[8].unk14 = 8;
    unk3F8[8].unk28 = "No";
    unk3F8[8].unk20 = 0.25f;
    unk3F8[9].unk14 = 2;
    unk3F8[9].unk28 = "Eating";
    unk3F8[10].unk14 = 8;
    unk3F8[10].unk28 = "Stand";
    unk3F8[10].unk20 = 0.25f;
}

// The object's customer part (0 if it isn't a customer)
inline Struct_80172180* fn_toCustomer(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    if (o == 0) {
        return 0;
    }
    if ((unsigned int)o->fn_vt44() != 0x50) {
        return 0;
    }
    return static_cast<Struct_80172180*>(o->unk34);
}

// 0x801752DC
// Script: FF_Customer_ScriptStateEnable(on): puts the customer in the scripts' hands, or gives it
// back
int fn_801752DC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_80172180* p = fn_toCustomer(o);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(on, 0);
    if (on == 0) {
        if (p->unk39C == 1) {
            p->fn_8017266C(p->unk3B4, false);
        }
    } else {
        p->fn_8017266C(1, false);
    }
    return GM_OK;
}

// 0x801753E0
// Script: FF_Customer_GetManagerName(): the name of the manager the customer belongs to
int fn_801753E0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_80172180* p = fn_toCustomer(o);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushNewString(p->unk3B8);
    return GM_OK;
}

// 0x801754CC
// Script: FF_Customer_SetEatingTime(time): how long the customer takes over its food
int fn_801754CC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_80172180* p = fn_toCustomer(o);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(time, 0);
    p->unk3D4 = time;
    return GM_OK;
}

// Sends the customer in or out (fn_80173C88, inline here)
static inline void fn_moveCustomer(Struct_80172180* p, bool in) {
    p->unk3D0 = in;
    Struct_80021F3C* o = p->fn_object();
    Struct_80062440* waypoints = o->unk50->unk5C;
    if (waypoints != 0) {
        if (in) {
            Struct_80007C74 pos = o->unk6C->unk10.unk30;
            p->unk3CC = waypoints->fn_800626D4(&pos, 0, -1, true);
        } else {
            p->unk3CC = waypoints->fn_80062820(p->unk3EC);
        }
    }
    if (p->unk3D0) {
        p->fn_8017266C(3, false);
    } else {
        p->fn_8017266C(6, false);
    }
}

// The object's customer part (0 if it isn't a customer)
static inline Struct_80172180* fn_toCustomerObject(Struct_80021F3C* o) {
    if (o == 0) {
        return 0;
    }
    if ((unsigned int)o->fn_vt44() != 0x50) {
        return 0;
    }
    return static_cast<Struct_80172180*>(o->unk34);
}

// 0x801755DC
// Script: FF_Customer_StartMove(in): sends the customer in to a seat, or out (-1 if the scripts
// don't have it)
int fn_801755DC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_80172180* p = fn_toCustomerObject(o);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(in, 0);
    if (p->unk39C == 2) {
        a_thread->PushInt(-1);
    } else {
        if (in == 1) {
            fn_moveCustomer(p, true);
        } else {
            Struct_8016275C* mgr = p->fn_801759BC();
            if (mgr != 0) {
                mgr->fn_80164914(p->unk3C0, false);
            }
            fn_moveCustomer(p, false);
        }
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x80175824
// Script: FF_Customer_ForceSeated(): sits the customer at a free seat (-1 if the scripts don't
// have it, -2 if there's no seat)
int fn_80175824(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_80172180* p = fn_toCustomerObject(o);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    if (p->unk39C == 2) {
        a_thread->PushInt(-1);
    } else if (p->fn_80174C28()) {
        a_thread->PushInt(0);
    } else {
        a_thread->PushInt(-2);
    }
    return GM_OK;
}

// 0x8017598C
void fn_8017598C(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039D18C, 5);
}

// 0x801759BC
Struct_8016275C* Struct_80172180::fn_801759BC() {
    Struct_80021F3C* o = fn_getObject(unk3BC);
    if (o != 0) {
        return reinterpret_cast<Struct_8016275C*>(o->unk34);
    }
    return 0;
}

// The scripts' functions for the customer
gmFunctionEntry lbl_8039D18C[] = {
    {"FF_Customer_ScriptStateEnable", fn_801752DC},
    {"FF_Customer_GetManagerName", fn_801753E0},
    {"FF_Customer_SetEatingTime", fn_801754CC},
    {"FF_Customer_StartMove", fn_801755DC},
    {"FF_Customer_ForceSeated", fn_80175824},
};
