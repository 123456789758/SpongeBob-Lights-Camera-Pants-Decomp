// Mother of Pearl: The Clamu's mode part: it jumps the Clamu around the arena, has it spit pearls
// (one at a time or several in a row), rolls the pearls along the floor and bounces them off the
// barrier, the players and each other, and tells the object's script what happened. Then the
// scripts' functions for it. The file name and the names in it are made up.
#include "game/system/unk_800CB2A0.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/minigames/bonus/motherofpearl/unk_8024E2E4.h"
#include "game/minigames/bonus/motherofpearl/unk_8024E434.h"
#include "game/minigames/bonus/motherofpearl/unk_80244088.h"
#include "game/minigames/jellyfishfields/jellyfishswish/unk_8024A39C.h"
#include "game/unk_ids.h"
#include "engine/animation/unk_8001BE4C.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_8003CA18.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/camera/unk_8004FA34.h"
#include "engine/world/unk_8006E550.h"
#include "engine/math/unk_80007C74.h"
#include "engine/math/unk_80093884.h"
#include "engine/memory/unk_8009597C.h"
#include "gmVector3Lib.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"

int gmRandomInt(int a_min, int a_max);
// Shakes what's near center (in another unit)
void fn_800A14B0(const Struct_80007C74* center, int x, float radius);

// The previous unit's script functions for the clam's object (registered here)
extern gmFunctionEntry lbl_803A05F8[];

inline Struct_80007C74::Struct_80007C74() {}

// The value the jump angles are filled with before they're shuffled
float lbl_804E5FE8 = -1.0f;

// The blend's phase (0 if there is none)
static inline float fn_phaseOf(Struct_8001E37C* blend) {
    return blend != 0 ? blend->fn_phase() : 0.0f;
}

// Makes m the identity
static inline void fn_setIdentity(RwMatrixTag* m) {
    m->flags = 0;
    m->right.x = 1.0f;
    m->up.x = 0.0f;
    m->at.x = 0.0f;
    m->pos.x = 0.0f;
    m->right.y = 0.0f;
    m->up.y = 1.0f;
    m->at.y = 0.0f;
    m->pos.y = 0.0f;
    m->right.z = 0.0f;
    m->up.z = 0.0f;
    m->at.z = 1.0f;
    m->pos.z = 0.0f;
    m->flags = m->pad1 = m->pad2 = m->pad3 = 0;
}

// The player's part of the object h is a handle to
static inline Struct_80244088* fn_playerPart(const Struct_80026CAC& h) {
    return static_cast<Struct_80244088*>(fn_getObject(h)->unk34);
}

// The script object of o
static inline gmUserObject* fn_scriptObject(Struct_80021F3C* o) {
    return o->fn_80022D64()->fn_8004724C();
}

// The Clamu part of the object the script function was called on (0 if it isn't a Clamu)
static inline Struct_8024E434* fn_clamu(Struct_80021F3C* o) {
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x7F) {
        return 0;
    }
    return static_cast<Struct_8024E434*>(o->unk34);
}

// 0x8024E434
// Puts the pearls' collision corners around the arena and shuffles the jump angles
Struct_8024E434::Struct_8024E434()
    : unk1A0(0.0f), unk1A4(0.0f), unk1A8(0.0f), unk1AC(0.0f), unk1B0(0.0f), unk1B4(0),
      unk1B8(0), unk1BC(0.0f), unk1C0(0.0f), unk1C4(0.0f), unk1C8(0.0f), unk1CC(0.0f),
      unk1D0(0.0f), unk1D4(0.0f), unk1D8(0.0f), unk1DC(0.0f), unk1E0(0.0f), unk1E4(0.0f),
      unk1E8(0.0f), unk1EC(0.0f), unk1F0(0.0f), unk1F4(0.0f), unk1F8(0.0f), unk1FC(0.0f),
      unk200(0.0f), unk204(0.0f), unk208(""), unk20C(""), unk210(0.0f), unk214(0.0f) {
    unk34.unk1C = fn_8024EBBC;
    unk34.unk20 = fn_8024EC48;
    unk34.unk24 = reinterpret_cast<Struct_8001D32C*>(this);
    unk34.fn_8001CC84();

    unk248.x = 0.0f;
    unk248.y = 0.0f;
    unk248.z = 0.0f;
    unk258 = false;
    unk25C = 0.0f;
    unk264 = 0.0f;
    unk268 = 0.0f;
    unk274 = 0;
    unk27C = false;
    unk278 = 0;
    unk228[0].unk0 = 0.0f;
    unk228[0].unk4 = -5.0f;
    unk228[1].unk0 = 5.0f;
    unk228[1].unk4 = 0.0f;
    unk228[2].unk0 = 0.0f;
    unk228[2].unk4 = 5.0f;
    unk228[3].unk0 = -5.0f;
    unk228[3].unk4 = 0.0f;
    unk284 = false;
    unk288 = 0.0f;
    unk28C = 0.0f;
    unk290 = false;
    unk291 = false;
    unk294 = 0.0f;
    unk270 = true;
    unk271 = false;
    unk298 = 0;
    unk29C.x = 0.0f;
    unk29C.y = 0.0f;
    unk29C.z = 0.0f;

    for (int i = 0; i < 100; i++) {
        unk2A8.fn_80009A94(lbl_804E5FE8);
    }
    float angle = 0.0f;
    for (int n = 0; n < 100;) {
        int j = gmRandomInt(0, 100);
        while (unk2A8.unk0[j] == -1.0f) {
            unk2A8.unk0[j] = angle;
            angle += 0.02f * 3.1415927f;
            n++;
        }
    }
    unk2B8 = 0.0f;
    unk2BC = 1.8f;
    unk2C0 = 0;
}

