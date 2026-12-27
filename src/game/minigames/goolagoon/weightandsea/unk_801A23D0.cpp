// Weight & Sea: The weight station: it keeps the registered weights, moves them as they lie about,
// are carried, sit on a bar, are thrown off and return, and tells their scripts. The file name and
// the names in it are made up.
#include "game/minigames/goolagoon/weightandsea/unk_801A23D0.h"
#include "game/minigames/goolagoon/weightandsea/unk_8019D4A4.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_80093884.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include "game/minigames/goolagoon/weightandsea/unk_801A5D60.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/world/unk_8005C3B0.h"

inline Struct_80007C74::Struct_80007C74() {}

extern gmType GM_VECTOR3;

// The data the station's made from
struct Struct_801A23A8_Data {
    /* 0x00 */ char unk0[0x64];
    /* 0x64 */ float unk64;
    /* 0x68 */ float unk68;
    /* 0x6C */ float unk6C;
    /* 0x70 */ float unk70;
    /* 0x74 */ float unk74;
    /* 0x78 */ float unk78;
    /* 0x7C */ float unk7C;
    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
    /* 0x90 */ const char* unk90[4];
    /* 0xA0 */ float unkA0;
};

static inline void fn_set(RwV3d& v, const Struct_80007C74& a)
{
    v.x = a.x;
    v.y = a.y;
    v.z = a.z;
}

// Makes the vector one long (or nothing if it's no length)
static inline void fn_normalize(Struct_80007C74& v)
{
    float len = fn_length(v);
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v *= 1.0f / len;
    }
}

// The same, for a vector passed by value
static inline Struct_80007C74 fn_normalized(Struct_80007C74 v) {
    float sq = v.fn_lengthSq();
    float len = sqrtf(sq);
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v *= 1.0f / len;
    }
    return v;
}

static inline const Struct_80007C74& fn_up(Struct_80021F3C* o)
{
    return reinterpret_cast<const Struct_80007C74&>(o->fn_matrix().up);
}

// Puts o at pos, turned as m has it (without the flag the frame's matrix is kept up to date by)
static inline void fn_place(Struct_80021F3C* o, Struct_80104D88_Matrix& m, const Struct_80007C74& pos)
{
    fn_set(m.unk0.pos, pos);
    m.unk0.flags &= ~0x20000;
    RwFrameTransform(o->unk6C, &m.unk0, 0);
}

// The station a script function was called on (0 if it wasn't one)
static inline Struct_801A23A8* fn_thisStation(gmThread* a_thread)
{
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x5F) {
        return 0;
    }
    return static_cast<Struct_801A23A8*>(o->unk34);
}

// The world's collision for o's rooms
static inline Struct_800146B8* fn_getCollision(Struct_80021F3C* o)
{
    return o->unk50->unk58;
}

// 0x801A23D0
Struct_801A23A8::~Struct_801A23A8()
{
    for (unsigned int i = 0; i < unk8C.unk4; i++) {
        delete unk8C.unk0[i];
    }
}

// 0x801A2490
Struct_8002CE84* fn_801A2490(Struct_80021F3C* o, Struct_80022270* data)
{
    Struct_801A23A8* p = (Struct_801A23A8*)fn_800959F4(sizeof(Struct_801A23A8), 0);
    new (p) Struct_801A23A8;
    p->fn_vt10(o);
    fn_801A5C40(lbl_804E6770);
    Struct_801A23A8_Data* d = reinterpret_cast<Struct_801A23A8_Data*>(data);
    p->unk3C.unk0 = d->unk64;
    p->unk3C.unk4 = d->unk68;
    p->unk3C.unk8 = d->unk6C;
    p->unk3C.unkC[0] = d->unk70;
    p->unk3C.unkC[1] = d->unk74;
    p->unk3C.unkC[2] = d->unk78;
    p->unk3C.unk18 = d->unk7C;
    p->unk3C.unk1C = d->unk80;
    p->unk3C.unk20 = d->unk84;
    p->unk3C.unk24 = d->unk88;
    p->unk3C.unk28 = d->unk8C;
    for (int i = 0; i < 4; i++) {
        p->unk3C.unk2C[i] = d->unk90[i];
        p->unk3C.unk3C[i] = 0;
    }
    p->unk3C.unk4C = d->unkA0;
    return p;
}

