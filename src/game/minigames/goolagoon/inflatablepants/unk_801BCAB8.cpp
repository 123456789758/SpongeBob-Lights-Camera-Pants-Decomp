// Inflatable Pants: The manager's part: it scrolls the camera along the course and keeps it over
// the ground, lays out the nets and shows the ones near it, keeps the things in the way (bouncing,
// shaking, pausing with the game), and has its script functions. The file name and the names in it
// are made up.
#include "engine/util/unk_8005CC4C.h"
#include "game/system/unk_800CB2A0.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801BCAB8.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801B8A2C.h"
#include "game/objects/unk_80126BF0.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801C0A78.h"
#include "game/util/unk_8019B028.h"
#include "game/util/unk_8019C608.h"
#include "game/system/unk_800DA9D0.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/animation/unk_8001BDBC.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_8003CA18.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8005C3B0.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/world/unk_8006E550.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_8009D3A8.h"
#include "gmMachine.h"
#include "gmCallScript.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "engine/input/unk_8006FB30.h"
#include "game/system/unk_800DA790.h"
#include "game/unk_ids.h"
#include "gmVector3Lib.h"

extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* m, const void* tolerance);
}

extern gmType GM_VECTOR3;

const char* lbl_804E5CF8 = "m_pointAllocation";
const char* lbl_804E5CFC = "m_pointRegion";
const char* lbl_804E5D00 = "m_netObjectCount";
const char* lbl_804E5D04 = "m_netObjectName";
int lbl_804E5D08 = -1;

inline Struct_80007C74::Struct_80007C74() {}

// Whether the line from p along dir crosses the plane, and how far along
static inline bool fn_crosses(const Struct_80025034& plane, const Struct_80007C74& p,
                              const Struct_80007C74& dir, float* t) {
    float d = fn_dot(plane.unk0, dir);
    if (fabsf(d) < 1.0e-6f) {
        return false;
    }
    *t = -((fn_dot(plane.unk0, p) - plane.unkC) / d);
    return true;
}

extern Struct_8006FB30* lbl_804E675C;
extern gmFunctionEntry lbl_8039E158[];
extern const char* lbl_804E5CF8;

// 0x801BCAB8
Struct_801BCA70::Struct_801BCA70() : Struct_8002CE84(0, 4, 0) {
    unk28 = false;
    unkB0 = 3.4028235e38f;
    unk8C = 0;
    unk90 = 0;
    unk94 = 0;
    unkBC.unk0 = 0;
    unkB4.unk0 = 0;
    unkC0 = 0.0f;
    unkB8 = -1.0f;
    // (sic: the arguments are swapped, so nothing is cleared)
    memset(&unkC4, sizeof(unkC4), 0);
    memset(&unkC8, sizeof(unkC8), 0);
    memset(&unkCC, sizeof(unkCC), 0);
    unk98 = 0;
    unk9C = 0.0f;
    unkA0 = 9999.0f;
    unkA4 = 0.0f;
    unkA8 = 0.0f;
    unk54 = 1.0f;
    unk58 = false;
    unkD0 = 0;
    unkD4 = 0;
    unkE0 = 0;
    fn_801BF520();
}

// 0x801BCC38
Struct_801BCA70::~Struct_801BCA70() {
}

// 0x801BCD64
// Makes the minigame's part for o from its data
Struct_8002CE84* fn_801BCD64(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_801BCA70* p = (Struct_801BCA70*)fn_800959F4(sizeof(Struct_801BCA70), 0);
    new (p) Struct_801BCA70;
    p->fn_vt10(o);
    Struct_801BCA70_Data* d = static_cast<Struct_801BCA70_Data*>(data);
    p->unk8C = d->unk78;
    p->unk90 = d->unk7C;
    p->unk94 = d->unk80;
    p->unkC0 = d->unk84;
    p->unkC4 = fn_8019C75C(&d->unk88, 255);
    p->unkC8 = fn_8019C75C(&d->unk94, 255);
    p->unkCC = fn_8019C75C(&d->unkA0, 255);
    p->unk98 = d->unkAC;
    p->unk9C = d->unkB0;
    p->unkA0 = d->unkB4;
    p->unkA4 = d->unkB8;
    p->unkA8 = d->unkBC;
    p->unkAC = d->unkC0;
    p->unkD0 = d->unkC4;
    p->unkD4 = d->unkC8;
    fn_801C0260(lbl_804E6770);
    return p;
}