// 0x8024E6DC
Struct_8024E434::~Struct_8024E434() {
    fn_8024F810();
}

// 0x8024E77C
// Makes the Clamu part from its data
Struct_8024E434* fn_8024E77C(Struct_8024E2E4* o, Struct_8024E77C_Data* data) {
    Struct_8024E434* p = (Struct_8024E434*)fn_800959F4(sizeof(Struct_8024E434), 0);
    new (p) Struct_8024E434;
    p->fn_vt10(o);
    p->unk1A0 = data->unk7C;
    p->unk1A8 = data->unk80;
    p->unk1DC = data->unk84;
    p->unk1E0 = data->unk88;
    p->unk214 = data->unk8C;
    p->unk1AC = p->unk260 = p->unk254 = data->unk90;
    p->unk1B0 = p->unk26C = data->unk94;
    p->unk1B4 = data->unk98;
    p->unk1B8 = data->unk9C;
    p->unk1BC = p->unk280 = data->unk90;
    p->unk1C0 = data->unkA4;
    p->unk1EC = data->unkA8;
    p->unk1F0 = data->unkAC;
    p->unk1F4 = data->unkB0;
    p->unk1FC = data->unkB4;
    p->unk200 = data->unkB8_pad;
    p->unk1C4 = p->unk294 = data->unkBC;
    p->unk1C8 = data->unkC0;
    p->unk1CC = data->unkC4;
    p->unk1D0 = data->unkC8;
    p->unk1D4 = data->unkCC;
    p->unk1E4 = data->unkD0;
    p->unk1E8 = data->unkD4;
    p->unk1A4 = data->unkD8;
    p->unk1F8 = data->unkDC;
    p->unk210 = data->unkE0;
    p->unk298 = data->unkE4;
    p->unk208 = data->unkE8;
    p->unk20C = data->unkEC;
    p->unk1D8 = 1.0f / p->unk1B0;
    p->unk248 = Struct_80007C74(0.0f, p->unk1C0, 0.0f);
    p->unk204 = 1.5f * p->unk1FC;
    p->fn_8024EA74(0);
    fn_80253810(lbl_804E6770);
    fn_80126E24(p, data);
    return p;
}

// 0x8024E93C
void Struct_8024E434::fn_vt0C() {
    this->~Struct_8024E434();
    fn_80095A24(this);
}

// 0x8024E980
// Switches it on, and notes the object's scale
bool Struct_8024E434::fn_vt14() {
    Struct_80126BF0::fn_vt14();
    if (Struct_80023F8C::unk4 != 0 && Struct_80023F8C::unk4->unk30 != 0) {
        Struct_80023F8C::unk4->unk30->unkB0 = &unk34;
    }
    Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->unk6C->unk10;
    fn_80094F10(&m, &unk29C);
    return true;
}

// 0x8024EA74
// Switches between waiting (0) and playing (1)
inline void Struct_8024E434::fn_8024EA74(int state) {
    if (state != unk2C4) {
        switch (state) {
            case 0: {
                Struct_80031DC8* mover = Struct_80023F8C::unk4->unk28;
                mover->fn_vt64(9);
                mover->fn_vt54(0);
                break;
            }
            case 1: {
                Struct_80031DC8* mover = Struct_80023F8C::unk4->unk28;
                mover->fn_vt64(0x400);
                mover->fn_vt54(0);
                unk271 = true;
                break;
            }
        }
        unk2C4 = state;
    }
}

// 0x8024EB54
void Struct_8024E434::fn_vt2C(float dt) {
    switch (unk2C4) {
        case 0:
            fn_8024EC4C(dt);
            break;
        case 1:
            fn_802523C8();
            break;
    }
    fn_8024F6E8(dt);
}

// 0x8024EBBC
// Sets up the animations' names and flags
void Struct_8024E434::fn_8024EBBC(void* data) {
    Struct_8024E434* p = static_cast<Struct_8024E434*>(data);
    p->unk10C[0].unk14 = 2;
    p->unk10C[0].unk28 = "Idle";
    p->unk10C[1].unk14 = 8;
    p->unk10C[1].unk28 = "Jump";
    p->unk10C[1].unk1C = 0.25f;
    p->unk10C[2].unk14 = 8;
    p->unk10C[2].unk28 = "Spit";
    p->unk10C[2].unk1C = 0.25f;
}

// 0x8024EC48
// The animation events' callback: does nothing
void Struct_8024E434::fn_8024EC48(void* data, Struct_8001C9D4* s, const char* event) {
}

// Makes the frame matrix m the identity
static inline void fn_setIdentity(Struct_80031DC8_Matrix& m) {
    m.right.x = 1.0f;
    m.up.x = 0.0f;
    m.at.x = 0.0f;
    m.pos.x = 0.0f;
    m.right.y = 0.0f;
    m.up.y = 1.0f;
    m.at.y = 0.0f;
    m.pos.y = 0.0f;
    m.right.z = 0.0f;
    m.up.z = 0.0f;
    m.at.z = 1.0f;
    m.pos.z = 0.0f;
    m.flags = 0;
    m.pad1 = 0;
    m.pad2 = 0;
    m.pad3 = 0;
}