// 0x801A261C
void Struct_801A23A8::fn_vt0C()
{
    this->~Struct_801A23A8();
    fn_80095A24(this);
}

// 0x801A2660
bool Struct_801A23A8::fn_vt14()
{
    for (int i = 0; i < 4; i++) {
        Struct_80021F3C* o = fn_object()->unk50->fn_8005E4E0(unk3C.unk2C[i]);
        if (o != 0) {
            unk3C.unk3C[i] = o;
        }
    }
    return true;
}

// 0x801A26D8
void Struct_801A23A8::fn_801A26D8(const Struct_80026CAC& player)
{
    if (unk28 < 4) {
        unk2C[unk28] = player;
        unk28++;
    }
}

// Its part
static inline Struct_801A5D60* fn_partOf(const Struct_80021F3C* o) {
    return static_cast<Struct_801A5D60*>(o->unk34);
}

// 0x801A2704
Struct_80021F3C* Struct_801A23A8::fn_801A2704(Struct_80021F3C* o)
{
    for (int i = 0; i < unk28; i++) {
        Struct_80021F3C* other = fn_findObject(unk2C[i]);
        if (other != o) {
            Struct_80021F3C* a = fn_findObject(fn_partOf(o)->unk3A0.unk4);
            Struct_80021F3C* b = fn_findObject(fn_partOf(other)->unk3A0.unk4);
            if (a == b) {
                return other;
            }
        }
    }
    return 0;
}

// 0x801A27C4
void Struct_801A23A8::fn_vt2C(float dt)
{
    fn_801A27E4(dt);
}

// 0x801A27E4
void Struct_801A23A8::fn_801A27E4(float dt)
{
    for (int i = 0; i < (int)unk8C.unk4; i++) {
        Struct_801A23A8_Weight* w = unk8C[i];
        Struct_80021F3C* o = fn_getObject(w->unk1C);
        if (o != 0) {
            switch (w->unk24) {
            case 0:
            default:
                fn_801A3424(dt, w, o);
                break;
            case 1:
                fn_801A3DB0(dt, w, o);
                break;
            case 2:
                fn_801A4370(dt, w, o);
                break;
            case 3:
                fn_801A4688(dt, w, o);
                break;
            case 4:
                fn_801A4C2C(dt, w, o);
                break;
            }
        } else {
            unk8C.fn_removeAt(i);
            i--;
            delete w;
        }
    }
}

// 0x801A2944
Struct_80021F3C* Struct_801A23A8::fn_801A2944(Struct_80021F3C* o)
{
    Struct_80021F3C* best = 0;
    Struct_80007C74 pos(o->fn_matrix().pos);
    Struct_80007C74 facing(o->fn_matrix().at);
    float bestDist = unk3C.unk4C;
    for (int i = 0; i < (int)unk8C.unk4; i++) {
        Struct_801A23A8_Weight* w = unk8C[i];
        if (w->unk24 == 0 || w->unk24 == 4) {
            Struct_80021F3C* obj = fn_getObject(w->unk1C);
            if (obj != 0) {
                Struct_80007C74 d(obj->fn_matrix().pos);
                d -= pos;
                d.y = 0.0f;
                float dist = fn_length(d);
                if (d.x * facing.x + d.y * facing.y + d.z * facing.z > 0.0f) {
                    dist *= 0.5f;
                }
                if (dist < bestDist && dist > 1e-6f) {
                    bestDist = dist;
                    best = obj;
                }
            }
        }
    }
    return best;
}