// 0x801BCECC
void Struct_801BCA70::fn_vt0C() {
    this->~Struct_801BCA70();
    fn_80095A24(this);
}

// 0x801BCF10
// The camera (0 if it isn't there)
Struct_80023FF8* Struct_801BCA70::fn_801BCF10() {
    if (unkB4.unk0 == 0) {
        if (Struct_80023F8C::unk4 != 0 && Struct_80023F8C::unk4->unk50 != 0) {
            Struct_80021F3C* o = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk98);
            if (o->fn_vt44() == 3) {
                unkB4 = o;
                return static_cast<Struct_80023FF8*>(o);
            }
        }
        return 0;
    }
    return static_cast<Struct_80023FF8*>(fn_getObject(unkB4));
}

// 0x801BCFD8
void Struct_801BCA70::fn_vt2C(float dt) {
    if (!unk58 && Struct_80023F8C::unk4->unk50 != 0) {
        fn_801BD7DC(false);
        fn_801BE408();
        fn_801BEB7C(dt);
        fn_801BD574(dt);
    }
}

// The part that moves o
static inline Struct_80031DC8* fn_moverFor(const Struct_80021F3C* o) {
    return o->unk28;
}

// Gives a stopped object back the way it was moving and animating
static inline void fn_restart(Struct_801BCA70_Saved& s) {
    Struct_80021F3C* o = fn_getObject(s.unk28);
    if (o != 0) {
        Struct_80031DC8* mover = fn_moverFor(o);
        Struct_8001CAB8* anim = o->unk30 != 0 ? o->unk30->unkB0 : 0;
        if (mover != 0) {
            mover->fn_vt54(s.unk2C);
            if (mover->fn_vt4C() == 1) {
                Struct_8003D0B4* body = static_cast<Struct_8003D0B4*>(mover);
                body->fn_vt98(&s.unk0);
                body->fn_vt90(0.0f, &s.unkC);
                Struct_80007C74 spin = s.unk18;
                spin *= 57.295776f;
                body->fn_vt84(0.0f, &spin);
            }
        }
        if (anim != 0) {
            anim->fn_8001D71C(s.unk24);
        }
    }
}

// 0x801BD050
// Stops or restarts the game
void Struct_801BCA70::fn_801BD050(bool pause) {
    if (unk58 == pause) {
        return;
    }
    unk58 = pause;
    if (pause) {
        int i;
        for (i = 0; i < unk3C.unk4; i++) {
            fn_801BD2CC(unk3C.unk0[i]);
        }
        for (i = 0; i < unk6C.unk4; i++) {
            fn_801BD2CC(unk6C.unk0[i]);
        }
        Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
        if (world != 0) {
            for (i = 0; i < world->unk18C.unk4; i++) {
                if (world->fn_players()[i].unk0 != 0) {
                    fn_801BD2CC(world->fn_players()[i]);
                }
            }
        }
    } else {
        for (unsigned int i = 0; i < unk5C.unk4; i++) {
            fn_restart(unk5C.unk0[i]);
        }
        unk5C.fn_resize(0);
    }
}

// 0x801BD2CC
// Stops h, keeping how it was moving
void Struct_801BCA70::fn_801BD2CC(Struct_80026CAC h) {
    Struct_80021F3C* o = fn_getObject(h);
    if (o == 0) {
        return;
    }
    Struct_80031DC8* mover;
    Struct_8001CAB8* anim;
    mover = o->unk28;
    if (o->unk30 != 0) {
        anim = o->unk30->unkB0;
    } else {
        anim = 0;
    }
    Struct_801BCA70_Saved s;
    s.unk28 = h;
    if (mover != 0) {
        s.unk2C = mover->fn_vt50();
        mover->fn_vt54(0);
        if (mover->fn_vt4C() == 1) {
            Struct_8003D0B4* body = static_cast<Struct_8003D0B4*>(mover);
            s.unk0 = body->unkF0;
            s.unkC = *body->fn_vt8C();
            s.unk18 = body->fn_vt80();
            body->fn_vt98(&lbl_804C0F60);
            body->fn_vt90(0.0f, &lbl_804C0F60);
            body->fn_vt84(0.0f, &lbl_804C0F60);
        }
    }
    if (anim != 0) {
        s.unk24 = anim->unkD4;
        anim->fn_8001D71C(0.0f);
    }
    unk5C.fn_80009A94(s);
}