// Turns the identity m by angle about y
static inline void fn_setSinCos(Struct_80031DC8_Matrix& m, float angle) {
    float s = sinf(angle);
    float c = cosf(angle);
    m.right.x = c;
    m.at.z = c;
    m.right.z = -s;
    m.at.x = s;
}

// Makes m a turn about y by angle
static inline void fn_setRotationY(Struct_80031DC8_Matrix& m, float angle) {
    fn_setIdentity(m);
    fn_setSinCos(m, angle);
}

// 0x8024EC4C
// Waiting for the next shot or jump: goes back to idling, jumps back to the floor and turns to
// the next angle, shooting when it gets there
void Struct_8024E434::fn_8024EC4C(float dt) {
    unk2B8 += dt;
    if (unk2B8 > unk2BC) {
        if (unk2C0 < 99) {
            unk2C0++;
        } else {
            unk2C0 = gmRandomInt(0, 100);
        }
        unk2B8 = 0.0f;
    }

    Struct_80021F3C* obj = Struct_80023F8C::unk4;
    Struct_8003D0B4* mover = static_cast<Struct_8003D0B4*>(obj->unk28);
    bool idle = false;
    if (obj->unk30 != 0) {
        if (unk10C[1].unk4 != 0) {
            if (fn_phaseOf(unk10C[1].unk4) > 0.97) {
                idle = true;
            }
        } else if (unk10C[2].unk4 != 0) {
            if (fn_phaseOf(unk10C[2].unk4) > 0.97) {
                idle = true;
            }
        } else {
            idle = true;
        }
        if (idle) {
            unk34.fn_8001CE00(obj->unk30);
            unk10C[0].unkC = 1.0f;
            unk34.fn_8001CE54();
        }
    }

    if (unk270 && unk271) {
        fn_8024F2A8(false);
        unk270 = false;
    }
    if (unk298 != 0 && !unk284) {
        fn_800A14B0(&unk248, 0, unk1C4);
    }
    if (unk291) {
        if (unk1C4 > unk294) {
            unk1C4 = unk294;
            unk291 = false;
        } else {
            unk1C4 += 2.0f * dt;
        }
    }

    if (unk284) {
        unk288 += dt;
        if (unk288 > unk28C) {
            unk284 = false;
            unk288 = 0.0f;
            Struct_80007C74 gravity(0.0f, 0.0f, 0.0f);
            mover->fn_vt98(&gravity);
            Struct_80007C74 velocity(0.0f, 0.0f, 0.0f);
            mover->fn_vt90(0.0f, &velocity);
            Struct_80031DC8_Matrix m = obj->fn_matrix();
            m.pos.x = unk248.x;
            m.pos.y = unk248.y;
            m.pos.z = unk248.z;
            m.flags &= ~0x20000;
            RwFrameTransform(obj->unk6C, &m, 0);
            unk291 = true;
            unk1C4 = 0.0f;
            fn_802524AC(Struct_8009A2A8("OnClamuLandOnGround"));
        }
    } else {
        if (!unk258) {
            mover->fn_vt54(5);
            if (unk27C) {
                if (unk278 >= unk274) {
                    unk278 = 0;
                    unk27C = false;
                    unk274 = 0;
                    unk254 = unk260;
                } else {
                    unk268 = 6.2831855f / (float)unk274 * (float)unk278;
                    unk278++;
                }
            } else {
                unk268 = unk2A8.unk0[unk2C0];
            }
            unk25C = 0.0f;
            unk258 = true;
        } else {
            unk25C += dt;
            Struct_80031DC8_Matrix m = obj->unk6C->unk10;
            fn_setRotationY(m, unk25C / unk254 * (unk268 - unk264) + unk264);
            m.right.x *= unk29C.x;
            m.right.y *= unk29C.x;
            m.right.z *= unk29C.x;
            m.up.x *= unk29C.y;
            m.up.y *= unk29C.y;
            m.up.z *= unk29C.y;
            m.at.x *= unk29C.z;
            m.at.y *= unk29C.z;
            m.at.z *= unk29C.z;
            m.pos.x = unk248.x;
            m.pos.y = unk248.y;
            m.pos.z = unk248.z;
            m.flags &= ~0x20000;
            RwFrameTransform(obj->unk6C, &m, 0);
        }
        if (unk25C > unk254 && unk258) {
            unk258 = false;
            if (unk27C) {
                fn_8024F2A8(true);
            } else {
                fn_8024F2A8(false);
            }
            unk264 = unk268;
        }
    }
}

// Turns m round its y axis by angle
static inline void fn_turnY(Struct_80031DC8_Matrix& m, float angle) {
    float s = sinf(angle);
    float c = cosf(angle);
    float x = m.right.x;
    m.right.x = m.right.x * c + m.at.x * -s;
    m.at.x = x * s + m.at.x * c;
    float y = m.right.y;
    m.right.y = m.right.y * c + m.at.y * -s;
    m.at.y = y * s + m.at.y * c;
    float z = m.right.z;
    m.right.z = m.right.z * c + m.at.z * -s;
    m.at.z = z * s + m.at.z * c;
}

