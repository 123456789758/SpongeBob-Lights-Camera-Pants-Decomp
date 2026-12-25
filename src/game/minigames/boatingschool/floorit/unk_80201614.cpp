// Floor It: The car race's behaviour part, which drives a car: from the pad or by the computer,
// with its collisions with walls and cars, its shadow, animations and script functions. The file
// name and the names in it are made up.
// NON-MATCHING: 15 functions

#include "game/minigames/boatingschool/floorit/unk_80201614.h"
#include "game/minigames/boatingschool/floorit/unk_80201508.h"
#include "game/minigames/boatingschool/floorit/unk_80210378.h"
#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/camera/unk_8004CF80.h"
#include "game/players/unk_800BE874.h"
#include "engine/physics/unk_8000C478.h"
#include "engine/physics/unk_8001EBCC.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/world/unk_8006E550.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/memory/unk_8009597C.h"
#include "game/unk_ids.h"
#include "engine/physics/unk_800122D4.h"
#include "gmCallScript.h"

extern Struct_8006FB30* lbl_804E675C;

// The engine's sphere tests take the other vector type (as in unk_8000B97C.cpp)
#define VEC(v) reinterpret_cast<Struct_800059D4*>(v)
void fn_80094840(RwMatrix* m);
void fn_800953D0(RwMatrix* m, const RwMatrix* b);

inline Struct_80007C74::Struct_80007C74() {}

// Where o is
static inline const Struct_80201614_Matrix& fn_matrix(const Struct_80021F3C* o)
{
    return reinterpret_cast<const Struct_80201614_Matrix&>(o->unk6C->unk10);
}

// p turned by m (m's position is added too)
static inline void fn_transform(Struct_80007C74* v, const Struct_80201614_Matrix& m)
{
    float x = m.unk30.x + (v->x * m.unk0.x + v->y * m.unk10.x + v->z * m.unk20.x);
    float y = m.unk30.y + (v->x * m.unk0.y + v->y * m.unk10.y + v->z * m.unk20.y);
    float z = m.unk30.z + (v->x * m.unk0.z + v->y * m.unk10.z + v->z * m.unk20.z);
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline void fn_setIdentity(Struct_80201614_Matrix* m)
{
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
}

// v times s
static inline Struct_80007C74 fn_scaled(const RwV3d& v, float s)
{
    Struct_80007C74 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    return r;
}

// Takes out m's position
static inline void fn_clearPosition(Struct_80201614_Matrix* m)
{
    m->unk30.x = 0.0f;
    m->unk30.y = 0.0f;
    m->unk30.z = 0.0f;
}

// m's inverse
static inline void fn_getInverse(Struct_80201614_Matrix* out, const Struct_80201614_Matrix& m)
{
    *out = m;
    fn_80094840(&out->rw);
}

// x, but at least lo
static inline float fn_atLeast(float x, float lo)
{
    float result = x;
    if (x < lo) {
        result = lo;
    }
    return result;
}

// Makes v a unit vector (zero if it has no length)
static inline void fn_normalize(Struct_80007C74* v)
{
    float length = fn_length(*v);
    if (length == 0.0f) {
        v->x = v->y = v->z = 0.0f;
    } else {
        *v *= 1.0f / length;
    }
}

// From a to b by f
static inline void fn_blend(Struct_80007C74* out, const Struct_80007C74& a,
                            const Struct_80007C74& b, float f)
{
    *out = b * f;
    *out += a * (1.0f - f);
}

// v brought f closer to 0
static inline void fn_slow(float* v, float f)
{
    if (fabsf(*v) > f) {
        if (*v > 0.0f) {
            *v -= f;
        } else {
            *v += f;
        }
    } else {
        *v = 0.0f;
    }
}

static inline bool fn_held(Struct_80029550* pad, int button)
{
    int b = pad->unkC != 0 ? pad->unkC[button] : button;
    return (pad->unk18 & (1 << b)) != 0;
}

// m turned by angle round its up axis
static inline void fn_turn(Struct_80201614_Matrix* m, float angle)
{
    float s = sin(angle);
    float c = cos(angle);
    Struct_80007C74 right(m->unk0);
    Struct_80007C74 at(m->unk20);
    m->unk20.x = right.x * s + at.x * c;
    m->unk20.y = right.y * s + at.y * c;
    m->unk20.z = right.z * s + at.z * c;
    m->unk0.x = right.x * c + at.x * -s;
    m->unk0.y = right.y * c + at.y * -s;
    m->unk0.z = right.z * c + at.z * -s;
}

// The car of the object the script function was called on (0 if it isn't one)
static inline Struct_80201614* fn_this(gmThread* a_thread)
{
    Struct_80021F3C* o = static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks());
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x69u) {
        return 0;
    }
    return static_cast<Struct_80201614*>(o->unk34);
}

// 0x80201614
Struct_80201614::Struct_80201614()
{
    unk8E4 = 0;
}

// 0x802017D4
Struct_80201614::~Struct_80201614()
{
}

// 0x80201858
Struct_80201614* fn_80201858(Struct_80201508* o, Struct_80201858_Data* data)
{
    // NON-MATCHING: first draft
    Struct_80201614* car = fn_80207BF8(static_cast<Struct_80201614*>(fn_800959F4(sizeof(Struct_80201614), 0)));
    car->fn_vt10(o);
    car->fn_800BEBE8(data, data->unkDC == 0);
    car->unk4EC = data->unkC4;
    car->unk4F4 = data->unkC8;
    car->unk4F8 = data->unkCC;
    car->unk4FC = data->unkD0;
    car->unk500 = data->unkD4;
    car->unk508 = data->unkDC;
    car->unk50C = data->unkE0;
    car->unk510 = data->unkE4;
    car->unk514 = data->unkE8;
    car->unk518 = 0.01745329f * data->unkEC;
    car->unk51C = 0.01745329f * data->unkF0;
    car->unk520 = data->unkF4;
    car->unk524 = data->unkF8;
    car->unk528 = data->unkFC;
    car->unk52C = data->unk100;
    car->unk53C = data->unk104;
    car->unk530 = data->unk108;
    car->unk534 = data->unk10C;
    car->unk538 = data->unk110;
    car->unk540 = data->unk114;
    car->unk544 = data->unk118;
    car->unk548 = data->unk11C;
    car->unk54C = data->unk120;
    car->unk550 = data->unk124;
    car->unk554 = data->unk128;
    car->unk558 = data->unk12C;
    car->unk55C = data->unk130;
    car->unk560 = data->unk134;
    car->unk564 = data->unk138;
    car->unk568 = data->unk13C;
    car->unk56C = data->unk140;
    car->unk570 = data->unk144;
    car->unk574 = data->unk148;
    car->unk578 = data->unk14C;
    car->unk57C = car->unk574;
    car->unk580 = car->unk578;
    car->unk584 = data->unk150;
    car->unk588 = data->unk154;
    car->unk58C = data->unk158;
    car->unk590 = data->unk15C;
    car->unk594 = data->unk160;
    car->unk598.unk14 = data->unk168;
    car->unk814.unk4C = data->unk164;
    car->unk814.unk50 = data->unk16C;
    car->unk814.unk54 = data->unk170;
    car->unk504 = data->unkD8;
    car->unk5C0 = fn_matrix(o);
    car->unk810 = false;
    fn_80207B5C(lbl_804E6770);
    return car;
}