// 0x801BD574
// Scrolls the camera on by dt, keeping its height over the ground
void Struct_801BCA70::fn_801BD574(float dt) {
    Struct_80023FF8* camera = fn_801BCF10();
    if (camera == 0 || camera->unk28 == 0 || camera->unk28->fn_vt4C() != 1) {
        return;
    }
    Struct_80031DC8_Matrix m = camera->unk6C->unk10;
    float x = m.pos.x;
    float y = m.pos.y;
    float z = m.pos.z;
    if (unkB8 < 0.0f) {
        unkB8 = y - fn_801BF47C(x, z);
    } else {
        y = unkB8 + fn_801BF47C(x, z);
        if (x < unkA0) {
            x += dt * (unk9C * unk54);
        }
        m.pos.x = x;
        m.pos.y = y;
        m.pos.z = z;
        m.flags &= ~0x20000;
        RwFrameTransform(camera->unk6C, &m, 0);
    }
    fn_801BF520();
}

// 0x801BD7DC
// Moves what follows the camera, tells the nets' pieces their region, and shows the nets near it
void Struct_801BCA70::fn_801BD7DC(bool force) {
    Struct_80021F3C* follower = fn_getObject(unkBC);
    if (follower == 0) {
        return;
    }
    Struct_8010BFDC* view = lbl_804E6A20->fn_first();
    Struct_80023FF8* camera = view != 0 ? view->fn_8010C1A0() : 0;
    if (camera == 0) {
        return;
    }
    Struct_80031DC8_Matrix m = follower->unk6C->unk10;
    float x = camera->unk6C->unk10.pos.x;
    Struct_80007C74 pos(m.pos);
    if (pos.x == x && !force) {
        return;
    }
    pos.x = x;
    m.pos.x = pos.x;
    m.pos.y = pos.y;
    m.pos.z = pos.z;
    RwMatrixOptimize(&m, 0);
    m.flags &= ~0x20000;
    RwFrameTransform(follower->unk6C, &m, 0);

    bool found = false;
    for (unsigned int i = unkE0; i < unk7C.unk4; i++) {
        Struct_801BC324_Gate& net = unk7C[i];
        int region = fn_801BDB98(net.unk0.x - x);
        for (unsigned int j = 0; j < net.unk14.unk4; j++) {
            const Struct_801BC760_Point& hole = net.unk14.unk0[j];
            Struct_80021F3C* piece = fn_getObject(hole.unk14);
            if (piece != 0 && piece->unk38 != 0) {
                if (region >= 1) {
                    piece->fn_80022D64()->fn_80047530(lbl_804E5CF8, 3);
                } else if (region == 0) {
                    piece->fn_80022D64()->fn_80047530(lbl_804E5CF8, 2);
                } else if (region <= -1) {
                    piece->fn_80022D64()->fn_80047530(lbl_804E5CF8, 1);
                }
            }
        }
        Struct_80021F3C* counter = fn_getObject(net.unk28);
        if (counter != 0) {
            gmMachine* machine = lbl_804E6770;
            bool changed = true;
            gmVariable v = counter->fn_80022D64()->unk18.Get(machine, lbl_804E5CFC);
            if (v.m_type == GM_INT) {
                changed = v.m_value.m_int != region;
            }
            if (changed) {
                counter->fn_80022D64()->fn_80047530(lbl_804E5CFC, region);
                if (labs(region) <= 4) {
                    fn_801C080C(counter, "OnPointRegionChanged", region);
                }
            }
        }
        if (!unk28) {
            if (labs(region) <= 3) {
                fn_801BEEE4(net, true);
                if (!found) {
                    unkE0 = i;
                    found = true;
                }
            } else {
                if (found) {
                    break;
                }
                fn_801BEEE4(net, false);
            }
        }
    }
}

// 0x801BDB98
// Which region dx across from the camera is in (0 the middle one)
int Struct_801BCA70::fn_801BDB98(float dx) {
    float f = dx / (unkC0 / 6.0f);
    if (f > 0.0f) {
        return floorf((1.0f + f) / 2.0f);
    }
    return ceilf((f - 1.0f) / 2.0f);
}

// 0x801BDC1C
// Finds what follows the camera, the start and the finish
bool Struct_801BCA70::fn_vt14() {
    if (unk94 != 0) {
        Struct_80021F3C* o = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk94);
        if (o != 0) {
            unkBC = o->unk58;
        }
    }
    if (unkD0 != 0) {
        Struct_80021F3C* o = lbl_804E67C8->fn_8005E4E0(unkD0);
        if (o != 0) {
            unkD8 = o->unk58;
        }
    }
    if (unkD4 != 0) {
        Struct_80021F3C* o = lbl_804E67C8->fn_8005E4E0(unkD4);
        if (o != 0) {
            unkDC = o->unk58;
        }
    }
    return true;
}