// Fills in v
static inline void fn_setVector(Struct_80007C74* v, float x, float y, float z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

// 0x8024F2A8
// Fires a pearl out of the Clamu's back (a multi-shot's if multi)
void Struct_8024E434::fn_8024F2A8(bool multi) {
    if (unk271) {
        int max = unk27C ? unk1B8 : unk1B4;
        if ((int)unk218.unk4 < max) {
            Struct_8024F2A8_Pearl* p = new Struct_8024F2A8_Pearl;
            Struct_80021F3C* o =
                multi ? Struct_80023F8C::unk4->unk50->fn_vt48(
                            unk20C, 0, Struct_80023F8C::unk4->unk60[0]->unk2C->unk8, true)
                      : Struct_80023F8C::unk4->unk50->fn_vt48(
                            unk208, 0, Struct_80023F8C::unk4->unk60[0]->unk2C->unk8, true);
            p->unk18 = o->fn_80061590();

            Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->unk6C->unk10;
            fn_turnY(m, 3.1415927f);
            fn_setVector(&p->unk0, m.at.x * unk26C, 0.0f, m.at.z * unk26C);

            float x2 = m.at.x * unk1F4;
            float z2 = m.at.z * unk1F4;
            Struct_80007C74 start(unk248.x + x2, 0.0f, unk248.z + z2);
            start.y = unk1C0;
            Struct_80031DC8_Matrix at = o->fn_matrix();
            at.pos.x = start.x;
            at.pos.y = start.y;
            at.pos.z = start.z;
            at.flags &= ~0x20000;
            RwFrameTransform(o->unk6C, &at, 0);

            p->unk21 = true;
            p->unk24 = 0.0f;
            p->unk28 = Struct_80023F8C::unk4->fn_80061590();
            unk218.fn_80009A94(p);
            if (Struct_80023F8C::unk4->unk30 != 0) {
                unk34.fn_8001CE00(Struct_80023F8C::unk4->unk30);
                unk34.fn_8001D09C(0.01f);
                unk10C[2].unkC = 1.0f;
                unk34.fn_8001CE54();
            }
            fn_802526DC(Struct_8009A2A8("OnPearlFired"), o);
        }
    }
}

// 0x8024F6E8
// Steps the pearls on, and takes out the finished ones
void Struct_8024E434::fn_8024F6E8(float dt) {
    if (!unk290) {
        for (int i = 0; i < (int)unk218.unk4; i++) {
            Struct_8024F2A8_Pearl* p = unk218[i];
            Struct_80021F3C* o = fn_getObject(p->unk18);
            if (p->unk20) {
                unk218.fn_removeAt(i);
                delete p;
                if (o != 0) {
                    o->fn_vt20();
                }
                i--;
            } else {
                fn_8024F8E0(dt, p, o);
            }
        }
    }
}

// 0x8024F810
// Takes out every pearl
void Struct_8024E434::fn_8024F810() {
    while ((int)unk218.unk4 > 0) {
        Struct_80021F3C* o = fn_getObject(unk218.unk0[0]->unk18);
        Struct_8024F2A8_Pearl* p = unk218.unk0[0];
        unk218.fn_removeAt(0);
        delete p;
        if (o != 0) {
            o->fn_vt20();
        }
    }
}

// Makes m a turn about z or x
static inline void fn_setRotationZ(Struct_80104D88_Matrix& m, float angle) {
    m.fn_identity();
    float s = sinf(angle);
    float c = cosf(angle);
    m.unk0.right.x = c;
    m.unk0.up.y = c;
    m.unk0.right.y = s;
    m.unk0.up.x = -s;
}
static inline void fn_setRotationX(Struct_80104D88_Matrix& m, float angle) {
    m.fn_identity();
    float s = sinf(angle);
    float c = cosf(angle);
    m.unk0.up.y = c;
    m.unk0.at.z = c;
    m.unk0.up.z = s;
    m.unk0.at.y = -s;
}

// Puts (x, y, z) in out
static inline void fn_set(Struct_80007C74& out, float x, float y, float z) {
    out.x = x;
    out.y = y;
    out.z = z;
}

// Copies v to out
static inline void fn_copy(Struct_80007C74& out, Struct_80007C74 v) {
    out.x = v.x;
    out.y = v.y;
    out.z = v.z;
}

// out = v * s
static inline void fn_scale(Struct_80007C74& out, const Struct_80007C74& v, float s) {
    fn_set(out, v.x * s, v.y * s, v.z * s);
}

// Makes v a unit vector (a zero one stays zero); lenSq is its squared length
static inline void fn_normalize(Struct_80007C74& v, float lenSq) {
    float len = sqrtf(lenSq);
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v *= 1.0f / len;
    }
}

// The same, working the length out itself
static inline void fn_makeUnit(Struct_80007C74& v) {
    float len = fn_length(v);
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v *= 1.0f / len;
    }
}
static inline void fn_makeUnit(Struct_80007C74* v) {
    fn_makeUnit(*v);
}

// How far v is from the middle of the arena, which is y high
static inline float fn_toMiddle(const Struct_80007C74& v, float y) {
    return sqrtf((v - Struct_80007C74(0.0f, y, 0.0f)).fn_lengthSq());
}

// v seen from above
static inline Struct_802466C0_Vec2 fn_flat(const Struct_80007C74& v) {
    return Struct_802466C0_Vec2(v.x, v.z);
}
static inline float fn_distance(const Struct_802466C0_Vec2& a, const Struct_802466C0_Vec2& b) {
    const Struct_802466C0_Vec2& d = a - b;
    return sqrtf(d.x * d.x + d.y * d.y);
}