// 0x80201AF4
void Struct_80201614::fn_vt0C()
{
    this->~Struct_80201614();
    fn_80095A24(this);
}

// 0x80201B38
// Switches it on: joins the race, and places the spheres over the car
bool Struct_80201614::fn_vt14()
{
    // NON-MATCHING: first draft
    bool result = Struct_800BE874::fn_vt14();
    Struct_80021F3C* race = fn_object()->unk50->fn_8005E4E0(unk4EC);
    if (race != 0 && race->fn_vt44() == 0x6Du) {
        unk4F0 = race;
        Struct_802103FC* cars = static_cast<Struct_802103FC*>(race->unk34);
        cars->fn_80210540(Struct_80026CAC(fn_object()));
    }
    float step = 2.0f * unk4F4 / 13.0f;
    float z = unk4F4 - step;
    float minRadius = 0.707f * step;
    for (int i = 0; i < 12; i++) {
        float half = unk4F8 * 0.5f;
        float radius = half;
        float sz = z;
        if (i % 2 != 0) {
            sz = z + step;
        }
        float nose = unk4F4 - unk4FC;
        if (sz > nose) {
            radius *= 1.0f - (sz - nose) / unk4FC;
        } else if (i >= 10) {
            radius *= 0.8f;
        }
        if (radius < minRadius) {
            sz -= (minRadius - radius) / 0.707f;
        }
        if (i % 2 != 0) {
            unk600[i].unk0 = Struct_80007C74(-1.0f * radius, 0.25f + half, sz);
        } else {
            unk600[i].unk0 = Struct_80007C74(radius, 0.25f + half, sz);
        }
        unk600[i].unk0.z -= unk500;
        unk600[i].unk24 = radius;
        z -= step;
    }
    return result;
}

// 0x80201CE4
void Struct_80201614::fn_vt18()
{
    Struct_800BE874::fn_vt18();
}

// 0x80201D04
// Names the animations
void Struct_80201614::fn_vt58()
{
    unk39C[0].unk14 = 2;
    unk39C[0].unk28 = "Idle";
    unk39C[1].unk14 = 2;
    unk39C[1].unk28 = "TurnL";
    unk39C[2].unk14 = 2;
    unk39C[2].unk28 = "TurnR";
    unk39C[3].unk14 = 2;
    unk39C[3].unk28 = "FastIdle";
    unk39C[4].unk14 = 2;
    unk39C[4].unk28 = "FastTurnL";
    unk39C[5].unk14 = 2;
    unk39C[5].unk28 = "FastTurnR";
    unk39C[6].unk14 = 2;
    unk39C[6].unk28 = "Spinning";
}

// 0x80201DF0
void Struct_80201614::fn_80201DF0()
{
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    unk68.fn_8001CE00(o->unk30);
    bool spinning = !unk814.unk65;
    if (!spinning && unk814.unk60 > 0.000001f) {
        if (unk814.unk0.fn_lengthSq() > 0.000001f) {
            Struct_80007C74 v = unk814.unk0;
            fn_normalize(&v);
            const RwV3d& at = o->unk6C->unk10.unk20;
            spinning = v.x * at.x + v.y * at.y + v.z * at.z < 0.866f;
        }
    }
    if (spinning) {
        unk39C[6].unkC = 1.0f;
    } else if (unk814.unk1C > 0.5f * unk50C) {
        if (unk814.unk18 > 0.5f) {
            unk39C[4].unkC = 1.0f;
        } else if (unk814.unk18 < -0.5f) {
            unk39C[5].unkC = 1.0f;
        } else {
            unk39C[3].unkC = 1.0f;
        }
    } else if (unk814.unk18 > 0.5f) {
        unk39C[1].unkC = 1.0f;
    } else if (unk814.unk18 < -0.5f) {
        unk39C[2].unkC = 1.0f;
    } else {
        unk39C[0].unkC = 1.0f;
    }
    unk68.fn_8001CE54();
}