// 0x801BDCB8
void Struct_801BCA70::fn_vt18() {
}

// The world o is in
static inline Struct_8005DF84* fn_levelOf(Struct_80021F3C* o) {
    return o->unk50;
}

// The name of the room o is in
static inline const char* fn_roomNameOf(Struct_80021F3C* o) {
    return o->unk60[0]->unk2C->unk8;
}

// 0x801BDCBC
// Makes a net of count pieces at pos, height above the ground and gap apart; returns its counter
Struct_80021F3C* Struct_801BCA70::fn_801BDCBC(float height, float gap, const Struct_80007C74* pos,
                                              int count, const char* name) {
    float y, z, x;
    x = pos->x;
    z = pos->z;
    y = height + fn_801BF47C(x, z);
    const char* room = fn_roomNameOf(Struct_80023F8C::unk4);
    Struct_8005DF84* level = fn_levelOf(Struct_80023F8C::unk4);
    if (name == 0) {
        name = unk8C;
    }
    if (name == 0 || strlen(name) == 0) {
        return 0;
    }
    if (level != 0 && unk90 != 0 && name != 0 && room != 0) {
        Struct_80021F3C* top = level->fn_vt48(unk90, 0, room, true);
        Struct_80021F3C* counter = 0;
        if (top != 0) {
            Struct_8002CF54* c = top->fn_80022E30()->fn_80023FC0();
            while (c != 0 && c->fn_80023F9C() != 0 && c->fn_80023F9C()->fn_vt44() != 4) {
                c = c->fn_80023FAC();
            }
            counter = c != 0 ? c->fn_80023F9C() : 0;

            Struct_80007C74 offset(0.0f, 0.0f, 0.0f);
            if (counter != 0) {
                offset = counter->unk6C->unk10.pos;
            }
            Struct_80031DC8_Matrix m = top->unk6C->unk10;
            m.pos.x = x;
            m.pos.y = y;
            m.pos.z = z;
            level->fn_8005F8B8(top, Struct_80023F8C::unk4->unk60[0], &m);
            if (counter != 0) {
                m.pos.x = x + offset.x;
                m.pos.y = y + offset.y;
                m.pos.z = z + offset.z;
                level->fn_8005F8B8(counter, Struct_80023F8C::unk4->unk60[0], &m);
            }

            Struct_801BC324_Gate net;
            net.unk24 = top->unk58;
            net.unk0.x = x;
            net.unk0.y = y;
            net.unk0.z = z;
            net.unkC = gap;
            // Makes room for count
            net.unk14.fn_resize(count);
            net.unk14.fn_resize(0);
            net.unk2C = true;
            net.unk10 = height;
            if (counter != 0) {
                net.unk28 = counter->unk58;
                counter->fn_80022D64()->fn_80047530(lbl_804E5D00, count);
            }
            for (int i = 0; i < count; i++) {
                Struct_80021F3C* piece = level->fn_vt48(name, 0, room, true);
                if (piece != 0) {
                    if (counter != 0) {
                        Struct_8009A2A8 key(fn_801BE394(i));
                        counter->fn_80022D64()
                            ->fn_800475AC(key.fn_80069074(), piece->unk48.fn_80069074());
                    }
                    float h = fn_801BE368(piece);
                    y -= h;
                    unk6C.fn_80009A94(piece->unk58);
                    if (level != 0) {
                        m = piece->unk6C->unk10;
                        m.pos.x = x;
                        m.pos.y = y;
                        m.pos.z = z;
                        level->fn_8005F8B8(piece, Struct_80023F8C::unk4->unk60[0], &m);
                    }
                    Struct_801BC760_Point hole;
                    hole.unk14 = piece->unk58;
                    hole.unk0.x = x;
                    hole.unk0.y = y;
                    hole.unk0.z = z;
                    hole.unkC = h;
                    hole.unk10 = 0.0f;
                    net.unk14.fn_80009A94(hole);
                }
                y -= gap;
            }
            unk7C.fn_add(net);
            fn_801BEEE4(net, unk28);
        }
        return counter;
    }
    return 0;
}