// 0x8024F8E0
// Moves a pearl on by dt: keeps its speed in range and it on the floor, handles what it runs
// into, rolls it and pulls it towards the middle
void Struct_8024E434::fn_8024F8E0(float dt, Struct_8024F2A8_Pearl* pearl, Struct_80021F3C* o) {
    if (unk298 != 0) {
        fn_800A14B0(&pearl->unkC, 0, unk210);
    }
    pearl->unk3C = false;
    Struct_80104D88_Matrix m = fn_gameMatrix(o->unk6C->unk10);
    Struct_80007C74 pos = m.unk0.pos;
    Struct_80007C74 vel = pearl->unk0;
    float lenSq = vel.fn_lengthSq();
    if (sqrtf(lenSq) < unk1EC) {
        fn_normalize(vel, lenSq);
        vel *= unk1EC;
    }
    lenSq = vel.fn_lengthSq();
    if (sqrtf(lenSq) > unk1F0 && pearl->unk0.y == 0.0f) {
        fn_normalize(vel, lenSq);
        vel *= unk1F0;
    }

    if (fn_toMiddle(pos, unk1C0) < unk1A4 &&
        pos.y != unk1C0) {
        pos.y = unk1C0;
        vel.y = 0.0f;
    }
    pos += vel *= dt;
    float dist = fn_toMiddle(pos, unk1C0);
    Struct_802466C0_Vec2 at = fn_flat(pos);
    float flat = fn_distance(at, fn_flat(unk248));

    if (pearl->unk44) {
        if (pearl->unk48 > 0.3f) {
            pearl->unk44 = false;
            pearl->unk48 = 0.0f;
        } else {
            pearl->unk48 += dt;
        }
    }
    if (pearl->unk3F) {
        if (pearl->unk40 > 0.5f) {
            pearl->unk3F = false;
            pearl->unk40 = 0.0f;
        } else {
            pearl->unk40 += dt;
        }
    }

    if (pearl->unk21) {
        if (pearl->unk24 > 1.0f / pearl->unk1C) {
            pearl->unk21 = false;
            pearl->unk24 = 0.0f;
            pearl->unk3E = false;
        } else {
            pearl->unk24 += dt;
        }
    } else if (dist >= unk1A4 && dist < 0.3f + unk1A4 && dist < unk1A0) {
        Struct_802466C0_Vec2 out(0.0f, 0.0f);
        float length = 0.0f;
        Struct_802466C0_Vec2 dir(vel.x, vel.z);
        fn_802466C0(unk1A0, &Struct_802466C0_Vec2(pos.x, pos.z), &dir, &Struct_802466C0_Vec2(0.0f),
                    &out, &length);
        Struct_80245A44_Result player = fn_80251FBC(&Struct_80007C74(out.x, unk1C0, out.y));
        if (player.unk4) {
            fn_80251478(pearl, o, player);
            pearl->unk21 = true;
            pearl->unk24 = 0.0f;
            fn_802526DC(Struct_8009A2A8("OnPlayerReflectPearl"), o);
        }
    } else {
        float reach = unk1A0;
        float ahead = unk214;
        if (dist >= reach - ahead && dist < reach) {
            if (!pearl->unk20 && !pearl->unk3F) {
                fn_makeUnit(&vel);
                Struct_80007C74 probe = pos + vel * ahead;
                if (!fn_80252098(&probe).unk0) {
                    fn_80251C70(pearl, o);
                    pearl->unk21 = true;
                    pearl->unk24 = 0.0f;
                    fn_802526DC(Struct_8009A2A8("OnPearlBarrierCollide"), o);
                }
            }
        } else if (dist >= reach) {
            if (pos.y < 0.0f && !pearl->unk20) {
                pearl->unk20 = true;
            } else {
                Struct_80252098_Result r = fn_80252098(&pos);
                if (r.unk0 == true) {
                    pearl->unk0.y += unk1A8;
                    Struct_8004729C* script = Struct_80023F8C::unk4->unk24;
                    if (script != 0 && !pearl->unk2C && fn_getObject(pearl->unk18) != 0) {
                        if (gmCallScript::BeginObject("OnPearlInTrench", &script->unk18,
                                                      script->fn_8004724C())) {
                            // (these two names are made and not used)
                            Struct_8009A2A8 player(r.unk4.fn_get()->unk48);
                            Struct_8009A2A8 name(pearl->unk18.fn_get()->unk48);
                            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                            gmCallScript::AddParamUser(fn_scriptObject(fn_getObject(pearl->unk28)));
                            gmCallScript::AddParamUser(fn_scriptObject(fn_getObject(r.unk4)));
                            gmCallScript::AddParamUser(fn_scriptObject(fn_getObject(pearl->unk18)));
                            gmCallScript::End();
                            pearl->unk2C = true;
                        }
                    }
                }
            }
        } else if (flat <= unk1C4 && !unk284) {
            fn_80251160(pearl, o);
            pearl->unk21 = true;
            pearl->unk24 = 0.0f;
            fn_802526DC(Struct_8009A2A8("OnPearlClamuCollide"), o);
        }
    }

    // Roll it about z and then x
    Struct_80104D88_Matrix roll;
    float angle = pearl->unk0.x / (2.0f * unk210);
    fn_setRotationZ(roll, -angle * dt);
    fn_800951F8(&m.unk0, &roll.unk0);
    angle = pearl->unk0.z / (2.0f * unk210);
    fn_setRotationX(roll, angle * dt);
    fn_800951F8(&m.unk0, &roll.unk0);

    Struct_80007C74 inwards;
    fn_copy(inwards, Struct_80007C74(0.0f, unk1C0, 0.0f) - pos);
    fn_makeUnit(inwards);
    fn_scale(inwards, inwards, unk1E4);
    inwards.y = 0.0f;
    pearl->unk0 -= inwards * dt;

    m.unk0.pos.x = pos.x;
    m.unk0.pos.y = pos.y;
    m.unk0.pos.z = pos.z;
    m.unk0.flags &= ~0x20000;
    RwFrameTransform(o->unk6C, &m.unk0, 0);
    pearl->unkC = pos;
    pearl->unk1C = sqrtf(pearl->unk0.fn_lengthSq());
    fn_80250F90(pearl);
}