// 0x801A2B24
bool Struct_801A23A8::fn_801A2B24(Struct_80021F3C* o, const char* bone0, const char* bone1,
                                  const char* bone2, Struct_80021F3C* weight, int* size)
{
    for (int i = 0; i < (int)unk8C.unk4; i++) {
        Struct_801A23A8_Weight* w = unk8C[i];
        if (w->unk24 == 0 || w->unk24 == 4) {
            Struct_80021F3C* obj = fn_getObject(w->unk1C);
            if (obj != 0 && obj == weight) {
                fn_801A2C18(w, o, bone0, bone1, bone2);
                *size = w->unk20;
                return true;
            }
        }
    }
    return false;
}

// 0x801A2C18
void Struct_801A23A8::fn_801A2C18(Struct_801A23A8_Weight* w, Struct_80021F3C* o,
                                  const char* bone0, const char* bone1, const char* bone2)
{
    w->unk28 = o;
    w->unk24 = 1;
    Struct_8002CF54* shape = o->fn_80022E30();
    w->unk2C = shape->fn_8002D820(bone0);
    w->unk30 = shape->fn_8002D820(bone1);
    w->unk34 = shape->fn_8002D820(bone2);
    Struct_80021F3C* weight = fn_getObject(w->unk1C);
    if (weight != 0) {
        Struct_8002CF54* child = weight->fn_80022E30();
        shape->fn_8002D240(child, "");
        fn_801A3DB0(0.0f, w, weight);
        fn_801A5508("OnGrab", weight, o);
    }
}

// 0x801A2D24
void Struct_801A23A8::fn_801A2D24(Struct_80021F3C* weight, Struct_80021F3C* o, const char* bone0,
                                  const char* bone1, int n)
{
    Struct_801A23A8_Weight* w = 0;
    for (int i = 0; i < (int)unk8C.unk4; i++) {
        Struct_801A23A8_Weight* e = unk8C[i];
        if (fn_getObject(e->unk1C) == weight) {
            w = e;
            break;
        }
    }
    if (w != 0) {
        w->unk28 = o;
        w->unk24 = 2;
        Struct_8002CF54* shape = o->fn_80022E30();
        w->unk2C = shape->fn_8002D820(bone0);
        w->unk30 = shape->fn_8002D820(bone1);
        w->unk18 = (float)n * unk3C.unk4;
        if (weight != 0) {
            Struct_8002CF54* child = weight->fn_80022E30();
        shape->fn_8002D240(child, "");
            fn_801A4370(0.0f, w, weight);
            fn_801A5508("OnLoad", weight, o);
        }
    }
}

// 0x801A2E88
Struct_80021F3C* Struct_801A23A8::fn_801A2E88(Struct_80021F3C* o)
{
    for (int i = 0; i < (int)unk8C.unk4; i++) {
        Struct_801A23A8_Weight* w = unk8C[i];
        if (w->unk24 == 1 && fn_getObject(w->unk28) == o) {
            w->unk24 = 0;
            Struct_80021F3C* weight = fn_getObject(w->unk1C);
            if (weight != 0) {
                weight->fn_80022E30()->fn_8002D3D4();
                w->unk0 = fn_facing(o);
                w->unk0 *= 1.5f;
                w->unk28 = 0;
                fn_801A5508("OnDrop", weight, o);
            }
            return weight;
        }
    }
    return 0;
}

// 0x801A2FF0
void Struct_801A23A8::fn_801A2FF0(Struct_80021F3C* o)
{
    for (int i = 0; i < (int)unk8C.unk4; i++) {
        Struct_801A23A8_Weight* w = unk8C[i];
        if (w->unk24 == 2 && fn_getObject(w->unk28) == o) {
            w->unk24 = 3;
        }
    }
}