// 0x801BE368
// How tall o's collision is (0 if it has none)
float fn_801BE368(Struct_80021F3C* o) {
    float height = 0.0f;
    if (o->unk2C != 0 && o->unk2C->unk14 != 0) {
        height = 2.0f * o->unk2C->unk14->unk3C.y;
    }
    return height;
}

// 0x801BE394
// The name of the i'th net's entry in its counter
Struct_8009A2A8 fn_801BE394(int i) {
    Struct_8009A2A8 s;
    s.fn_8009B4D8("%s%d", lbl_804E5D04, i);
    return s;
}

// Which side of the plane p is on: 1 in front, 2 behind, 0 on it
static inline int fn_side(const Struct_80025034& plane, const Struct_80007C74& p) {
    float d = fn_dot(plane.unk0, p) - plane.unkC;
    if (d > 1.0e-6f) {
        return 1;
    }
    if (d < -1.0e-6f) {
        return 2;
    }
    return 0;
}

// Has world remove o at the end of the frame
static inline void fn_discard(Struct_8005DF84* world, Struct_80021F3C* o) {
    Struct_80026CAC h = o;
    if (world->unk100.fn_find(h) == -1) {
        world->unk100.fn_80009A94(h);
    }
}

// 0x801BE408
// Removes the things in the way that have left the screen, and calls the bouncing ones
void Struct_801BCA70::fn_801BE408() {
    Struct_80023FF8* camera = fn_801BCF10();
    Struct_8005DF84* world = lbl_804E67C8;
    if (camera == 0 || world == 0) {
        return;
    }
    Struct_80025034 plane;
    camera->fn_80025034(2, &plane);
    unsigned int i;
    for (i = 0; i < unk3C.unk4;) {
        Struct_80021F3C* o = fn_getObject(unk3C.unk0[i]);
        if (o != 0 && o->unk38 != 0) {
            Struct_80007C74 pos(o->unk6C->unk10.pos);
            if (o->unk38->unk30 != world->unk8 &&
                fn_side(plane, pos + Struct_80007C74(1.0f, 0.0f, 0.0f)) == 1) {
                unk3C.fn_removeAt(i);
                fn_discard(lbl_804E67C8, o);
                continue;
            }
        }
        i++;
    }
    for (i = 0; i < unk2C.unk4;) {
        Struct_801BCA70_Bounce& b = unk2C.unk0[i];
        Struct_80021F3C* o = fn_getObject(b.unk0);
        if (o == 0) {
            unk2C.fn_removeAt(i);
        } else {
            float speed = static_cast<Struct_8003D0B4*>(o->unk28)->fn_vt8C()->y;
            if (b.unk4 < 0.0f && speed >= 0.0f) {
                fn_800DA790(o, "OnBounce");
            }
            b.unk4 = speed;
            i++;
        }
    }
}

// 0x801BE7B8
// Puts o in the way (bouncing it off the screen's edge if bounce)
void Struct_801BCA70::fn_801BE7B8(Struct_80021F3C* o, bool bounce) {
    unk3C.fn_80009A94(o->unk58);
    if (bounce) {
        unk2C.fn_80009A94(Struct_801BCA70_Bounce(o->unk58, 0.0f));
    }
    if (unk58) {
        fn_801BD2CC(o->unk58);
    }
}

// 0x801BE8B4
// Puts a tumbleweed in just past the screen's edge, height above the ground (anywhere if below 0)
void Struct_801BCA70::fn_801BE8B4(float height, Struct_80021F3C* o) {
    if (o == 0) {
        return;
    }
    fn_801BE7B8(o, false);
    Struct_8005DF84* world = lbl_804E67C8;
    Struct_80023FF8* camera = fn_801BCF10();
    if (world != 0 && camera != 0) {
        Struct_80031DC8_Matrix m = o->unk6C->unk10;
        float x = m.pos.x;
        float y = m.pos.y;
        float z = m.pos.z;
        Struct_80025034 plane;
        camera->fn_80025034(3, &plane);
        float t;
        if (fn_crosses(plane, Struct_80007C74(x, y, z), Struct_80007C74(1.0f, 0.0f, 0.0f), &t)) {
            x += t;
            float radius = fn_8019B5D4(o);
            x += 1.0f + radius;
            if (height >= 0.0f) {
                y = radius + (height + fn_801BF47C(x, z));
            }
            m.pos.x = x;
            m.pos.y = y;
            m.pos.z = 0.0f;
            world->fn_8005F8B8(o, o->unk60[0], &m);
        }
    }
}