// 0x80250F90
// Bounces pearls off each other: the two swap velocities
void Struct_8024E434::fn_80250F90(Struct_8024F2A8_Pearl* pearl) {
    for (int i = 0; i < (int)unk218.unk4; i++) {
        Struct_8024F2A8_Pearl* other = unk218[i];
        if (!(other->unk18 == pearl->unk18)) {
            float dist = sqrtf((pearl->unkC - other->unkC).fn_lengthSq());
            if (dist <= unk210 && !pearl->unk21 && !other->unk21) {
                Struct_80007C74 v = other->unk0;
                other->unk0 = pearl->unk0;
                pearl->unk0 = v;
                pearl->unk21 = true;
                pearl->unk24 = 0.0f;
                other->unk21 = true;
                other->unk24 = 0.0f;
            }
        }
    }
}

// 0x80251160
// Reflects a pearl off the Clamu
void Struct_8024E434::fn_80251160(Struct_8024F2A8_Pearl* pearl, Struct_80021F3C* o) {
    Struct_80031DC8_Matrix m = o->unk6C->unk10;
    Struct_802466C0_Vec2 pos;
    pos.x = m.pos.x;
    pos.y = m.pos.z;
    Struct_802466C0_Vec2 dir(pearl->unk0.x, pearl->unk0.z);
    float speed = fn_80051E04(pearl->unk0);
    Struct_802466C0_Vec2 n(pos.x - unk248.x, pos.y - unk248.z);
    float dot = n.x * dir.x + n.y * dir.y;
    Struct_802466C0_Vec2 v = dir - n * 2.0f * dot;
    v.x += 0.05f;
    v.y += 0.05f;
    v.fn_normalize();
    speed *= unk1C8;
    v.x *= speed;
    v.y *= speed;
    pearl->unk0.x = v.x;
    pearl->unk0.y = 0.0f;
    pearl->unk0.z = v.y;
    pearl->unk3C = true;
}

// 0x80251478
// Reflects a pearl off the player owner, who may smack it on towards another
void Struct_8024E434::fn_80251478(Struct_8024F2A8_Pearl* pearl, Struct_80021F3C* o,
                                  Struct_80245A44_Result owner) {
    Struct_80031DC8_Matrix m = o->unk6C->unk10;
    Struct_80007C74 pos = m.pos;
    Struct_80007C74 vel = pearl->unk0;
    bool hit = false;
    float speed = fn_80051E04(vel);
    if (fn_distance(pos, Struct_80007C74(0.0f, unk1C0, 0.0f)) < unk1A0) {
        Struct_80021F3C* player = fn_getObject(owner.unk0);
        Struct_80031DC8_Matrix pm = player->unk6C->unk10;
        Struct_80007C74 n = Struct_80007C74(0.0f, unk1C0, 0.0f) - Struct_80007C74(pm.pos);
        float dot = n.x * vel.x + n.y * vel.y + n.z * vel.z;
        Struct_80244088* part = static_cast<Struct_80244088*>(player->unk34);
        // Turned back off the player
        Struct_80007C74 v;
        fn_copy(v, vel - n * 2.0f * dot);
        fn_makeUnit(v);
        speed *= unk1D0;
        if (speed < unk1FC) {
            speed = unk1FC;
        }
        if (speed > unk200) {
            speed = unk200;
        }
        v *= speed;
        if (part->fn_80247504() < 0 && fn_randRange(0.0f, 1.0f) < part->unk408) {
            Struct_80007C74 aim = part->fn_8024737C(&pos);
            v.x += aim.x;
            v.z += aim.z;
            fn_80051B94(&v);
            v.x *= unk1E8;
            v.z *= unk1E8;
            part->fn_80247480(o);
            hit = true;
            if (o != 0) {
                part->fn_80248364(Struct_8009A2A8("OnSuccessfulSmack"), o);
            }
        }
        pearl->unk0 = Struct_80007C74(v.x, 0.0f, v.z);
        pearl->unkC.y = unk1C0;
        pearl->unk28 = owner.unk0;
        pearl->unk3C = true;
        pearl->unk3D = true;
        bool light = false;
        if (part->fn_80247504() < 0) {
            if (!hit) {
                light = true;
            }
        } else if (!pearl->unk3E) {
            light = true;
        }
        if (light) {
            fn_8025295C(Struct_8009A2A8("OnLightPlayerPearlCollide"), o, player);
        }
    }
}