// 0x801A306C
void Struct_801A23A8::fn_801A306C(Struct_80021F3C* o, const char* bone)
{
    int b = o->fn_80022E30()->fn_8002D820(bone);
    Struct_801A23A8_Weight* best = 0;
    float farthest = -1.0f;
    for (int i = 0; i < (int)unk8C.unk4; i++) {
        Struct_801A23A8_Weight* w = unk8C[i];
        if (w->unk24 == 2 && fn_getObject(w->unk28) == o && w->unk2C == b && w->unk18 > farthest) {
            farthest = w->unk18;
            best = w;
        }
    }
    if (best != 0) {
        best->unk24 = 3;
    }
}

// 0x801A315C
unsigned char Struct_801A23A8::fn_801A315C(Struct_80021F3C* weight)
{
    for (int i = 0; i < (int)unk8C.unk4; i++) {
        Struct_801A23A8_Weight* w = unk8C[i];
        if (fn_getObject(w->unk1C) == weight) {
            return w->unk20 + 'A';
        }
    }
    return 0;
}

// 0x801A31D4
Struct_80021F3C* Struct_801A23A8::fn_801A31D4(Struct_80021F3C* o)
{
    for (int i = 0; i < (int)unk8C.unk4; i++) {
        Struct_801A23A8_Weight* w = unk8C[i];
        if (fn_getObject(w->unk28) == o) {
            return fn_getObject(w->unk1C);
        }
    }
    return 0;
}

// 0x801A3268
Struct_80021F3C* Struct_801A23A8::fn_801A3268(unsigned char letter, Struct_80021F3C* o)
{
    Struct_80021F3C* best = 0;
    float bestDist = 1000.0f;
    int size = letter - 'A';
    Struct_80007C74 pos(o->fn_matrix().pos);
    for (int i = 0; i < (int)unk8C.unk4; i++) {
        Struct_801A23A8_Weight* w = unk8C[i];
        if (w->unk24 == 0 && w->unk20 == size) {
            Struct_80021F3C* obj = fn_getObject(w->unk1C);
            if (obj != 0) {
                Struct_80007C74 d(obj->fn_matrix().pos);
                d -= pos;
                float dist = fn_length(d);
                if (dist < bestDist) {
                    bestDist = dist;
                    best = obj;
                }
            }
        }
    }
    return best;
}

// a - b
static inline Struct_80007C74 fn_minus(Struct_80007C74 a, const Struct_80007C74& b)
{
    a.z -= b.z;
    a.y -= b.y;
    a.x -= b.x;
    return a;
}

// 0x801A3424
void Struct_801A23A8::fn_801A3424(float dt, Struct_801A23A8_Weight* w, Struct_80021F3C* o)
{
    w->unk0.y += unk3C.unk8 * dt;
    Struct_80104D88_Matrix m = fn_matrix(o);
    Struct_80007C74 pos(m.unk0.pos);
    m.fn_identity();
    const Struct_80007C74& velocity = w->unk0;
    Struct_80007C74 to = velocity;
    to *= dt;
    Struct_80007C74 from = pos;
    pos += to;
    Struct_800146B8* world = fn_getCollision(o);
    if (world != 0) {
        to = pos;
        if (velocity.y > 0.0f) {
            to.y += unk3C.unk4;
        } else {
            to.y -= unk3C.unk4;
        }
        Struct_8000A870 hit;
        if (world->fn_80015018(&from, &to, &hit, 2, (unsigned int)o->unk60[0]) &&
            fabsf(hit.unk0.y) > 0.707f) {
            bool bounced = true;
            Struct_80007C74 old = w->unk0;
            w->unk0.y = old.y * -unk3C.unk0;
            if (fn_length(w->unk0) < 1.0f) {
                bounced = false;
                w->unk0 *= 0.0f;
            } else {
                Struct_80007C74 slow = w->unk0;
                fn_normalize(slow);
                w->unk0 -= slow;
            }
            pos = hit.unkC;
            Struct_80007C74 normal;
            normal.x = hit.unk0.x;
            normal.y = hit.unk0.y;
            normal.z = 0.0f;
            fn_normalize(normal);
            pos += normal * unk3C.unk4;
            if (bounced) {
                fn_801A5298("OnBounce", o, fn_length(old));
            }
            // Pushed away from the other weights lying about
            for (int i = 0; i < (int)unk8C.unk4; i++) {
                Struct_801A23A8_Weight* other = unk8C[i];
                if (other != w && other->unk24 == 0) {
                    Struct_80021F3C* p = fn_getObject(other->unk1C);
                    if (p != 0 && p != o) {
                        Struct_80007C74 d = fn_minus(pos, p->fn_matrix().pos);
                        d.y = 0.0f;
                        float len = fn_length(d);
                        if (len < 2.0f * unk3C.unk18) {
                            if (len > 1e-6f) {
                                d *= 1.0f / len;
                            } else {
                                d.x = fn_randRange(0.0f, 1.0f) - fn_randRange(0.0f, 1.0f);
                            }
                            d *= dt;
                            pos += d;
                        }
                    }
                }
            }
        }
    }
    fn_place(o, m, pos);
}