// 0x801BEB7C
// Steps the shaking things on by dt, forgetting those that have stopped
void Struct_801BCA70::fn_801BEB7C(float dt) {
    Struct_801BCA70_Shake_Node* n = unk4C.unk0;
    while (n != 0) {
        if (fn_801BEDF0(dt, n)) {
            fn_nextShake(n);
        } else {
            Struct_801BCA70_Shake_Node* dead = n;
            if (dead != 0) {
                fn_nextShake(n);
                unk4C.fn_remove(dead);
            }
        }
    }
}

static inline void fn_setPhase(Struct_8001C9D4& s, float p) {
    if (s.unk4 != 0) {
        s.unk4->fn_setPhase(p);
    }
}

// 0x801BEC58
// Shakes other (a three-way animated object), hit at speed
void Struct_801BCA70::fn_801BEC58(float speed, Struct_80021F3C* other) {
    if (other->fn_vt44() != 0x40) {
        return;
    }
    Struct_80126BF0* blend = static_cast<Struct_80126BF0*>(other->unk34);
    if (blend == 0) {
        return;
    }
    Struct_801BCA70_Shake_Node* n = unk4C.unk0;
    while (n != 0) {
        if (n->unk8 == other->unk58) {
            break;
        }
        fn_nextShake(n);
    }
    float time = blend->unk10C[1].unk0 != 0 ? blend->unk10C[1].unk0->unk8 : 0.0f;
    if (n != 0) {
        n->unk0 = speed;
        n->unk4 = time;
        if (blend->unk10C[1].unk4 != 0) {
            fn_setPhase(blend->unk10C[1], 0.0f);
        }
        fn_801BEDF0(0.0f, n);
    } else {
        Struct_801BCA70_Shake shake;
        shake.unk8 = other->unk58;
        shake.unk0 = speed;
        shake.unk4 = time;
        unk4C.fn_add(shake);
        fn_801BEDF0(0.0f, &shake);
    }
}

// 0x801BEDF0
// Steps one shake on by dt (false once it's over)
bool Struct_801BCA70::fn_801BEDF0(float dt, Struct_801BCA70_Shake* s) {
    Struct_80021F3C* o = fn_getObject(s->unk8);
    if (o == 0 || o->fn_vt44() != 0x40 || o->unk34 == 0) {
        return false;
    }
    Struct_80126BF0* blend = static_cast<Struct_80126BF0*>(o->unk34);
    s->unk4 -= dt;
    if (s->unk4 < 0.0f) {
        blend->fn_8012702C(1.0f, -1.0f, -1.0f);
        return false;
    }
    blend->fn_8012702C(-1.0f, 1.0f, -1.0f);
    return true;
}

// Turns a part off (or back on)
static inline void fn_setOff(Struct_8002CE84* part, bool off) {
    if (off) {
        part->unk24 |= 8;
    } else {
        part->unk24 &= ~8;
    }
}

// The object of a hole's piece
static inline Struct_80021F3C* fn_pieceOf(const Struct_801BC760_Point& hole) {
    return fn_getObject(hole.unk14);
}

// 0x801BEEE4
// Shows or hides a net: its pieces, its counter and its top
void Struct_801BCA70::fn_801BEEE4(Struct_801BC324_Gate& net, bool show) {
    if (show == net.unk2C) {
        return;
    }
    for (unsigned int i = 0; i < net.unk14.unk4; i++) {
        const Struct_801BC760_Point& hole = net.unk14.unk0[i];
        Struct_80021F3C* piece = fn_pieceOf(hole);
        if (piece->unk34 != 0) {
            fn_setOff(piece->unk34, !show);
        }
        fn_setOff(piece->unk38, !show);
        piece->unk38->fn_80023FD4(show);
        piece->unk2C->fn_vt20(show);
    }
    Struct_80021F3C* counter = fn_getObject(net.unk28);
    if (counter->unk2C != 0) {
        counter->unk2C->fn_vt20(show);
    }
    Struct_80021F3C* top = fn_getObject(net.unk24);
    top->unk38->fn_80023FD4(show);
    net.unk2C = show;
}

// The player a handle is for (0 if it's gone)
static inline Struct_801B8A2C* fn_playerOf(const Struct_80026CAC& handle) {
    Struct_80026CAC h(handle);
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0) {
        return static_cast<Struct_801B8A2C*>(o);
    }
    return 0;
}