// 0x80251C70
// Reflects a pearl off the barrier
void Struct_8024E434::fn_80251C70(Struct_8024F2A8_Pearl* pearl, Struct_80021F3C* o) {
    Struct_80031DC8_Matrix m = o->unk6C->unk10;
    Struct_80007C74 pos = m.pos;
    Struct_80007C74 vel = pearl->unk0;
    float speed = fn_80051E04(vel);
    Struct_80007C74 v(0.0f, 0.0f, 0.0f);
    if (pos.x > 3.0f || pos.x < -3.0f) {
        v = Struct_80007C74(-vel.x, 0.0f, 0.8f + vel.z);
    } else if (pos.z > 3.0f || pos.z < -3.0f) {
        v = Struct_80007C74(0.8f + vel.x, 0.0f, -vel.z);
    }
    fn_80051B94(&v);
    speed *= unk1CC;
    if (speed < unk204) {
        speed = unk204;
    }
    pearl->unkC.y = unk1C0;
    v *= speed;
    pearl->unk0 = Struct_80007C74(v.x, 0.0f, v.z);
    pearl->unk3C = true;
    pearl->unk3F = true;
    pearl->unk40 = 0.0f;
}

// 0x80251FBC
// The player at p
Struct_80245A44_Result Struct_8024E434::fn_80251FBC(const Struct_80007C74* p) {
    Struct_800CB2A0* world =
        static_cast<Struct_800CB2A0*>(Struct_80023F8C::unk4->unk50);
    const Struct_80009A94<Struct_80026CAC>& players = world->fn_players();
    Struct_80245A44_Result r;
    for (int i = 0; i < (int)players.fn_count(); i++) {
        Struct_80021F3C* o = fn_findObject(players[i]);
        r = static_cast<Struct_80244088*>(o->unk34)->fn_80245A44(p);
        if (r.unk4) {
            return r;
        }
    }
    return r;
}

// Whether a and b are the same
static inline bool fn_isEqual(const Struct_80007C74& a, const Struct_80007C74& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

// 0x80252098
// Whether p is in a player's trench, and the nearest player
Struct_80252098_Result Struct_8024E434::fn_80252098(const Struct_80007C74* p) {
    Struct_800CB2A0* world =
        static_cast<Struct_800CB2A0*>(Struct_80023F8C::unk4->unk50);
    Struct_80252098_Result r;
    r.unk0 = false;
    for (int i = 0; i < (int)world->unk18C.unk4; i++) {
        if (fn_playerPart(world->unk18C[i])->fn_80245938(p)) {
            r.unk0 = true;
            break;
        }
    }
    float best = 1000.0f;
    Struct_80007C74 nearest(0.0f, 0.0f, 0.0f);
    for (int j = 0; j < (int)world->unk18C.unk4; j++) {
        Struct_80007C74 middle = fn_playerPart(world->unk18C[j])->unk3DC;
        float dist = sqrtf((*p - middle).fn_lengthSq());
        if (dist < best) {
            best = dist;
            nearest = middle;
        }
    }
    int index = 0;
    for (int k = 0; k < (int)world->unk18C.unk4; k++) {
        Struct_80007C74 middle = fn_playerPart(world->unk18C[k])->unk3DC;
        if (fn_isEqual(nearest, middle)) {
            index = k;
            break;
        }
    }
    r.unk4 = world->unk18C[index];
    return r;
}

// 0x802523C8
// Puts the Clamu back on the floor, still
void Struct_8024E434::fn_802523C8() {
    Struct_8001DA18* anim = Struct_80023F8C::unk4->unk30;
    Struct_8003D0B4* mover = static_cast<Struct_8003D0B4*>(Struct_80023F8C::unk4->unk28);
    unk248.y = unk1C0;
    Struct_80007C74 velocity(0.0f, 0.0f, 0.0f);
    mover->fn_vt90(0.0f, &velocity);
    Struct_80007C74 gravity(0.0f, 0.0f, 0.0f);
    mover->fn_vt98(&gravity);
    if (unk284) {
        unk284 = false;
    }
    unk291 = true;
    unk1C4 = 0.0f;
    if (anim != 0) {
        unk34.fn_8001CE00(anim);
        unk10C[0].unkC = 1.0f;
        unk34.fn_8001CE54();
    }
}

// 0x802524AC
// Calls the object's script function
void Struct_8024E434::fn_802524AC(const Struct_8009A2A8& name) {
    Struct_8004729C* script = Struct_80023F8C::unk4->unk24;
    if (script != 0 && gmCallScript::BeginObject(name.unk0, &script->unk18,
                                                 script->fn_8004724C(), true)) {
        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
        gmCallScript::End();
    }
}

// 0x802526DC
// The same, with other's script object
void Struct_8024E434::fn_802526DC(const Struct_8009A2A8& name, Struct_80021F3C* other) {
    Struct_8004729C* script = Struct_80023F8C::unk4->unk24;
    if (script != 0 && gmCallScript::BeginObject(name.unk0, &script->unk18,
                                                 script->fn_8004724C(), true)) {
        if (other != 0) {
            gmCallScript::AddParamUser(fn_scriptObject(other));
        }
        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
        gmCallScript::End();
    }
}

// 0x8025295C
// The same, with two objects' script objects
void Struct_8024E434::fn_8025295C(const Struct_8009A2A8& name, Struct_80021F3C* a,
                                  Struct_80021F3C* b) {
    Struct_8004729C* script = Struct_80023F8C::unk4->unk24;
    if (script != 0 && gmCallScript::BeginObject(name.unk0, &script->unk18,
                                                 script->fn_8004724C(), true)) {
        if (a != 0) {
            gmCallScript::AddParamUser(fn_scriptObject(a));
        }
        if (b != 0) {
            gmCallScript::AddParamUser(fn_scriptObject(b));
        }
        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
        gmCallScript::End();
    }
}

// MOP_Clamu_SetScriptedState(bool): the scripts take the Clamu over, or give it back
// 0x80252C44
int fn_80252C44(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    GM_CHECK_INT_PARAM(scripted, 0);
    Struct_8024E434* part =
        fn_clamu(static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks()));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (scripted) {
        part->fn_8024EA74(1);
    } else {
        part->fn_8024EA74(0);
    }
    return GM_OK;
}