// Copies v to d
static inline void fn_copy(Struct_80007C74& d, const Struct_80007C74& v)
{
    d.y = v.y;
    d.z = v.z;
    d.x = v.x;
}

// 0x801A3DB0
void Struct_801A23A8::fn_801A3DB0(float dt, Struct_801A23A8_Weight* w, Struct_80021F3C* o)
{
    Struct_80021F3C* holder = 0;
    Struct_80104D88_Matrix m;
    Struct_80007C74 pos(m.unk0.pos);
    m.fn_identity();
    if (w->unk2C > -1 && w->unk30 > -1) {
        holder = fn_getObject(w->unk28);
        if (holder != 0 && holder->unk30 != 0) {
            Struct_8001DA18* anim = holder->unk30;
            Struct_80007C74 a = anim->fn_8002B0CC(w->unk2C, true);
            Struct_80007C74 b;
            fn_copy(b, anim->fn_8002B0CC(w->unk30, true));
            Struct_80007C74 right = fn_normalized(b - a);
            Struct_80007C74 mid = a;
            mid += b;
            mid *= 0.5f;
            pos = mid;
            Struct_80007C74 up(0.0f, 1.0f, 0.0f);
            if (w->unk34 > -1) {
                up = anim->fn_8002B0CC(w->unk34, true);
                up -= pos;
                fn_normalize(up);
            }
            Struct_801A5D60* player = static_cast<Struct_801A5D60*>(holder->unk34);
            if (player->unk39C == 4 && player->unk3F4 == 3) {
                up.y = 0.0f;
                fn_normalize(up);
            }
            fn_set(m.unk0.right, right);
            fn_set(m.unk0.up, up);
            fn_set(m.unk0.at, fn_cross(right, up));
        }
    }
    fn_place(o, m, pos);
}

// 0x801A4370
void Struct_801A23A8::fn_801A4370(float dt, Struct_801A23A8_Weight* w, Struct_80021F3C* o)
{
    Struct_80021F3C* holder = 0;
    Struct_80104D88_Matrix m;
    Struct_80007C74 pos(m.unk0.pos);
    m.fn_identity();
    if (w->unk2C > -1) {
        holder = fn_getObject(w->unk28);
        if (holder != 0 && holder->unk30 != 0) {
            Struct_8001DA18* anim = holder->unk30;
            pos = anim->fn_8002B0CC(w->unk2C, true);
            Struct_80007C74 dir(0.0f, 1.0f, 0.0f);
            if (w->unk30 > -1) {
                dir = anim->fn_8002B0CC(w->unk30, true);
                dir -= pos;
                fn_normalize(dir);
            }
            Struct_80007C74 right(0.0f, 0.0f, 1.0f);
            fn_set(m.unk0.right, right);
            fn_set(m.unk0.up, dir);
            fn_set(m.unk0.at, fn_cross(right, dir));
            pos -= dir * w->unk18;
        }
    }
    fn_place(o, m, pos);
}