// Whether the scripts move every player
static inline bool fn_allScripted(Struct_800CB2A0* world) {
    for (int i = 0; i < world->unk18C.unk4; i++) {
        if (world->fn_players()[i].unk0 != 0) {
            if (!fn_playerOf(world->fn_players()[i])->fn_801B9054()->unk689) {
                return false;
            }
        }
    }
    return true;
}

// Shows or hides every net, if that's a change
static inline void fn_setNets(Struct_801BCA70* g, bool show) {
    if (show != g->unk28) {
        g->unk28 = show;
        g->unkE0 = 0;
        for (unsigned int i = 0; i < g->unk7C.unk4; i++) {
            g->fn_801BEEE4(g->unk7C.unk0[i], show);
        }
        g->fn_801BD7DC(true);
    }
}

// 0x801BF0A8
// Shows every net once every player is moved by the scripts
void Struct_801BCA70::fn_801BF0A8() {
    fn_setNets(this, fn_allScripted(static_cast<Struct_800CB2A0*>(lbl_804E67C8)));
}

// 0x801BF344
// One of the camera's planes (kept for the frame)
Struct_8000DCDC Struct_801BCA70::fn_801BF344(int side) {
    Struct_8000DCDC& plane = unkE4[side];
    if (fn_isZero(plane.unk0)) {
        fn_801BCF10()->fn_80025034(side, reinterpret_cast<Struct_80025034*>(&plane));
    }
    return plane;
}

// 0x801BF47C
// The ground's height at (x, z), the same everywhere past unkAC
float Struct_801BCA70::fn_801BF47C(float x, float z) {
    if (3.4028235e38f == unkB0) {
        unkB0 = fn_8019C608(Struct_80023F8C::unk4, unkAC, 0.0f, 0.0f);
    }
    if (x >= unkAC) {
        return unkB0;
    }
    return fn_8019C608(Struct_80023F8C::unk4, x, z, 0.0f);
}

// 0x801BF520
// Forgets the kept planes
void Struct_801BCA70::fn_801BF520() {
    for (int i = 0; i < 6; i++) {
        unkE4[i].unk0.x = 0.0f;
        unkE4[i].unk0.y = 0.0f;
        unkE4[i].unk0.z = 0.0f;
        unkE4[i].unkC = 0.0f;
    }
}

// The minigame's part of the script thread's object (0 if it isn't the minigame)
static inline Struct_801BCA70* fn_gameOf(gmThread* a_thread) {
    Struct_80021F3C* o = static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks());
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x60) {
        return 0;
    }
    return static_cast<Struct_801BCA70*>(o->unk34);
}

// Param i as a float (false if it isn't a number)
static inline bool fn_numberParam(gmThread* a_thread, int i, float& out) {
    if (a_thread->ParamType(i) == GM_INT) {
        out = static_cast<float>(a_thread->Param(i).m_value.m_int);
        return true;
    }
    if (a_thread->ParamType(i) == GM_FLOAT) {
        out = a_thread->Param(i).m_value.m_float;
        return true;
    }
    return false;
}

// Pushes o's script object
static inline void fn_pushObject(gmThread* a_thread, Struct_80021F3C* o) {
    a_thread->PushUser(o->fn_80022D64()->fn_8004724C());
}