// MOP_Clamu_FireMultiPearl(count): fires count pearls all round
// 0x80252DB4
int fn_80252DB4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_8024E434* part =
        fn_clamu(static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks()));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(count, 0);
    part->unk274 = count;
    part->unk27C = true;
    part->unk278 = 0;
    part->unk254 = part->unk280;
    return GM_OK;
}

// MOP_Clamu_SetNormalPearlReleaseFrequency(time)
// 0x80252EA4
int fn_80252EA4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_8024E434* part =
        fn_clamu(static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks()));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(time, 0);
    part->unk260 = time;
    return GM_OK;
}

// MOP_Clamu_SetMultiPearlReleaseFrequency(time)
// 0x80252FB4
int fn_80252FB4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_8024E434* part =
        fn_clamu(static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks()));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(time, 0);
    part->unk280 = time;
    return GM_OK;
}

// MOP_Clamu_SetPearlSpeed(speed)
// 0x802530C4
int fn_802530C4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_8024E434* part =
        fn_clamu(static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks()));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(speed, 0);
    part->unk26C = speed;
    return GM_OK;
}

// MOP_Clamu_JumpClamuToPosition(position, time): throws the Clamu to a new spot
// 0x802531D4
int fn_802531D4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    Struct_8003D0B4* mover;
    Struct_80021F3C* o = static_cast<Struct_80021F3C*>(
        static_cast<gmUserObject*>(GM_OBJECT(a_thread->GetThis()->m_value.m_ref))->m_user);
    Struct_8024E434* part = fn_clamu(o);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, position, 0);
    GM_CHECK_FLOAT_PARAM(time, 1);
    if (!part->unk27C) {
        if (part->Struct_80023F8C::unk4->unk30 != 0) {
            part->unk34.fn_8001CE00(part->Struct_80023F8C::unk4->unk30);
            part->unk34.fn_8001D09C(0.01f);
            part->unk10C[1].unkC = 1.0f;
            part->unk34.fn_8001CE54();
        }
        mover = static_cast<Struct_8003D0B4*>(part->Struct_80023F8C::unk4->unk28);
        Struct_80007C74 gravity(0.0f, -9.8f, 0.0f);
        mover->fn_vt98(&gravity);
        mover->fn_8003D610(time, position);
        part->unk28C = time;
        part->unk284 = true;
        part->unk248 = *position;
    }
    return GM_OK;
}

// The clam of the object a script's function was called on (0 if it isn't one)
static inline Struct_8024E434* fn_clam(gmThread* a_thread) {
    return fn_clamu((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
}

// 0x802533C0
// Starts it dropping pearls
int fn_802533C0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_8024E434* clam = fn_clam(a_thread);
    if (clam == 0) {
        return GM_EXCEPTION;
    }
    clam->unk290 = true;
    return GM_OK;
}

// 0x80253468
// Stops it dropping pearls
int fn_80253468(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_8024E434* clam = fn_clam(a_thread);
    if (clam == 0) {
        return GM_EXCEPTION;
    }
    clam->unk290 = false;
    return GM_OK;
}

// 0x80253510
// Gets the ground's height
int fn_80253510(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_8024E434* clam = fn_clam(a_thread);
    if (clam == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(clam->unk1C0);
    return GM_OK;
}

// 0x802535F0
// Sets the most pearls
int fn_802535F0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_8024E434* clam = fn_clam(a_thread);
    if (clam == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(count, 0);
    clam->unk1B4 = count;
    return GM_OK;
}

// 0x802536C8
// Removes every pearl
int fn_802536C8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80021F3C* self = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_8024E434* clam = fn_clamu(self);
    if (clam == 0) {
        return GM_EXCEPTION;
    }
    while ((int)clam->unk218.unk4 > 0) {
        Struct_8024F2A8_Pearl* pearl = clam->unk218.unk0[0];
        Struct_80021F3C* o = fn_getObject(pearl->unk18);
        clam->unk218.fn_removeAt(0);
        delete pearl;
        if (o != 0) {
            o->fn_vt20();
        }
    }
    return GM_OK;
}

// 0x80253810
// Registers the clam's script functions
void fn_80253810(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_803A05F8, 0xB);
}

gmFunctionEntry lbl_803A05F8[] = {
    { "MOP_Clamu_SetScriptedState", fn_80252C44 },
    { "MOP_Clamu_FireMultiPearl", fn_80252DB4 },
    { "MOP_Clamu_SetNormalPearlReleaseFrequency", fn_80252EA4 },
    { "MOP_Clamu_SetMultiPearlReleaseFrequency", fn_80252FB4 },
    { "MOP_Clamu_SetPearlSpeed", fn_802530C4 },
    { "MOP_Clamu_JumpClamuToPosition", fn_802531D4 },
    { "MOP_Clamu_StopPearls", fn_802533C0 },
    { "MOP_Clamu_StartPearls", fn_80253468 },
    { "MOP_Clamu_GetGroundHeight", fn_80253510 },
    { "MOP_Clamu_SetMaxPearls", fn_802535F0 },
    { "MOP_Clamu_DeleteAllPearls", fn_802536C8 },
};