// 0x8020205C
void Struct_80201614::fn_vt2C(float dt)
{
    // NON-MATCHING: first draft
    bool was = unk598.unk24;
    unk598.unk24 = false;
    fn_8020280C(dt);
    if (unk8E4 != 1) {
        fn_80205A6C(dt);
    } else {
        fn_802060E8(dt);
    }
    fn_80203F68(dt);
    fn_80205354(dt);
    fn_802056F0();
    fn_80201DF0();
    fn_vt70(dt);
    unk598.unk18 = unk598.unk1C * dt + unk598.unk18;
    unk598.unk18 = fmod(unk598.unk18, 6.283185307179586);
    if (unk598.unk24) {
        if (unk598.unk1C < unk598.unk20) {
            unk598.unk1C += (unk598.unk20 - unk598.unk1C) * (dt / 0.25f);
            if (unk598.unk20 < unk598.unk1C) {
                unk598.unk1C = unk598.unk20;
            }
        }
        if (!was) {
            Struct_80021F3C* sound = fn_getObject(unk598.unk4);
            if (sound == 0) {
                unk598.unk24 = false;
                // the sound is on the driver (the type 1 child of its object's first child)
                Struct_8002CF54* driver = fn_object()->fn_80022E30()->fn_80023FC0();
                if (driver != 0) {
                    while (driver != 0 && driver->fn_80023F9C()->fn_vt44() != 1u) {
                        driver = driver->fn_80023FAC();
                    }
                    if (driver != 0) {
                        Struct_8002CF54* c = driver->fn_80023FC0();
                        for (; c != 0; c = c->fn_80023FAC()) {
                            Struct_80021F3C* child = c->fn_80023F9C();
                            if (child->fn_vt44() == 2u && child->unk38 != 0 &&
                                child->unk38->fn_vt40() == 4) {
                                unk598.unk4 = c->fn_80023F9C();
                                break;
                            }
                        }
                    }
                }
            } else {
                fn_80206A18("OnThrottleOpen");
                if (sound->unk38 != 0) {
                    static_cast<Struct_80044C10*>(sound->unk38)->fn_800454D4(true);
                }
            }
        }
    } else {
        if (unk598.unk1C > 0.0f) {
            unk598.unk1C -= unk598.unk1C * (dt / 0.25f);
            if (unk598.unk1C < 0.0f) {
                unk598.unk1C = 0.0f;
            }
        }
        if (was) {
            Struct_80021F3C* sound = fn_getObject(unk598.unk4);
            if (sound == 0) {
                unk598.unk24 = true;
            } else {
                fn_80206A18("OnThrottleClose");
                if (sound->unk38 != 0) {
                    static_cast<Struct_80044C10*>(sound->unk38)->fn_800454D4(false);
                }
            }
        }
    }
    Struct_80021F3C* spinner = fn_getObject(unk598.unkC);
    if (spinner == 0) {
        Struct_8002CF54* c = fn_object()->fn_80022E30()->fn_80023FC0();
        if (c != 0) {
            while (c != 0 && c->fn_80023F9C()->fn_vt44() != 1u) {
                c = c->fn_80023FAC();
            }
            if (c != 0) {
                for (c = c->fn_80023FC0(); c != 0; c = c->fn_80023FAC()) {
                    Struct_80021F3C* child = c->fn_80023F9C();
                    if (child->fn_vt44() == 1u) {
                        unk598.unkC = child;
                        break;
                    }
                }
            }
        }
    } else {
        Struct_80201614_Matrix m = fn_matrix(spinner);
        Struct_80007C74 pos(m.unk30);
        float angle = unk598.unk18;
        fn_setIdentity(&m);
        float s = sin(angle);
        float c = cos(angle);
        m.unk0.x = c;
        m.unk0.y = s;
        m.unk10.x = -s;
        m.unk10.y = c;
        m.unk30.x = pos.x;
        m.unk30.y = pos.y;
        m.unk30.z = pos.z;
        m.unkC &= ~0x20000;
        RwFrameTransform(spinner->unk6C, &m.rw, 0);
    }
}

// 0x80202624
void Struct_80201614::fn_80202624()
{
    // NON-MATCHING: first draft
    unk814.unk0.x = 0.0f;
    unk814.unk0.y = 0.0f;
    unk814.unk0.z = 0.0f;
    unk814.unkC = 0.0f;
    unk814.unk10 = 0.0f;
    unk814.unk1C = 0.0f;
    unk814.unk20 = 0.0f;
    unk814.unk3C = -1.0f;
    unk814.unk40 = unk56C;
    unk814.unk14 = 0.0f;
    unk814.unk18 = 0.0f;
    unk814.unk65 = true;
    unk5C0 = fn_matrix(fn_object());
    Struct_80030D80* collision = fn_object()->unk2C;
    if (collision != 0) {
        Struct_8001ED98* world = fn_object()->unk50->unk58;
        if (world != 0) {
            world->fn_800145E8(collision->unk14);
            const RwV3d& p = fn_object()->unk6C->unk10.unk30;
            Struct_80007C74 pos(p.x + collision->unk8.x, p.y + collision->unk8.y,
                                p.z + collision->unk8.z);
            unsigned int key = (unsigned int)fn_object()->unk60[0];
            collision->unk14->fn_80009ECC(&pos);
            Struct_80007C74 pad(0.5f, 0.5f, 0.5f);
            if (!world->fn_80014390(collision->unk14, &pad, key)) {
                Struct_80007C74 wide(2.5f, 1.5f, 2.5f);
                world->fn_80014390(collision->unk14, &wide, key);
            }
        }
    }
}

// 0x802027F8
void Struct_80201614::fn_802027F8()
{
    unk814.unk40 += unk570;
}

// 0x8020280C
void Struct_80201614::fn_8020280C(float dt)
{
    // NON-MATCHING: first draft
    if (dt < 0.000001f) {
        return;
    }
    Struct_80201614_Matrix rotation = unk5C0;
    fn_clearPosition(&rotation);
    Struct_80201614_Matrix inverse;
    fn_getInverse(&inverse, rotation);

    fn_transform(&unk814.unk0, inverse);
    unk814.unk1C = unk814.unk0.z;
    unk814.unk20 = unk814.unk0.x;
    unk814.unk0.y = 0.0f;

    fn_slow(&unk814.unk0.x, unk52C * dt);
    float f = dt * (unk814.unk0.x * fn_800BF968(0, false, unk150));
    if (unk814.unk58 > 0.0f) {
        f *= unk544;
    } else if (!unk814.unk65) {
        f *= unk544;
    }
    if (unk814.unk60 > 0.000001f) {
        f *= unk544;
    }
    unk814.unk0.x -= f;

    fn_slow(&unk814.unk0.z, unk524 * dt);
    unk814.unk0.z -= dt * (unk528 * unk814.unk0.z);
    if (unk814.unk58 < 0.000001f) {
        float c = cos(unk814.unk10 * dt);
        float lost = (1.0f - c) * unk814.unk0.z * unk53C;
        if (fabsf(lost) > fabsf(unk814.unk0.z)) {
            lost = unk814.unk0.z;
        }
        unk814.unk0.z -= lost;
    } else if (unk814.unk58 < 0.5f * unk540) {
        bool turn = false;
        if (unk814.unk0.x > 0.000001f) {
            turn = unk814.unk10 > 0.5f * unk518;
        } else if (unk814.unk0.x < -0.000001f) {
            turn = unk814.unk10 < -0.5f * unk518;
        }
        if (turn) {
            unk814.unk58 = 0.000001f;
            float x = unk814.unk0.x;
            float push = unk54C * fabsf(x);
            unk814.unk0.x = x * (1.0f - unk54C);
            if (unk814.unk0.z > 0.0f) {
                unk814.unk0.z += push;
            } else {
                unk814.unk0.z -= push;
            }
        }
    }
    fn_transform(&unk814.unk0, rotation);

    fn_slow(&unk814.unkC, unk530 * dt);
    unk814.unkC -= dt * (unk534 * unk814.unkC);
    if (unk814.unk60 > 0.000001f) {
        unk814.unkC += unk814.unk5C;
        unk814.unk60 -= dt;
    }
    if (unk598.unk10 != 0) {
        Struct_80007C74 v = unk814.unk0;
        Struct_80007C74 d = v * unk814.unk4C;
        d *= dt;
        if (d.fn_lengthSq() > v.fn_lengthSq()) {
            d = v;
        }
        unk814.unk0 -= d;
    }
    if (unk598.unk25 || unk598.unk26) {
        Struct_80007C74 v = unk814.unk0;
        Struct_80007C74 d = v * unk814.unk50;
        if (unk598.unk26) {
            d *= 0.5f;
        }
        d *= dt;
        if (d.fn_lengthSq() > v.fn_lengthSq()) {
            d = v;
        }
        unk814.unk0 -= d;
    }
}