// 0x801A4688
void Struct_801A23A8::fn_801A4688(float dt, Struct_801A23A8_Weight* w, Struct_80021F3C* o)
{
    bool off = true;
    float end = 4.0f * unk3C.unk4;
    if (w->unk18 < end) {
        w->unk18 += unk3C.unk28 * dt;
        if (w->unk18 >= end) {
            Struct_8002CF54* shape = o->fn_80022E30();
            Struct_80021F3C* holder = fn_getObject(w->unk28);
            fn_801A5508("OnClearBar", o, holder);
            shape->fn_8002D3D4();
            w->unk28 = 0;
            w->unk0 = fn_up(o);
            w->unk0 *= -unk3C.unk28;
        } else {
            off = false;
            if (w->unk2C > -1) {
                Struct_80021F3C* holder = fn_getObject(w->unk28);
                if (holder != 0 && holder->unk30 != 0) {
                    Struct_8001DA18* anim = holder->unk30;
                    Struct_80007C74 a = anim->fn_8002B0CC(w->unk2C, true);
                    Struct_80007C74 dir(0.0f, 1.0f, 0.0f);
                    if (w->unk30 > -1) {
                        dir = anim->fn_8002B0CC(w->unk30, true);
                        dir -= a;
                        fn_normalize(dir);
                    }
                    Struct_80104D88_Matrix m;
                    Struct_80007C74 right(0.0f, 0.0f, 1.0f);
                    fn_set(m.unk0.right, right);
                    fn_set(m.unk0.up, dir);
                    fn_set(m.unk0.at, fn_cross(right, dir));
                    a -= dir * w->unk18;
                    fn_place(o, m, a);
                }
            }
        }
    }
    if (off) {
        Struct_80104D88_Matrix m = fn_matrix(o);
        Struct_80007C74 pos(m.unk0.pos);
        w->unk0.y += unk3C.unk8 * dt;
        pos += w->unk0 * dt;
        if (pos.y < -1.0f) {
            w->unk24 = 4;
            w->unk3C = fn_randRange(unk3C.unk1C, unk3C.unk20);
            fn_801A5070("OnReturnStart", o);
            Struct_80021F3C* spot = fn_getObject(unk3C.unk3C[rand() % 4]);
            if (spot != 0) {
                pos = fn_posOf(spot);
            } else {
                pos.y += 1.5f;
            }
        }
        fn_place(o, m, pos);
    }
}

// 0x801A4C2C
void Struct_801A23A8::fn_801A4C2C(float dt, Struct_801A23A8_Weight* w, Struct_80021F3C* o)
{
    Struct_80104D88_Matrix m = fn_matrix(o);
    Struct_80007C74 pos(m.unk0.pos);
    Struct_80007C74 d = w->unkC;
    d -= pos;
    d.y = 0.0f;
    float dist = fn_length(d);
    if (dist < 1e-6f + w->unk3C * dt) {
        pos = w->unkC;
        w->unk24 = 0;
        w->unk0 = Struct_80007C74(0.0f, unk3C.unk24, 0.0f);
        fn_801A5070("OnReturnEnd", o);
    } else {
        float step = w->unk3C * dt;
        d *= 1.0f / dist;
        pos += d * step;
        Struct_80007C74 right(0.0f, 1.0f, 0.0f);
        fn_set(m.unk0.right, right);
        fn_set(m.unk0.at, d);
        fn_set(m.unk0.up, fn_cross(d, right));
        w->unk38 += unk3C.unk18 / w->unk3C;
        if (w->unk38 > 6.29f) {
            w->unk38 -= 6.29f;
        }
        Struct_80104D88_Matrix turn;
        float angle = -1.0f * w->unk38;
        turn.fn_identity();
        float s = sin(angle);
        float c = cos(angle);
        turn.unk0.right.x = c;
        turn.unk0.at.x = s;
        turn.unk0.at.z = c;
        turn.unk0.right.z = -s;
        fn_800953D0(&m.unk0, &turn.unk0);
    }
    Struct_800146B8* world = fn_getCollision(o);
    if (world != 0) {
        Struct_80007C74 top = pos;
        Struct_80007C74 bottom = pos;
        bottom.y -= 1.0f;
        top.y += 1.0f;
        Struct_8000A870 hit;
        if (world->fn_80015018(&top, &bottom, &hit, 2, (unsigned int)o->unk60[0]) &&
            fabsf(hit.unk0.y) > 0.707f) {
            pos.y = hit.unkC.y + unk3C.unk18;
        }
    }
    fn_place(o, m, pos);
}