// 0x801BF588
// Scripts: makes a net (position, height, pieces, gap, and the pieces' name); returns its counter
int fn_801BF588(gmThread* a_thread) {
    Struct_801BCA70* game = fn_gameOf(a_thread);
    if (game == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(4);
    GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, pos, 0);
    float height;
    if (!fn_numberParam(a_thread, 1, height)) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(count, 2);
    float gap = 0.0f;
    if (!fn_numberParam(a_thread, 3, gap)) {
        return GM_EXCEPTION;
    }
    const char* name = 0;
    if (a_thread->GetNumParams() > 4) {
        GM_CHECK_STRING_PARAM(given, 4);
        name = given;
    }
    Struct_80021F3C* counter = game->fn_801BDCBC(height, gap, pos, count, name);
    if (counter != 0) {
        fn_pushObject(a_thread, counter);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801BF7D8
// Scripts: how many pieces the trigger's net has
int fn_801BF7D8(gmThread* a_thread) {
    Struct_801BCA70* game = fn_gameOf(a_thread);
    if (game == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, trigger, 0);
    if (trigger != 0) {
        int count = trigger->unk24->fn_80047610(lbl_804E5D00, lbl_804E5D08);
        if (count >= 0) {
            a_thread->PushInt(count);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801BF90C
// Scripts: the i'th piece of the trigger's net
int fn_801BF90C(gmThread* a_thread) {
    Struct_801BCA70* game = fn_gameOf(a_thread);
    if (game == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, trigger, 0);
    GM_CHECK_INT_PARAM(index, 1);
    if (trigger != 0) {
        Struct_8009A2A8 key(fn_801BE394(index));
        const char* name = trigger->unk24->fn_800476D4(key.fn_80069074(), 0);
        Struct_8005DF84* level = game->Struct_80023F8C::unk4->unk50;
        if (name != 0) {
            if (level != 0) {
                Struct_80021F3C* piece = level->fn_8005E4E0(name);
                if (piece != 0) {
                    fn_pushObject(a_thread, piece);
                    return GM_OK;
                }
            }
        }
    }
    return GM_EXCEPTION;
}

// 0x801BFACC
// Scripts: how tall an object is
int fn_801BFACC(gmThread* a_thread) {
    Struct_801BCA70* game = fn_gameOf(a_thread);
    if (game == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 0);
    if (o != 0) {
        a_thread->PushFloat(fn_801BE368(o));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801BFC0C
// Scripts: puts a tumbleweed in just past the screen's edge
int fn_801BFC0C(gmThread* a_thread) {
    Struct_801BCA70* game = fn_gameOf(a_thread);
    if (game == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 0);
    float height = -1.0f;
    if (a_thread->GetNumParams() > 1) {
        GM_CHECK_FLOAT_PARAM(given, 1);
        height = given;
    }
    if (o != 0) {
        Struct_80030D80* c = o->unk2C;
        if (c == 0 || c->unk14 == 0 || c->unk14->unk48 != 0) {
            return GM_EXCEPTION;
        }
        game->fn_801BE8B4(height, o);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801BFD88
// Scripts: puts an object in the way
int fn_801BFD88(gmThread* a_thread) {
    Struct_801BCA70* game = fn_gameOf(a_thread);
    if (game == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 0);
    if (o != 0) {
        bool bounce = false;
        if (a_thread->GetNumParams() > 1) {
            GM_CHECK_INT_PARAM(given, 1);
            bounce = given != 0;
        }
        game->fn_801BE7B8(o, bounce);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801BFEA8
// Scripts: sets the scroll speed's multiplier
int fn_801BFEA8(gmThread* a_thread) {
    Struct_801BCA70* game = fn_gameOf(a_thread);
    if (game == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(scale, 0);
    game->unk54 = scale;
    return GM_OK;
}

// 0x801BFFB8
// Scripts: starts or stops the minigame
int fn_801BFFB8(gmThread* a_thread) {
    Struct_801BCA70* game = fn_gameOf(a_thread);
    if (game == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(value, 0);
    game->fn_801BD050(value != 0);
    return GM_OK;
}

// 0x801C009C
// Scripts: how far along from the start to the finish a point is (0 to 1)
int fn_801C009C(gmThread* a_thread) {
    Struct_801BCA70* game = fn_gameOf(a_thread);
    if (game == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, v, 0);
    Struct_80021F3C* a = fn_findObject(game->unkD8);
    Struct_80021F3C* b = fn_getObject(game->unkDC);
    if (a != 0 && b != 0) {
        Struct_80007C74 start(a->unk6C->unk10.pos);
        Struct_80007C74 end(b->unk6C->unk10.pos);
        float x0 = start.x;
        float x1 = end.x;
        if (x1 > x0) {
            a_thread->PushFloat(fn_clamp((v->x - x0) / (x1 - x0), 0.0f, 1.0f));
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

gmFunctionEntry lbl_8039E158[] = {
    {"IP_CreateNetWithConfiguration", fn_801BF588},
    {"IP_GetNetCountFromTrigger", fn_801BF7D8},
    {"IP_GetNetFromTrigger", fn_801BF90C},
    {"IP_GetNetHeight", fn_801BFACC},
    {"IP_RegisterTumbleweed", fn_801BFC0C},
    {"IP_RegisterCollisionEntity", fn_801BFD88},
    {"IP_SetScrollSpeedMultiplier", fn_801BFEA8},
    {"IP_Pause", fn_801BFFB8},
    {"IP_GetProportionAlongCourse", fn_801C009C},
};

// 0x801C0260
// Registers the minigame's script functions
void fn_801C0260(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039E158, 9);
}