// 0x80202E3C
void Struct_80201614::fn_80202E3C(float dt)
{
    // NON-MATCHING: first draft
    if (!unk810) {
        unk810 = true;
        Struct_80201614_Matrix next = unk5C0;
        Struct_80007C74 middle(next.unk30);
        middle += unk814.unk0 * dt;
        fn_turn(&next, unk814.unk10 * dt);
        // it turns round a point ahead of its middle
        Struct_80007C74 before = fn_scaled(unk5C0.unk20, unk504);
        Struct_80007C74 after = fn_scaled(next.unk20, unk504);
        middle -= after - before;
        next.unk30.x = middle.x;
        next.unk30.y = middle.y;
        next.unk30.z = middle.z;
        fn_turn(&next, unk814.unkC * dt);
        float x = unk5C0.unk30.x;
        float z = unk5C0.unk30.z;
        for (int i = 0; i < 12; i++) {
            Struct_80207B8C& s = unk600[i];
            s.unkC = s.unk0;
            fn_transform(&s.unkC, unk5C0);
            s.unk18 = s.unk0;
            fn_transform(&s.unk18, next);
            Struct_80007C74 d = s.unk18 - s.unkC;
            if (d.fn_lengthSq() > 0.0f) {
                Struct_80007C74 out(s.unk18.x - x, 0.0f, s.unk18.z - z);
                d.y = 0.0f;
                s.unk28 = fn_dot(out, d) >= -0.000001f;
            } else {
                s.unk28 = false;
            }
        }
    }
}

// 0x802032B8
float Struct_80201614::fn_802032B8(float dt)
{
    // NON-MATCHING: first draft
    float best = dt;
    int hitSphere = -1;
    Struct_80007C74 normal;
    Struct_8001ED98* world = fn_object()->unk50->unk58;
    if (world != 0) {
        float radius = 1.1f * unk4F4;
        Struct_80007C74 from(unk5C0.unk30);
        from.y += 1.1f * radius;
        const Struct_80007C74& v = unk814.unk0 * 2.0f;
        Struct_80007C74 to = from + v * dt;
        Struct_8000A870 hit;
        if (world->fn_80015144(radius, &from, &to, &hit, 6,
                               (unsigned int)fn_object()->unk60[0])) {
            fn_80202E3C(dt);
            for (int i = 0; i < 12; i++) {
                Struct_80207B8C& s = unk600[i];
                if (s.unk28 && world->fn_80015144(s.unk24, &s.unkC, &s.unk18, &hit, 6,
                                                  (unsigned int)fn_object()->unk60[0])) {
                    float time = hit.unk18 * dt;
                    if (time < best) {
                        best = time;
                        hitSphere = i;
                        normal = hit.unk0;
                    }
                }
            }
        }
    }
    unk814.unk24 = hitSphere;
    unk814.unk28 = normal;
    return best;
}