// 0x801A5070
void Struct_801A23A8::fn_801A5070(const char* event, Struct_80021F3C* o)
{
    Struct_8004729C* script = o->unk24;
    if (script != 0) {
        if (gmCallScript::BeginObject(event, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::End();
        }
    }
}

// 0x801A5298
void Struct_801A23A8::fn_801A5298(const char* event, Struct_80021F3C* o, float value)
{
    Struct_8004729C* script = o->unk24;
    if (script != 0) {
        if (gmCallScript::BeginObject(event, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::AddParamFloat(value);
            gmCallScript::End();
        }
    }
}

// 0x801A5508
void Struct_801A23A8::fn_801A5508(const char* event, Struct_80021F3C* o, Struct_80021F3C* other)
{
    Struct_8004729C* script = o->unk24;
    if (script != 0) {
        if (gmCallScript::BeginObject(event, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            if (other != 0) {
                if (other->unk24 != 0) {
                    gmCallScript::AddParamUser(other->unk24->fn_8004724C());
                } else {
                    gmCallScript::AddParamNull();
                }
            } else {
                gmCallScript::AddParamNull();
            }
            gmCallScript::End();
        }
    }
}

// 0x801A580C
// WS_Manager_RegisterWeight(weight, velocity, size)
int fn_801A580C(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(3);
    Struct_801A23A8* station = fn_thisStation(a_thread);
    if (station == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, weight, 0);
    GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, velocity, 1);
    GM_CHECK_INT_PARAM(size, 2);
    if (weight != 0) {
        Struct_801A23A8_Weight* w = new Struct_801A23A8_Weight;
        w->unk1C = weight;
        w->unk0 = *velocity;
        w->unk20 = size - 1;
        if (w->unk20 < 0) {
            w->unk20 = 0;
        } else if (w->unk20 > 2) {
            w->unk20 = 2;
        }
        w->unkC = fn_posOf(weight);
        Struct_80007C74 jitter(fn_randRange(-1.0f, 1.0f), 0.0f, fn_randRange(-1.0f, 1.0f));
        w->unkC += jitter;
        station->unk8C.fn_80009A94(w);
    }
    return GM_OK;
}

// 0x801A5AD4
// IThink_WS_Manager_UnregisterWeight(weight): takes the weight out of the station's list
int fn_801A5AD4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_801A23A8* station = fn_thisStation(a_thread);
    if (station == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, weight, 0);
    for (unsigned int i = 0; i < station->unk8C.unk4; i++) {
        Struct_801A23A8_Weight* e = station->unk8C.unk0[i];
        if (fn_getObject(e->unk1C) == weight) {
            station->unk8C.fn_removeAt(i);
            delete e;
        }
    }
    return GM_OK;
}

// The station's script functions (registered by fn_801A5C40)
gmFunctionEntry lbl_8039DDD0[] = {
    {"WS_Manager_RegisterWeight", fn_801A580C},
    {"WS_Manager_UnregisterWeight", fn_801A5AD4},
};

// 0x801A5C40
// Registers the weight station's functions
void fn_801A5C40(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039DDD0, 2);
}