// 0x80203480
float Struct_80201614::fn_80203480(float t, float dt)
{
    // NON-MATCHING: first draft
    unk814.unk34 = -1;
    unk814.unk38 = -1;
    float best = t;
    Struct_80021F3C* race = fn_getObject(unk4F0);
    if (race != 0 && race->fn_vt44() == 0x6Du) {
        float part = t / dt;
        Struct_802103FC* director = static_cast<Struct_802103FC*>(race->unk34);
        Struct_80007C74 pts[12];
        if (unk810) {
            for (int i = 0; i < 12; i++) {
                if (unk600[i].unk28) {
                    fn_blend(&pts[i], unk600[i].unkC, unk600[i].unk18, part);
                }
            }
        }
        Struct_80201614_Matrix mine = unk5C0;
        Struct_80021F3C* me = fn_object();
        Struct_80007C74 pos(mine.unk30);
        for (int k = 0; k < 5; k++) {
            Struct_80021F3C* o = director->fn_8021056C(k);
            if (o != 0 && o != me && o->fn_vt44() == 0x69u) {
                Struct_80201614* car = static_cast<Struct_80201614*>(o->unk34);
                Struct_80201614_Matrix theirs = car->unk5C0;
                if (fn_length(Struct_80007C74(theirs.unk30) - pos) < 2.5f * unk4F4) {
                    if (!unk810) {
                        fn_80202E3C(t);
                        for (int i = 0; i < 12; i++) {
                            if (unk600[i].unk28) {
                                pts[i] = unk600[i].unk18;
                            }
                        }
                    }
                    theirs = car->unk5C0;
                    for (int j = 0; j < 12; j++) {
                        Struct_80207B8C& other = car->unk600[j];
                        Struct_80007C74 p = other.unk0;
                        fn_transform(&p, theirs);
                        for (int i = 0; i < 12; i++) {
                            Struct_80207B8C& s = unk600[i];
                            if (s.unk28) {
                                pts[i].y = p.y;
                                s.unkC.y = p.y;
                                float time;
                                Struct_80007C74 point;
                                if (fn_8001231C(VEC(&s.unkC), VEC(&pts[i]), VEC(&p), VEC(&p),
                                                &time, VEC(&point), s.unk24, other.unk24)) {
                                    time *= t;
                                    if (time < best) {
                                        unk814.unk34 = i;
                                        unk814.unk38 = k;
                                        best = time;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return best;
}

// 0x80203C28
void Struct_80201614::fn_80203C28(Struct_80007C74* point, const Struct_80007C74* push)
{
    // NON-MATCHING: first draft
    float length = fn_length(*push);
    float speed = length;
    if (length < 0.000001f) {
        speed = 0.000001f;
    }
    Struct_80007C74 n = *push * (1.0f / speed);
    Struct_80201614_Matrix m = unk5C0;
    Struct_80007C74 side = fn_cross(n, Struct_80007C74(0.0f, 1.0f, 0.0f));
    Struct_80007C74 d(m.unk30);
    d -= *point;
    float reach = fabsf(fn_dot(side, d));
    float arm = reach;
    if (reach < 0.5f) {
        arm = 0.5f;
    }
    float spin = speed / (2.0f * arm);
    fn_clearPosition(&m);
    fn_80094840(&m.rw);
    fn_transform(&n, m);
    if (fn_dot(n, Struct_80007C74(0.0f, 0.0f, 1.0f)) <
        fn_dot(n, Struct_80007C74(0.0f, 0.0f, -1.0f))) {
        if (n.x < 0.0f) {
            spin *= -1.0f;
        }
    } else if (n.x > 0.0f) {
        spin *= -1.0f;
    }
    unk814.unkC = spin;
}

// 0x80203F68
void Struct_80201614::fn_80203F68(float dt)
{
    // NON-MATCHING: first draft
    if (dt < 0.000001f) {
        return;
    }
    Struct_80021F3C* me = fn_object();
    Struct_80201614_Matrix turn;
    fn_setIdentity(&turn);
    float yaw = dt * (unk814.unk10 * unk538);
    float s = sin(yaw);
    float c = cos(yaw);
    turn.unk0.x = c;
    turn.unk0.z = -s;
    turn.unk20.x = s;
    turn.unk20.z = c;
    fn_transform(&unk814.unk0, turn);
    unk810 = false;
    float t = fn_802032B8(dt);
    t = fn_80203480(t, dt);
    if (unk814.unk34 >= 0) {
        unk814.unk24 = -1;
    }
    Struct_80201614_Matrix next = unk5C0;
    Struct_80007C74 middle(next.unk30);
    middle += unk814.unk0 * t;
    fn_turn(&next, unk814.unk10 * t);
    // it turns round a point ahead of its middle
    Struct_80007C74 before = fn_scaled(unk5C0.unk20, unk504);
    Struct_80007C74 after = fn_scaled(next.unk20, unk504);
    middle -= after - before;
    next.unk30.x = middle.x;
    next.unk30.y = middle.y;
    next.unk30.z = middle.z;
    fn_turn(&next, unk814.unkC * t);
    unk5C0 = next;
    bool correct = true;
    if (unk814.unk34 >= 0) {
        t = 0.0f;
        Struct_80021F3C* race = fn_getObject(unk4F0);
        if (race != 0 && race->fn_vt44() == 0x6Du) {
            Struct_80021F3C* o =
                static_cast<Struct_802103FC*>(race->unk34)->fn_8021056C(unk814.unk38);
            if (o != 0) {
                Struct_80201614* car = static_cast<Struct_80201614*>(o->unk34);
                Struct_80007C74 pos(unk5C0.unk30);
                Struct_80007C74 pos2(car->unk5C0.unk30);
                if (unk508 != 0) {
                    Struct_80007C74 push = pos2 - pos;
                    fn_normalize(&push);
                    push *= unk568;
                    Struct_80207B8C& sphere = unk600[unk814.unk34];
                    car->unk814.unk0 = sphere.unk18 - sphere.unkC;
                    car->unk814.unk0 *= 1.0f / dt;
                    car->unk814.unk0 += push;
                    fn_normalize(&push);
                    unk814.unk0 += push * -1.0f;
                } else if (car->unk508 != 0) {
                    unk814.unk28 = pos - pos2;
                    fn_normalize(&unk814.unk28);
                    correct = false;
                    unk814.unk24 = unk814.unk34;
                    car->unk814.unk0 += unk814.unk28 * -1.0f;
                } else {
                    Struct_80007C74 away = pos - pos2;
                    fn_normalize(&away);
                    Struct_80007C74 mine = car->unk814.unk0 - unk814.unk0;
                    mine *= unk55C;
                    Struct_80007C74 theirs = unk814.unk0 - car->unk814.unk0;
                    theirs *= unk55C;
                    unk814.unk0 += mine;
                    car->unk814.unk0 += theirs;
                    Struct_80207B8C& sphere = unk600[unk814.unk24];
                    Struct_80007C74 point;
                    fn_blend(&point, sphere.unkC, sphere.unk18, t / dt);
                    Struct_80007C74 push = mine * unk560;
                    fn_80203C28(&point, &push);
                    push = theirs * 1.0f;
                    car->fn_80203C28(&point, &push);
                    away *= unk564;
                    unk814.unk0 += away;
                    car->unk814.unk0 -= away;
                    fn_80206EC0("OnCarHit", o, fn_length(theirs));
                    car->fn_80206EC0("OnCarHit", me, fn_length(mine));
                }
            }
        }
    }
    if (unk814.unk24 >= 0) {
        float bounce = unk550;
        unk814.unk0 = unk600[unk814.unk24].unk18 - unk600[unk814.unk24].unkC;
        unk814.unk0 *= 1.0f / dt;
        float speed = fn_atLeast(fn_length(unk814.unk0), 0.01f);
        unk814.unk0 *= 1.0f / speed;
        float d = fn_dot(unk814.unk0, unk814.unk28);
        unk814.unk0 -= unk814.unk28 * (2.0f * d);
        unk814.unk0 *= speed;
        float into = -1.0f * d;
        fn_80206C48("OnWallHit", speed * into);
        float before = fn_length(unk814.unk0);
        unk814.unk0 -= unk814.unk0 * (into * (1.0f - bounce));
        if (correct) {
            Struct_80207B8C& sphere = unk600[unk814.unk24];
            Struct_80007C74 point;
            fn_blend(&point, sphere.unkC, sphere.unk18, t / dt);
            Struct_80007C74 push =
                unk814.unk28 * ((before - fn_length(unk814.unk0)) * unk554);
            fn_80203C28(&point, &push);
        }
        unk814.unk0 += unk814.unk28 * unk558;
    }
    me->unk2C->fn_80030BD8(&unk5C0.rw, false, false);
}

// 0x80205354
void Struct_80201614::fn_80205354(float dt)
{
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_80201614_Matrix m = unk5C0;
    Struct_80201614_Matrix inverse = m;
    fn_clearPosition(&inverse);
    fn_80094840(&inverse.rw);
    Struct_80007C74 local = unk814.unk0;
    fn_transform(&local, inverse);
    float a = unk58C;
    float b = unk590;
    if (unk598.unk25 || unk598.unk26) {
        a *= unk814.unk54;
        b *= unk814.unk54;
    }
    unk814.unk44 = dt * (local.z * a) + unk814.unk44;
    unk814.unk44 = fmod(unk814.unk44, 6.3);
    unk814.unk48 = dt * (local.z * b) + unk814.unk48;
    unk814.unk48 = fmod(unk814.unk48, 6.3);
    float bob2 = cos(unk814.unk48);
    float pitch = unk594 * ((float)cos(unk814.unk44) - bob2);
    Struct_80201614_Matrix turn;
    fn_setIdentity(&turn);
    float s = sin(pitch);
    float c = cos(pitch);
    turn.unk10.y = c;
    turn.unk10.z = s;
    turn.unk20.y = -s;
    turn.unk20.z = c;
    fn_800953D0(&m.rw, &turn.rw);
    float roll = unk588 * local.x;
    fn_setIdentity(&turn);
    s = sin(roll);
    c = cos(roll);
    turn.unk0.x = c;
    turn.unk0.y = s;
    turn.unk10.x = -s;
    turn.unk10.y = c;
    fn_800953D0(&m.rw, &turn.rw);
    m.unkC &= ~0x20000;
    m.unk30.y += fabsf(turn.unk30.y + 0.0f * turn.unk20.y + unk4F8 * turn.unk0.y +
                       0.0f * turn.unk10.y);
    RwFrameTransform(o->unk6C, &m.rw, 0);
}

// 0x802056F0
void Struct_80201614::fn_802056F0()
{
    // NON-MATCHING: first draft
    Struct_80021F3C* shadow = fn_getObject(unk598.unk8);
    if (shadow != 0) {
        Struct_80201614_Matrix m = unk5C0;
        Struct_80007C74 pos = Struct_80007C74(m.unk30);
        pos -= fn_scaled(m.unk20, unk500);
        Struct_8001ED98* world = fn_object()->unk50->unk58;
        if (world != 0) {
            Struct_80007C74 top = pos;
            Struct_80007C74 bottom = pos;
            top.y += 1.0f;
            bottom.y -= 1.0f;
            Struct_8000A870 hit;
            if (world->fn_80015018(&top, &bottom, &hit, 6, (unsigned int)fn_object()->unk60[0])) {
                pos = hit.unkC;
                pos += hit.unk0 * 0.02f;
            } else {
                hit.unk24 = 0;
                pos = bottom;
            }
            bool wasOffRoad = unk598.unk25;
            unk598.unk25 = false;
            bool wasOnRipple = unk598.unk26;
            unk598.unk26 = false;
            if (hit.unk24 != 0) {
                Struct_8000DBA0 poly;
                if (hit.unk24->fn_8000A5D4(hit.unk1C, &poly)) {
                    Struct_8001EBCC_Material* material =
                        world->fn_8001F7B8(poly.unk14);
                    if (material != 0) {
                        if (material->unkC < 0.5f) {
                            unk598.unk25 = true;
                        } else if (material->unkC > 1.5f) {
                            unk598.unk26 = true;
                        }
                    }
                }
            }
            if (wasOffRoad) {
                if (!unk598.unk25) {
                    fn_80206A18("OnCarOnRoad");
                }
            } else if (unk598.unk25) {
                fn_80206A18("OnCarOffRoad");
            }
            if (wasOnRipple) {
                if (!unk598.unk26) {
                    fn_80206A18("OnCarOffRipple");
                }
            } else if (unk598.unk26) {
                fn_80206A18("OnCarOnRipple");
            }
        }
        m.unk30.x = pos.x;
        m.unk30.y = pos.y;
        m.unk30.z = pos.z;
        m.unkC &= ~0x20000;
        RwFrameTransform(shadow->unk6C, &m.rw, 0);
    } else {
        unk598.unk8 = fn_object()->unk50->fn_vt48(
            unk598.unk14, 0, *(const char**)((char*)fn_object()->unk60[0]->unk2C + 8), false);
    }
}

// Moves the steering towards where it's heading
inline void Struct_80201614::fn_steer(float dt)
{
    if (fabsf(unk814.unk18 - unk814.unk14) > 0.000001f) {
        if (unk814.unk18 < unk814.unk14) {
            unk814.unk18 += unk51C * dt;
            if (unk814.unk18 > unk814.unk14) {
                unk814.unk18 = unk814.unk14;
            }
        } else {
            unk814.unk18 -= unk51C * dt;
            if (unk814.unk18 < unk814.unk14) {
                unk814.unk18 = unk814.unk14;
            }
        }
    }
}

// 0x80205A6C
void Struct_80201614::fn_80205A6C(float dt)
{
    // NON-MATCHING: first draft
    unk814.unk10 = 0.0f;
    bool wasBraking = unk814.unk64;
    unk814.unk64 = false;
    if (unk814.unk3C > 0.0f) {
        unk814.unk3C -= dt;
        if (unk814.unk3C <= 0.0f) {
            fn_80206A18("OnBoostEnd");
        }
        Struct_80007C74 at(unk5C0.unk20);
        unk814.unk0 += at * dt * unk574;
    }
    if (unk814.unk58 > 0.0f) {
        unk814.unk58 -= dt;
        if (unk814.unk58 <= 0.0f) {
            unk814.unk58 = 0.0f;
            fn_80206A18("OnPowerSlideEnd");
        }
    }
    if (unk148 >= 0) {
        Struct_8010BFDC* drawer = lbl_804E6A20->fn_get(unk14C);
        if (drawer != 0) {
            drawer->fn_8010C1A0();
        }
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            float stick = pad->fn_80029FFC(0) / 127.0f;
            pad->fn_80029FFC(1);
            Struct_80201614_Matrix m = unk5C0;
            Struct_80007C74 at(m.unk20);
            float grip = 0.0f;
            if ((fn_held(pad, 0x60) || unk814.unk3C > 0.0f) && unk814.unk65) {
                unk814.unk0 += at * dt * unk50C;
                grip = unk510;
                unk598.unk24 = true;
            }
            if (fn_held(pad, 0x61) || fn_held(pad, 0x62)) {
                unk814.unk0 -= at * dt * unk514;
                if (unk814.unk58 < 0.000001f) {
                    fn_80206A18("OnPowerSlideStart");
                }
                unk814.unk58 = unk540;
                unk814.unk64 = true;
            }
            grip += fabsf(unk814.unk1C) / unk520;
            if (unk814.unk58 > 0.0f) {
                float length = fn_length(unk814.unk0);
                if (length > 0.000001f) {
                    float f = fabsf(unk814.unk1C / length);
                    if (f > 1.0f) {
                        f = 1.0f;
                    }
                    unk814.unkC -= stick * ((1.0f - f) * unk548);
                }
            }
            if (grip > 1.0f) {
                grip = 1.0f;
            }
            unk814.unk14 = -stick * unk518;
            fn_steer(dt);
            unk814.unk10 = unk814.unk18 * grip;
            if (fabsf(unk814.unk10) > 0.000001f && unk814.unk1C < -0.000001f) {
                unk814.unk10 *= -1.0f;
            }
        }
    } else {
        fn_80206190(dt);
    }
    if (unk814.unk64) {
        if (!wasBraking) {
            fn_80206A18("OnBrakesOn");
        }
    } else if (wasBraking) {
        fn_80206A18("OnBrakesOff");
    }
}

// 0x802060E8
void Struct_80201614::fn_802060E8(float dt)
{
    float grip = fabsf(unk814.unk1C) / unk520;
    if (grip > 1.0f) {
        grip = 1.0f;
    }
    unk814.unk14 = 0.0f;
    fn_steer(dt);
    unk814.unk10 = unk814.unk18 * grip;
}

// 0x80206190
// Drives a computer's car: along the track, round the cars ahead, and off the walls
void Struct_80201614::fn_80206190(float dt)
{
    // NON-MATCHING: first draft
    Struct_80021F3C* me = fn_object();
    Struct_80021F3C* race = fn_getObject(unk4F0);
    if (race != 0 && race->fn_vt44() == 0x6Du) {
        Struct_80201614_Matrix m = unk5C0;
        Struct_80007C74 at(m.unk20);
        Struct_802103FC* director = static_cast<Struct_802103FC*>(race->unk34);
        Struct_80007C74 dir;
        float side;
        if (!director->fn_80211860(me, &dir, &side)) {
            return;
        }
        float accel = fn_800BF968(2, false, unk150);
        if (!unk814.unk65) {
            accel = 0.0f;
        }
        unk814.unk0 += at * (unk598.unk0 * (unk50C * (accel * dt)));
        unk598.unk24 = true;
        float grip = unk510;
        grip += fabsf(unk814.unk1C) / unk520;
        if (grip > 1.0f) {
            grip = 1.0f;
        }
        float facing = fn_dot(at, dir);
        if (facing < 0.0f) {
            // it's the wrong way round: turn towards the side with more room
            float right = 1.0f;
            float left = right;
            Struct_8001ED98* world = me->unk50->unk58;
            if (world != 0) {
                Struct_80007C74 from(m.unk30);
                from.y += 1.0f;
                Struct_80007C74 across = fn_cross(Struct_80007C74(0.0f, 1.0f, 0.0f), dir);
                across *= 10.0f;
                Struct_80007C74 to = from + across;
                Struct_8000A870 hit;
                if (world->fn_80015018(&from, &to, &hit, 6, (unsigned int)fn_object()->unk60[0])) {
                    right = hit.unk18;
                }
                to = from - across;
                if (world->fn_80015018(&from, &to, &hit, 6, (unsigned int)fn_object()->unk60[0])) {
                    left = hit.unk18;
                }
            }
            float turn = 1.0f;
            if (right > left) {
                turn = -1.0f;
            }
            unk814.unk10 = grip * (turn * unk518);
        } else {
            Struct_80201614_Matrix inverse = m;
            fn_80094840(&inverse.rw);
            fn_clearPosition(&inverse);
            Struct_80007C74 localDir = dir;
            fn_transform(&localDir, inverse);
            float steer = 2.0f * localDir.x;
            Struct_80007C74 v = unk814.unk0;
            fn_transform(&v, inverse);
            steer -= 0.125f * (facing * (v.x * fn_800BF968(1, false, unk150)));
            Struct_80007C74 pos(m.unk30);
            if (unk320 > 0.0f) {
                for (int i = 0; i < 5; i++) {
                    Struct_80021F3C* o = director->fn_8021056C(i);
                    if (o != 0 && o != me && o->fn_vt44() == 0x69u) {
                        Struct_80201614* car = static_cast<Struct_80201614*>(o->unk34);
                        Struct_80007C74 d(car->unk5C0.unk30);
                        d -= pos;
                        if (fn_length(d) < 1.5f * unk320) {
                            fn_transform(&d, inverse);
                            if (d.z > 0.0f && d.z < unk320 && fabsf(d.x) < 2.5f * unk4F8) {
                                // pass it on the side with more room
                                float right = 1.0f;
                                float left = right;
                                Struct_8001ED98* world = me->unk50->unk58;
                                if (world != 0) {
                                    Struct_80007C74 from(car->unk5C0.unk30);
                                    from.y += 1.0f;
                                    Struct_80007C74 across =
                                        fn_cross(Struct_80007C74(0.0f, 1.0f, 0.0f), dir) * 10.0f;
                                    Struct_80007C74 to = from + across;
                                    Struct_8000A870 hit;
                                    if (world->fn_80015018(&from, &to, &hit, 6,
                                                           (unsigned int)fn_object()->unk60[0])) {
                                        right = hit.unk18;
                                    }
                                    to = from - across;
                                    if (world->fn_80015018(&from, &to, &hit, 6,
                                                           (unsigned int)fn_object()->unk60[0])) {
                                        left = hit.unk18;
                                    }
                                }
                                if (right > left) {
                                    side = 2.5f * unk4F8;
                                } else {
                                    side = -2.5f * unk4F8;
                                }
                            }
                        }
                    }
                }
            }
            steer += side * facing;
            if (steer > 1.0f) {
                steer = 1.0f;
            } else if (steer < -1.0f) {
                steer = -1.0f;
            }
            unk814.unk14 = steer * unk518;
            fn_steer(dt);
            unk814.unk10 = unk814.unk18 * grip;
        }
    }
}

// 0x80206A18
void Struct_80201614::fn_80206A18(const char* name)
{
    Struct_80021F3C* o = fn_object();
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script != 0 &&
        gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
        gmCallScript::Thread()->m_user = (int)fn_object();
        gmCallScript::End();
    }
}

// 0x80206C48
void Struct_80201614::fn_80206C48(const char* name, float v)
{
    Struct_80021F3C* o = fn_object();
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script != 0 &&
        gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
        gmCallScript::Thread()->m_user = (int)fn_object();
        gmCallScript::AddParamFloat(v);
        gmCallScript::End();
    }
}

// 0x80206EC0
void Struct_80201614::fn_80206EC0(const char* name, Struct_80021F3C* other, float v)
{
    Struct_8004729C* otherScript = static_cast<Struct_8004729C*>(other->unk24);
    Struct_80021F3C* o = fn_object();
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script != 0 &&
        gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
        gmCallScript::Thread()->m_user = (int)fn_object();
        if (otherScript != 0) {
            gmCallScript::AddParamUser(otherScript->fn_8004724C());
        } else {
            gmCallScript::AddParamNull();
        }
        gmCallScript::AddParamFloat(v);
        gmCallScript::End();
    }
}

// 0x802071C8
// FI_Car_SetScriptedState(state)
int fn_802071C8(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(state, 0);
    Struct_80201614* car = fn_this(a_thread);
    if (car == 0) {
        return GM_EXCEPTION;
    }
    if (state != 0) {
        if (car->unk8E4 != 1) {
            car->unk8E4 = 1;
        }
    } else if (car->unk8E4 != 0) {
        car->unk8E4 = 0;
    }
    return GM_OK;
}

// 0x802072C4
// FI_Car_SetGooFlag(in)
int fn_802072C4(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(in, 0);
    Struct_80201614* car = fn_this(a_thread);
    if (car == 0) {
        return GM_EXCEPTION;
    }
    if (in != 0) {
        car->unk598.unk10++;
    } else {
        car->unk598.unk10--;
        if (car->unk598.unk10 < 0) {
            car->unk598.unk10 = 0;
        }
    }
    return GM_OK;
}

// 0x802073C4
// FI_Car_ActivateBoost(push, time)
int fn_802073C4(gmThread* a_thread)
{
    Struct_80201614* car = fn_this(a_thread);
    if (car == 0) {
        return GM_EXCEPTION;
    }
    float push = a_thread->ParamFloat(0, car->unk57C);
    float time = a_thread->ParamFloat(1, car->unk580);
    car->unk574 = push;
    car->unk578 = time;
    car->unk814.unk3C = car->unk578;
    car->fn_80206A18("OnBoostStart");
    return GM_OK;
}

// 0x8020753C
// FI_Car_GetForwardSpeed()
int fn_8020753C(gmThread* a_thread)
{
    Struct_80201614* car = fn_this(a_thread);
    if (car == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(car->unk814.unk1C);
    return GM_OK;
}

// 0x80207608
// FI_Car_GetSideSpeed()
int fn_80207608(gmThread* a_thread)
{
    Struct_80201614* car = fn_this(a_thread);
    if (car == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(car->unk814.unk20);
    return GM_OK;
}

// 0x802076D4
// FI_Car_GetSpinSpeed(), in degrees
int fn_802076D4(gmThread* a_thread)
{
    Struct_80201614* car = fn_this(a_thread);
    if (car == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(57.29578f * car->unk814.unkC);
    return GM_OK;
}

// 0x802077A8
// FI_Car_SpinCarDynamics(degrees, time)
int fn_802077A8(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_FLOAT_PARAM(spin, 0);
    GM_CHECK_FLOAT_PARAM(time, 1);
    Struct_80201614* car = fn_this(a_thread);
    if (car == 0) {
        return GM_EXCEPTION;
    }
    if (car->unk814.unk18 + fn_randRange(-0.05f, 0.05f) < 0.0f) {
        spin *= -1.0f;
    }
    car->unk814.unk5C = 0.01745329f * spin / time;
    car->unk814.unk60 = time;
    return GM_OK;
}

// 0x80207978
// FI_Car_EnableThrottle(on)
int fn_80207978(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_80201614* car = fn_this(a_thread);
    if (car == 0) {
        return GM_EXCEPTION;
    }
    car->unk814.unk65 = on == 1;
    return GM_OK;
}

// 0x80207A50
// FI_Car_SetAISkill(skill)
int fn_80207A50(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(skill, 0);
    Struct_80201614* car = fn_this(a_thread);
    if (car == 0) {
        return GM_EXCEPTION;
    }
    car->unk598.unk0 = skill;
    return GM_OK;
}

static gmFunctionEntry lbl_8039F540[] = {
    {"FI_Car_SetScriptedState", fn_802071C8},
    {"FI_Car_SetGooFlag", fn_802072C4},
    {"FI_Car_ActivateBoost", fn_802073C4},
    {"FI_Car_GetForwardSpeed", fn_8020753C},
    {"FI_Car_GetSideSpeed", fn_80207608},
    {"FI_Car_GetSpinSpeed", fn_802076D4},
    {"FI_Car_SpinCarDynamics", fn_802077A8},
    {"FI_Car_EnableThrottle", fn_80207978},
    {"FI_Car_SetAISkill", fn_80207A50},
};

// 0x80207B5C
void fn_80207B5C(gmMachine* m)
{
    m->RegisterTypeLibrary(lbl_804E6800, lbl_8039F540, 9);
}

// 0x80207B8C
Struct_80207B8C::Struct_80207B8C()
{
    unk0.x = 0.0f;
    unk0.y = 0.0f;
    unk0.z = 0.0f;
    unkC.x = 0.0f;
    unkC.y = 0.0f;
    unkC.z = 0.0f;
    unk18.x = 0.0f;
    unk18.y = 0.0f;
    unk18.z = 0.0f;
    unk24 = 1.0f;
    unk28 = false;
}

// 0x80207BC8
Struct_8001C9D4* Struct_80201614::fn_vt54(int* count)
{
    *count = 7;
    return unk39C;
}

// 0x80207BF8
Struct_80201614* fn_80207BF8(Struct_80201614* p)
{
    return new (p) Struct_80201614;
}
