// Blistering Barnacles: The apparatus: a part that swings two plates hung from a pulley (the
// scripts pull them up and down), keeps the barnacles that fly off the hull, fall, or lie in the
// bucket on one plate, tells the scripts when they're lost, won, caught or missed, and plays the
// pulley's sounds. Then the scripts' functions for registering barnacles with it. The file name and
// the names in it are made up.
// NON-MATCHING: 11 functions
#include "game/minigames/downtown/blisteringbarnacles/unk_800E979C.h"
#include "engine/objects/unk_80027A14.h"
#include "engine/sound/unk_80047788.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_80093884.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8006E550.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <new>

// RenderWare (only the parts used)
extern "C" {
RwMatrix* RwMatrixOptimize(RwMatrix* m, const void* tolerance);
}

// The scripts' functions for the apparatus
int fn_800EE594(gmThread* a_thread);
int fn_800EE7A0(gmThread* a_thread);
int fn_800EE91C(gmThread* a_thread);

inline Struct_80007C74::Struct_80007C74() {}

// 0x800EEF88
// Constructs a T at p
template <class T>
T* fn_800EEF88(T* p) {
    return new (p) T;
}

// Where o is, and its own matrix
static inline const Struct_80007C74& fn_pos(Struct_80021F3C* o) {
    return reinterpret_cast<const Struct_80007C74&>(o->unk6C->unk10.unk30);
}
// Where m takes p
static inline void fn_transformPoint(Struct_80007C74* out, const Struct_80007C74& p, const RwMatrix& m) {
    float x = m.unk30.x + (p.z * m.unk20.x + (p.x * m.unk0.x + p.y * m.unk10.x));
    float y = m.unk30.y + (p.z * m.unk20.y + (p.x * m.unk0.y + p.y * m.unk10.y));
    float z = m.unk30.z + (p.z * m.unk20.z + (p.x * m.unk0.z + p.y * m.unk10.z));
    out->x = x;
    out->y = y;
    out->z = z;
}

// Makes m a turn of angle round its right axis, its up axis or its at axis
static inline void fn_setTurnX(Struct_80104D88_Matrix& m, float angle) {
    m.fn_identity();
    float s = sin(angle);
    float c = cos(angle);
    m.unk0.unk10.z = s;
    m.unk0.unk10.y = c;
    m.unk0.unk20.z = c;
    m.unk0.unk20.y = -s;
}
static inline void fn_setTurnY(Struct_80104D88_Matrix& m, float angle) {
    m.fn_identity();
    float s = sin(angle);
    float c = cos(angle);
    m.unk0.unk20.x = s;
    m.unk0.unk0.x = c;
    m.unk0.unk20.z = c;
    m.unk0.unk0.z = -s;
}
static inline void fn_setTurnZ(Struct_80104D88_Matrix& m, float angle) {
    m.fn_identity();
    float s = sin(angle);
    float c = cos(angle);
    m.unk0.unk0.y = s;
    m.unk0.unk0.x = c;
    m.unk0.unk10.y = c;
    m.unk0.unk10.x = -s;
}

// Turns m by angle round its at axis
static inline void fn_turnZ(Struct_80104D88_Matrix& m, float angle) {
    float s = sin(angle);
    float c = cos(angle);
    float r = m.unk0.unk0.x;
    m.unk0.unk0.x = r * c + m.unk0.unk10.x * s;
    m.unk0.unk10.x = r * -s + m.unk0.unk10.x * c;
    r = m.unk0.unk0.y;
    m.unk0.unk0.y = r * c + m.unk0.unk10.y * s;
    m.unk0.unk10.y = r * -s + m.unk0.unk10.y * c;
    r = m.unk0.unk0.z;
    m.unk0.unk0.z = r * c + m.unk0.unk10.z * s;
    m.unk0.unk10.z = r * -s + m.unk0.unk10.z * c;
}

// Puts m at p
static inline void fn_setPos(RwMatrix& m, const Struct_80007C74& p) {
    m.unk30.x = p.x;
    m.unk30.y = p.y;
    m.unk30.z = p.z;
}

// Scales the axes of m
static inline void fn_scale(Struct_80104D88_Matrix& m, const Struct_80007C74& s) {
    m.unk0.unk0.x *= s.x;
    m.unk0.unk0.y *= s.x;
    m.unk0.unk0.z *= s.x;
    m.unk0.unk10.x *= s.y;
    m.unk0.unk10.y *= s.y;
    m.unk0.unk10.z *= s.y;
    m.unk0.unk20.x *= s.z;
    m.unk0.unk20.y *= s.z;
    m.unk0.unk20.z *= s.z;
}

// Puts o at m (without the flag the frame's matrix is kept up to date by)
static inline void fn_place(Struct_80021F3C* o, RwMatrix& m) {
    m.unkC &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
}

// Where o is in the world: its own place, and its parent's if it has one
static inline Struct_80007C74 fn_worldPos(Struct_80021F3C* o) {
    Struct_80007C74 p(o->unk6C->unk10.unk30);
    Struct_8002CF54* node = o->unk3C;
    if (node != 0 && node->fn_parent() != 0) {
        p += fn_pos(node->fn_parent()->fn_80023F9C());
    }
    return p;
}

// Pushes the script user object of o (null if it has no script) as a parameter
static inline void fn_addObjectParam(Struct_80021F3C* o) {
    if (o != 0) {
        if (o->unk24 != 0) {
            gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(o->unk24)->fn_8004724C());
        } else {
            gmCallScript::AddParamNull();
        }
    } else {
        gmCallScript::AddParamNull();
    }
}

// A sound that stops itself on its owner when it's done
static void fn_800EDEEC(Struct_800477D4* s, void* data, int x);

// Has the apparatus told when its sound s is done
static inline void fn_setDone(Struct_800477D4* s, Struct_800E979C* a) {
    if (s != 0) {
        s->fn_whenDone(fn_800EDEEC, a);
    }
}

// 0x800E979C
// Sets up the apparatus
Struct_800E979C::Struct_800E979C() : Struct_8002CE84(0, 4, 0) {
    unkC0.fn_identity();
    unk100 = fn_randRange(0.0f, 6.28f);
}

// 0x800E9AE0
// Makes the apparatus for o from its data
Struct_800E979C* fn_800E9AE0(Struct_80021F3C* o, Struct_800E9AE0* data) {
    Struct_800E979C* a = (Struct_800E979C*)fn_800959F4(sizeof(Struct_800E979C), 0);
    fn_800EEF88(a);
    a->fn_vt10(o);
    a->unk28.unk0 = data->unk78;
    a->unk28.unk4 = data->unk7C;
    a->unk28.unk8 = data->unk80;
    a->unk28.unkC = data->unk84;
    a->unk28.unk10 = data->unk88;
    a->unk28.unk14 = data->unk8C;
    a->unk28.unk7C = data->unk90;
    a->unk28.unk80 = data->unk94;
    a->unk28.unk84 = data->unk98;
    a->unk28.unk88 = data->unk9C;
    a->unk28.unk8C = data->unkA0;
    a->unk104.unk4 = data->unkA4;
    a->unk104.unk8 = data->unkA8;
    a->unk104.unk10 = data->unkAC;
    a->unk104.unk14 = data->unkB0;
    a->unk104.unk24 = data->unkB4;
    a->unk104.unk28 = data->unkB8;
    a->unkC0 = fn_matrix(o);
    fn_800EEE68(lbl_804E6770);
    return a;
}

// 0x800E9C60
// Releases it: frees the barnacles and their objects
void Struct_800E979C::fn_vt0C() {
    unsigned int i;
    for (i = 0; i < unk134.unk4; i++) {
        Struct_800EB7C0* b = unk134.unk0[i];
        Struct_80021F3C* o = fn_getObject(b->unk0);
        if (o != 0) {
            o->fn_vt20();
        }
        delete b;
    }
    unk134.fn_clear();
    for (i = 0; i < unk144.unk4; i++) {
        Struct_800EB7C0* b = unk144.unk0[i];
        Struct_80021F3C* o = fn_getObject(b->unk0);
        if (o != 0) {
            o->fn_vt20();
        }
        delete b;
    }
    unk144.fn_clear();
    for (i = 0; i < unk154.unk4; i++) {
        delete unk154.unk0[i];
    }
    unk154.fn_clear();
    this->~Struct_800E979C();
    fn_80095A24(this);
}

// 0x800E9E30
// Switches it on: finds the objects it's set up from, and where they are
bool Struct_800E979C::fn_vt14() {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_80031DC8_Matrix m = o->fn_matrix();
    Struct_80007C74 pos(m.unk30);
    Struct_80021F3C* t = o->unk50->fn_8005E4E0(unk28.unk0);
    if (t != 0) {
        unk28.unk18 = t;
        unk28.unk2C = fn_pos(t) - pos;
    }
    t = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk28.unk4);
    if (t != 0) {
        unk28.unk1C = t;
        unk28.unk38 = fn_pos(t) - pos;
    }
    t = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk28.unk10);
    if (t != 0) {
        unk28.unk20 = t;
        unk28.unk5C = fn_pos(t) - pos;
        unk28.unk5C.x = (unk28.unk38.x + unk28.unk2C.x) * 0.5f;
    }
    Struct_80007C74 d = unk28.unk38 - unk28.unk2C;
    unk28.unk68 = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    if (unk28.unk84 > unk28.unk68) {
        unk28.unk84 = unk28.unk68;
    }
    Struct_80021F3C* left = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk28.unk8);
    Struct_80021F3C* right = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk28.unkC);
    if (left != 0 && right != 0) {
        unk28.unk44 = fn_pos(left);
        unk28.unk50 = fn_pos(right);
        unk28.unk6C = unk28.unk74 = unk28.unk44.y - pos.y;
        unk28.unk70 = unk28.unk78 = unk28.unk50.y - pos.y;
        unk28.unk74 += unk28.unk80;
        unk28.unk78 += unk28.unk80;
    }
    return true;
}

// 0x800EA1F4
// Does nothing (what the render part calls before it's drawn)
void fn_800EA1F4() {
}

// 0x800EA1F8
// Steps it on by dt
void Struct_800E979C::fn_vt2C(float dt) {
    unk100 += dt;
    if (unk100 > 6.29f) {
        unk100 -= 6.29f;
    }
    fn_800EAFE8(dt);
    fn_800EBDF0(dt);
    fn_800EC118(dt);
    fn_800EA344();
    fn_800EDF8C();
}

// 0x800EA28C
// Takes o as one of the objects it's attached to (at most two)
void Struct_800E979C::fn_800EA28C(Struct_80021F3C* o) {
    if (unk28.unk90 < 2) {
        unk28.unk24[unk28.unk90] = o;
        unk28.unk90++;
    }
}

// 0x800EA2DC
// The one of its two objects that isn't o
Struct_80021F3C* Struct_800E979C::fn_800EA2DC(Struct_80021F3C* o) {
    Struct_80021F3C* other = fn_getObject(unk28.unk24[0]);
    if (other == o) {
        other = fn_getObject(unk28.unk24[1]);
    }
    return other;
}

// 0x800EA344
// Places its plates, what hangs from them, and its own frame
void Struct_800E979C::fn_800EA344() {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    // Where the two objects it's attached to are, in its own space
    Struct_80104D88_Matrix inv = unkC0;
    fn_80094840(&inv.unk0);
    Struct_80007C74 held[2];
    for (int i = 0; i < 2; i++) {
        Struct_80021F3C* h = fn_getObject(unk28.unk24[i]);
        if (h != 0) {
            held[i] = h->unk6C->unk10.unk30;
            fn_transformPoint(&held[i], held[i], inv.unk0);
            held[i].y = 0.1f;
        }
    }
    // Its middle is halfway between the plates
    Struct_80007C74 left = unk28.unk44;
    left.y -= unk28.unk6C;
    Struct_80007C74 right = unk28.unk50;
    right.y -= unk28.unk70;
    Struct_80007C74 middle = (left + right) * 0.5f;
    unkC0.fn_identity();
    // It tilts to the plates' heights
    float sway = unk28.unk88 * (float)cos(unk100);
    float quarter = 0.25f * sway;
    float tilt = asin(((unk28.unk70 + quarter) - (unk28.unk6C - quarter)) / unk28.unk68);
    fn_turnZ(unkC0, tilt);
    middle.x += sway;
    // The two pulley wheels
    Struct_80021F3C* wheel = fn_getObject(unk28.unk18);
    if (wheel != 0) {
        Struct_80007C74 pos;
        fn_transformPoint(&pos, unk28.unk2C, unkC0.unk0);
        pos += middle;
        Struct_80031DC8_Matrix m = wheel->fn_matrix();
        fn_setPos(m, pos);
        fn_place(wheel, m);
    }
    wheel = fn_getObject(unk28.unk1C);
    if (wheel != 0) {
        Struct_80007C74 pos;
        fn_transformPoint(&pos, unk28.unk38, unkC0.unk0);
        pos += middle;
        Struct_80031DC8_Matrix m = wheel->fn_matrix();
        fn_setPos(m, pos);
        fn_place(wheel, m);
    }
    // The bucket, turned by its swing
    Struct_80021F3C* bucket = fn_getObject(unk28.unk20);
    if (bucket != 0) {
        Struct_80007C74 pos = unk28.unk5C;
        pos.x += unk104.unkC;
        fn_transformPoint(&pos, pos, unkC0.unk0);
        pos += middle;
        Struct_80104D88_Matrix swing;
        Struct_80007C74 scale;
        fn_80094F10(&bucket->unk6C->unk10, &scale);
        fn_setTurnY(swing, unk104.unk18);
        Struct_80104D88_Matrix roll;
        float angle = unk104.unk1C * (float)cos(unk104.unk20);
        fn_setTurnZ(roll, angle);
        pos.y += 0.2f * fabsf(angle);
        fn_800951F8(&swing.unk0, &roll.unk0);
        fn_800951F8(&swing.unk0, &unkC0.unk0);
        fn_setPos(swing.unk0, pos);
        fn_scale(swing, scale);
        fn_place(bucket, swing.unk0);
    }
    // Its own frame, and the objects attached to it
    fn_setPos(unkC0.unk0, middle);
    fn_place(o, unkC0.unk0);
    for (int i = 0; i < 2; i++) {
        Struct_80021F3C* h = fn_getObject(unk28.unk24[i]);
        if (h != 0) {
            fn_transformPoint(&held[i], held[i], unkC0.unk0);
            Struct_80031DC8_Matrix m = h->fn_matrix();
            fn_setPos(m, held[i]);
            fn_place(h, m);
        }
    }
}

// 0x800EADF0
// Pulls the left plate by x (for dt); false if it can't go that way
bool Struct_800E979C::fn_800EADF0(const char* name, float x, float dt) {
    // NON-MATCHING: first draft
    float before = unk28.unk6C;
    bool ok = true;
    unk17C.unk24 = x;
    unk17C.unk2C = name;
    unk28.unk6C += x * dt * unk28.unk7C;
    if (unk28.unk6C > unk28.unk74) {
        unk28.unk6C = unk28.unk74;
        ok = false;
    } else if (unk28.unk6C < 0.0f) {
        ok = false;
        unk28.unk6C = 0.0f;
    }
    if (fabsf(unk28.unk6C - unk28.unk70) > unk28.unk84) {
        ok = false;
        unk28.unk6C = before;
    }
    if (!ok) {
        unk17C.unk24 = 0.0f;
    }
    return ok;
}

// 0x800EAEEC
// Pulls the right plate by x (for dt); false if it can't go that way
bool Struct_800E979C::fn_800EAEEC(const char* name, float x, float dt) {
    // NON-MATCHING: first draft
    float before = unk28.unk70;
    bool ok = true;
    unk17C.unk28 = x;
    unk17C.unk30 = name;
    unk28.unk70 += x * dt * unk28.unk7C;
    if (unk28.unk70 > unk28.unk78) {
        unk28.unk70 = unk28.unk78;
        ok = false;
    } else if (unk28.unk70 < 0.0f) {
        ok = false;
        unk28.unk70 = 0.0f;
    }
    if (fabsf(unk28.unk6C - unk28.unk70) > unk28.unk84) {
        ok = false;
        unk28.unk70 = before;
    }
    if (!ok) {
        unk17C.unk28 = 0.0f;
    }
    return ok;
}

// 0x800EAFE8
// Swings the bucket by dt: it bounces off the ends of its swing (letting barnacles out) and
// settles
void Struct_800E979C::fn_800EAFE8(float dt) {
    // NON-MATCHING: first draft
    float hit = 0.0f;
    float turn = 0.0f;
    unk104.unkC += unk104.unk0 * dt;
    if (unk104.unkC > unk104.unk10) {
        unk104.unkC = unk104.unk10;
        if (unk104.unk0 > 0.0f) {
            fn_800EB1C0(unk104.unk0);
            hit = unk104.unk0;
            turn = 3.14159f;
            unk104.unk0 = hit * -unk104.unk14;
        }
    } else if (unk104.unkC < -unk104.unk10) {
        unk104.unkC = -unk104.unk10;
        if (unk104.unk0 < 0.0f) {
            fn_800EB1C0(unk104.unk0);
            hit = -unk104.unk0;
            unk104.unk0 = unk104.unk0 * -unk104.unk14;
        }
    }
    unk104.unk18 += dt * fabsf(unk104.unk0);
    if (unk104.unk18 > 6.29f) {
        unk104.unk18 -= 6.29f;
    }
    unk104.unk20 += 3.0f * dt;
    if (unk104.unk20 > 6.29f) {
        unk104.unk20 -= 6.29f;
    }
    float wobble = hit / 10.0f;
    if (wobble > unk104.unk1C) {
        unk104.unk1C = wobble;
        unk104.unk20 = turn;
    }
    if (unk104.unk1C > 0.0f) {
        unk104.unk1C -= dt;
        if (unk104.unk1C < 0.0f) {
            unk104.unk1C = 0.0f;
        }
    }
    unk104.unk0 += Struct_80023F8C::unk4->unk6C->unk10.unk0.y * unk104.unk4 * dt;
    float damp = unk104.unk8 * dt;
    if (unk104.unk0 > damp) {
        unk104.unk0 -= damp;
    } else if (unk104.unk0 < -damp) {
        unk104.unk0 += damp;
    } else {
        unk104.unk0 = 0.0f;
    }
}

// 0x800EB1C0
// Lets barnacles out of the hull: plays the hit sound, and makes the barnacles fly off the bucket
void Struct_800E979C::fn_800EB1C0(float amount) {
    // NON-MATCHING: first draft
    float force = fabsf(amount);
    int count = (int)(unk104.unk24 * force);
    if (count != 0) {
        fn_soundPart()->fn_80047F68("bucket_hitL", false, 0.0f);
    } else if (force > 0.25f) {
        Struct_800477D4* s = fn_soundPart()->fn_80047F68("bucket_hitS", false, 0.0f);
        if (s != 0) {
            if (force > 1.0f) {
                force = 1.0f;
            }
            s->fn_80047C7C(force);
        }
    }
    if (count > unk104.unk2C) {
        count = unk104.unk2C;
    }
    unk104.unk2C -= count;
    if (count != 0) {
        Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
        if (script != 0 && gmCallScript::BeginObject("OnLoseBarnacles", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
            gmCallScript::AddParamInt(count);
            gmCallScript::End();
        }
        Struct_80021F3C* bucket = fn_getObject(unk28.unk20);
        if (bucket != 0) {
            Struct_80104D88_Matrix m = fn_matrix(bucket);
            Struct_80007C74 at(m.unk0.unk20);
            Struct_80007C74 pos(m.unk0.unk30);
            pos += at * 0.3f;
            fn_setPos(m.unk0, pos);
            for (int i = 0; i < count; i++) {
                Struct_800EB7C0* b = fn_800EB7C0(&m, 1, unk28.unk14, 0);
                if (b != 0) {
                    float speed = fn_randRange(3.0f, 6.0f);
                    b->unk8 = at * speed;
                    b->unk8.x += fn_randRange(-2.0f, 2.0f);
                    b->unk8.z -= fn_randRange(1.0f, 2.0f);
                    b->unk3C = fn_randRange(0.0f, 6.28f);
                    b->unk40 = fn_randRange(2.0f, 4.0f);
                }
            }
        }
    }
}

// 0x800EB7B0
// The bucket's swing
float Struct_800E979C::fn_800EB7B0() {
    return Struct_80023F8C::unk4->unk6C->unk10.unk0.y;
}

// 0x800EB7C0
// Makes a barnacle from the object of that name, on m (hanging on the hull if kind is 0, else
// flying free), and tells parent's script it's off the hull
Struct_800EB7C0* Struct_800E979C::fn_800EB7C0(Struct_80104D88_Matrix* m, int kind, const char* name,
                                              Struct_80021F3C* parent) {
    Struct_80021F3C* owner = Struct_80023F8C::unk4;
    Struct_80021F3C* o = owner->unk50->fn_vt48(name, 0, owner->unk60[0]->unk2C->unk8, false);
    Struct_800EB7C0* b = 0;
    if (o != 0) {
        b = new Struct_800EB7C0;
        b->unk0 = o;
        b->unk4 = parent;
        if (kind == 0) {
            unk134.fn_80009A94(b);
            b->unk14 = m->unk0.unk30;
            Struct_80021F3C* target = fn_getObject(unk28.unk20);
            if (target != 0) {
                b->unk20 = fn_pos(target);
                if (unk104.unkC < 0.0f) {
                    b->unk20.x += 1.0f;
                } else {
                    b->unk20.x -= 1.0f;
                }
                b->unk20.y += 0.3f * unk28.unk8C;
            }
            fn_place(o, m->unk0);
        } else {
            Struct_80104D88_Matrix placed = *m;
            Struct_80007C74 pos(placed.unk0.unk30);
            placed.fn_identity();
            fn_setPos(placed.unk0, pos);
            fn_place(o, placed.unk0);
            unk144.fn_80009A94(b);
        }
        if (parent != 0) {
            Struct_8004729C* script = static_cast<Struct_8004729C*>(parent->unk24);
            if (script != 0 && gmCallScript::BeginObject("OnBarnacleOffHull", &script->unk18, script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)parent;
                fn_addObjectParam(o);
                gmCallScript::End();
            }
        }
    }
    return b;
}

// 0x800EBDF0
// Steps the free barnacles on by dt: they fall and spin, and are freed after a while
void Struct_800E979C::fn_800EBDF0(float dt) {
    // NON-MATCHING: first draft
    for (int i = 0; i < (int)unk144.unk4; i++) {
        Struct_800EB7C0* b = unk144[i];
        Struct_80021F3C* o = fn_getObject(b->unk0);
        b->unk8.y += -10.0f * dt;
        b->unk38 += dt;
        if (b->unk38 > 5.0f) {
            unk144.fn_removeAt(i);
            if (o != 0) {
                o->fn_vt20();
            }
            delete b;
            i--;
        } else if (o != 0) {
            Struct_80104D88_Matrix m = fn_matrix(o);
            Struct_80007C74 pos(m.unk0.unk30);
            pos += b->unk8 * dt;
            b->unk3C += b->unk40 * dt;
            if (b->unk3C > 6.29f) {
                b->unk3C -= 6.29f;
            }
            fn_setTurnX(m, b->unk3C);
            fn_setPos(m.unk0, pos);
            fn_place(o, m.unk0);
        }
    }
}

// 0x800EC118
// Steps the barnacles flying from the hull to the bucket on by dt: when one lands it's won (or
// missed), and the scripts are told
void Struct_800E979C::fn_800EC118(float dt) {
    // NON-MATCHING: first draft
    for (int i = 0; i < (int)unk134.unk4; i++) {
        Struct_800EB7C0* b = unk134[i];
        Struct_80021F3C* o = fn_getObject(b->unk0);
        b->unk8.y += -10.0f * dt;
        b->unk38 += dt;
        if (b->unk38 > 1.5f) {
            unk134.fn_removeAt(i);
            if (b->unk50) {
                unk104.unk2C++;
                Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
                if (script != 0 && gmCallScript::BeginObject("OnWinBarnacles", &script->unk18, script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                    gmCallScript::AddParamInt(1);
                    gmCallScript::End();
                }
                Struct_80021F3C* parent = fn_getObject(b->unk4);
                if (parent != 0) {
                    Struct_8004729C* script = static_cast<Struct_8004729C*>(parent->unk24);
                    if (script != 0 && gmCallScript::BeginObject("OnBarnacleInBucket", &script->unk18, script->fn_8004724C(), false)) {
                        gmCallScript::Thread()->m_user = (int)parent;
                        fn_addObjectParam(fn_getObject(b->unk0));
                        fn_addObjectParam(fn_getObject(unk28.unk20));
                        gmCallScript::AddParamInt(b->unk48);
                        gmCallScript::End();
                    }
                }
                if (o != 0) {
                    o->fn_vt20();
                }
                delete b;
            } else {
                unk144.fn_80009A94(b);
                b->unk8 = b->unk20 - b->unk14;
                b->unk8 *= 0.6666667f;
                b->unk8.y = 4.0f;
                b->unk8.z -= fn_randRange(1.0f, 2.0f);
                Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
                if (script != 0 && gmCallScript::BeginObject("OnBarnacleMissBucket", &script->unk18, script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                    fn_addObjectParam(fn_getObject(b->unk0));
                    gmCallScript::End();
                }
                Struct_80021F3C* parent = fn_getObject(b->unk4);
                if (parent != 0) {
                    Struct_8004729C* script = static_cast<Struct_8004729C*>(parent->unk24);
                    if (script != 0 && gmCallScript::BeginObject("OnBarnacleMissBucket", &script->unk18, script->fn_8004724C(), true)) {
                        gmCallScript::Thread()->m_user = (int)parent;
                        fn_addObjectParam(fn_getObject(b->unk0));
                        fn_addObjectParam(fn_getObject(b->unk0));
                        gmCallScript::End();
                    }
                }
            }
            i--;
        } else if (o != 0) {
            Struct_80104D88_Matrix m = fn_matrix(o);
            float t = b->unk38 / 1.5f;
            float u = 1.0f - t;
            Struct_80007C74 pos = b->unk14 * u;
            if (b->unk50) {
                Struct_80021F3C* bucket = fn_getObject(unk28.unk20);
                if (bucket != 0) {
                    b->unk20 = fn_pos(bucket);
                    b->unk20.y += 0.2f;
                }
            } else {
                b->unk20 = b->unk2C;
                fn_transformPoint(&b->unk20, b->unk20, Struct_80023F8C::unk4->unk6C->unk10);
            }
            pos += b->unk20 * t;
            pos.y += 4.0f * (float)sin(3.1415927f * t);
            b->unk3C += b->unk40 * dt;
            if (b->unk3C > 6.29f) {
                b->unk3C -= 6.29f;
            }
            fn_setTurnX(m, b->unk3C);
            fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&m), 0);
            Struct_80007C74 scale(1.0f, 1.0f, 1.0f);
            scale *= b->unk4C * t + u;
            fn_scale(m, scale);
            fn_setPos(m.unk0, pos);
            RwMatrixOptimize(&m.unk0, 0);
            fn_place(o, m.unk0);
        }
    }
}

// 0x800ED598
// Tells the scripts about each barnacle lying in the bucket that pos is within reach of
void Struct_800E979C::fn_800ED598(const Struct_80007C74* pos, Struct_80021F3C* o, float r, float dt) {
    // NON-MATCHING: first draft
    for (unsigned int i = 0; i < unk154.unk4; i++) {
        Struct_800EB7C0* b = unk154.unk0[i];
        Struct_80021F3C* h = fn_getObject(b->unk0);
        if (h != 0) {
            Struct_80007C74 p = fn_worldPos(h);
            Struct_80007C74 d = p - *pos;
            d.z = 0.0f;
            float reach = unk28.unk8C * b->unk44 + r;
            float dist = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
            if (dist <= reach) {
                Struct_8004729C* script = static_cast<Struct_8004729C*>(h->unk24);
                Struct_8004729C* own = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
                if (script != 0 && own != 0) {
                    if (gmCallScript::BeginObject("OnScrape", &script->unk18, script->fn_8004724C(), true)) {
                        gmCallScript::Thread()->m_user = (int)h;
                        gmCallScript::AddParamUser(own->fn_8004724C());
                        gmCallScript::AddParamFloat(dt);
                        if (o->unk24 != 0) {
                            gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(o->unk24)->fn_8004724C());
                        } else {
                            gmCallScript::AddParamNull();
                        }
                        gmCallScript::End();
                    }
                }
            }
        }
    }
}

// 0x800EDAF0
// Counts the resting barnacles below lo and above hi, and lists the ones between
void Struct_800E979C::fn_800EDAF0(float lo, float hi) {
    // NON-MATCHING: first draft
    Struct_80031DC8_Matrix inv = unkC0.unk0;
    fn_80094840(&inv);
    unk178 = 0;
    unk174 = 0;
    unk164.fn_resize(0);
    for (unsigned int i = 0; i < unk154.unk4; i++) {
        Struct_80021F3C* h = fn_getObject(unk154.unk0[i]->unk0);
        if (h != 0) {
            Struct_80007C74 p = fn_worldPos(h);
            float height = inv.unk30.y + (p.z * inv.unk20.y + (p.x * inv.unk0.y + p.y * inv.unk10.y));
            if (height < lo) {
                unk178++;
            } else if (height > hi) {
                unk174++;
            } else {
                unk164.fn_add() = h;
            }
        }
    }
}

// 0x800EDD5C
// Whether o is between lo and hi
bool Struct_800E979C::fn_800EDD5C(Struct_80021F3C* o, float lo, float hi) {
    Struct_80031DC8_Matrix inv = unkC0.unk0;
    fn_80094840(&inv);
    Struct_80007C74 p = fn_worldPos(o);
    float height = inv.unk30.y + (p.z * inv.unk20.y + (p.x * inv.unk0.y + p.y * inv.unk10.y));
    if (height < lo) {
        return false;
    }
    return !(height > hi);
}

// 0x800EDEEC
// A sound is done: forgets it
static void fn_800EDEEC(Struct_800477D4* s, void* data, int x) {
    Struct_800E979C* a = static_cast<Struct_800E979C*>(data);
    if (x == 0 && a != 0) {
        if (s == a->unk17C.unk0) {
            a->unk17C.unk0 = 0;
        }
        if (s == a->unk17C.unkC) {
            a->unk17C.unkC = 0;
        }
        if (s == a->unk17C.unk10) {
            a->unk17C.unk10 = 0;
        }
        if (s == a->unk17C.unk4) {
            a->unk17C.unk4 = 0;
        }
        if (s == a->unk17C.unk14) {
            a->unk17C.unk14 = 0;
        }
        if (s == a->unk17C.unk18) {
            a->unk17C.unk18 = 0;
        }
        if (s == a->unk17C.unk8) {
            a->unk17C.unk8 = 0;
        }
    }
}

// 0x800EDF8C
// Plays the sounds of the plates being pulled and the bucket sliding, louder the faster they go
void Struct_800E979C::fn_800EDF8C() {
    // NON-MATCHING: first draft
    Struct_80021F3C* owner = Struct_80023F8C::unk4;
    if (unk17C.unk24 != unk17C.unk1C) {
        unk17C.unk1C = 0.9f * unk17C.unk1C;
        unk17C.unk1C = 0.1f * unk17C.unk24 + unk17C.unk1C;
        unk17C.unk24 = 0.0f;
        float level = fabsf(unk17C.unk1C);
        if (level > 0.05f) {
            if (unk17C.unk0 == 0) {
                char name[64];
                sprintf(name, "%spulley", unk17C.unk2C.unk0);
                unk17C.unk0 = fn_soundPart()->fn_80047F68(name, false, 0.0f);
                fn_setDone(unk17C.unk0, this);
            }
            if (unk17C.unk0 != 0) {
                unk17C.unk0->fn_80047C7C(level);
            }
            if (unk17C.unk1C < 0.0f) {
                if (unk17C.unkC == 0) {
                    unk17C.unkC = fn_soundPart()->fn_80047F68("plat_up01", false, 0.0f);
                    fn_setDone(unk17C.unkC, this);
                }
                if (unk17C.unkC != 0) {
                    unk17C.unkC->fn_80047C7C(level);
                }
                if (unk17C.unk10 != 0) {
                    unk17C.unk10->fn_80047AB4(0.1f, false);
                    unk17C.unk10 = 0;
                }
            } else {
                if (unk17C.unk10 == 0) {
                    unk17C.unk10 = fn_soundPart()->fn_80047F68("plat_down01", false, 0.0f);
                    fn_setDone(unk17C.unk10, this);
                }
                if (unk17C.unk10 != 0) {
                    unk17C.unk10->fn_80047C7C(level);
                }
                if (unk17C.unkC != 0) {
                    unk17C.unkC->fn_80047AB4(0.1f, false);
                    unk17C.unkC = 0;
                }
            }
        } else {
            unk17C.unk1C = unk17C.unk24;
            if (unk17C.unk0 != 0) {
                unk17C.unk0->fn_80047AB4(0.1f, false);
                unk17C.unk0 = 0;
            }
            if (unk17C.unkC != 0) {
                unk17C.unkC->fn_80047AB4(0.1f, false);
                unk17C.unkC = 0;
            }
            if (unk17C.unk10 != 0) {
                unk17C.unk10->fn_80047AB4(0.1f, false);
                unk17C.unk10 = 0;
            }
        }
    }
    if (unk17C.unk28 != unk17C.unk20) {
        unk17C.unk20 = 0.9f * unk17C.unk20;
        unk17C.unk20 = 0.1f * unk17C.unk28 + unk17C.unk20;
        unk17C.unk28 = 0.0f;
        float level = fabsf(unk17C.unk20);
        if (level > 0.05f) {
            if (unk17C.unk4 == 0) {
                char name[64];
                sprintf(name, "%spulley", unk17C.unk30.unk0);
                unk17C.unk4 = fn_soundPart()->fn_80047F68(name, false, 0.0f);
                fn_setDone(unk17C.unk4, this);
            }
            if (unk17C.unk4 != 0) {
                unk17C.unk4->fn_80047C7C(level);
            }
            if (unk17C.unk20 < 0.0f) {
                if (unk17C.unk14 == 0) {
                    unk17C.unk14 = fn_soundPart()->fn_80047F68("plat_up02", false, 0.0f);
                    fn_setDone(unk17C.unk14, this);
                }
                if (unk17C.unk14 != 0) {
                    unk17C.unk14->fn_80047C7C(level);
                }
                if (unk17C.unk18 != 0) {
                    unk17C.unk18->fn_80047AB4(0.1f, false);
                    unk17C.unk18 = 0;
                }
            } else {
                if (unk17C.unk18 == 0) {
                    unk17C.unk18 = fn_soundPart()->fn_80047F68("plat_down02", false, 0.0f);
                    fn_setDone(unk17C.unk18, this);
                }
                if (unk17C.unk18 != 0) {
                    unk17C.unk18->fn_80047C7C(level);
                }
                if (unk17C.unk14 != 0) {
                    unk17C.unk14->fn_80047AB4(0.1f, false);
                    unk17C.unk14 = 0;
                }
            }
        } else {
            unk17C.unk20 = unk17C.unk28;
            if (unk17C.unk4 != 0) {
                unk17C.unk4->fn_80047AB4(0.1f, false);
                unk17C.unk4 = 0;
            }
            if (unk17C.unk14 != 0) {
                unk17C.unk14->fn_80047AB4(0.1f, false);
                unk17C.unk14 = 0;
            }
            if (unk17C.unk18 != 0) {
                unk17C.unk18->fn_80047AB4(0.1f, false);
                unk17C.unk18 = 0;
            }
        }
    }
    float speed = fabsf(unk104.unk0);
    if (speed > 0.05f) {
        if (speed > 1.0f) {
            speed = 1.0f;
        }
        if (unk17C.unk8 == 0) {
            unk17C.unk8 = fn_soundPart()->fn_80047F68("bucket_slide", false, 0.0f);
            fn_setDone(unk17C.unk8, this);
        }
        if (unk17C.unk8 != 0) {
            unk17C.unk8->fn_80047C7C(speed);
        }
    } else if (unk17C.unk8 != 0) {
        unk17C.unk8->fn_80047AB4(0.1f, false);
    }
}

// The apparatus of an object (0 if it isn't one)
static inline Struct_800E979C* fn_apparatus(Struct_80021F3C* o) {
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x34U) {
        return 0;
    }
    return static_cast<Struct_800E979C*>(o->unk34);
}

// 0x800EE594
// The script function that adds a barnacle to the apparatus's resting ones: the object, and its size
int fn_800EE594(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_80021F3C* self = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_800E979C* a = fn_apparatus(self);
    if (a == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 0);
    if (o != 0) {
        Struct_800EB7C0* b = new Struct_800EB7C0;
        b->unk0 = o;
        b->unk44 = a_thread->ParamFloat(1, 1.0f);
        a->unk154.fn_80009A94(b);
    }
    return GM_OK;
}

// 0x800EE7A0
// The script function that takes a barnacle out of the apparatus's resting ones
int fn_800EE7A0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_80021F3C* self = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_800E979C* a = fn_apparatus(self);
    if (a == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 0);
    for (unsigned int i = 0; i < a->unk154.unk4; i++) {
        Struct_800EB7C0* b = a->unk154.unk0[i];
        if (fn_getObject(b->unk0) == o) {
            a->unk154.fn_removeAt(i);
            delete b;
            break;
        }
    }
    return GM_OK;
}

// 0x800EE91C
// The script function that makes a barnacle fly from an object to the bucket (or off it): the
// object, who it came off, its name, how many it counts for, and its size
int fn_800EE91C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    Struct_80021F3C* self = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_800E979C* a = fn_apparatus(self);
    if (a == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 0);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, from, 1);
    const char* name = a_thread->ParamString(2, a->unk28.unk14);
    int count = a_thread->ParamInt(3, 1);
    float size = a_thread->ParamFloat(4, 1.0f);
    if (o != 0) {
        Struct_80104D88_Matrix m = fn_matrix(o);
        Struct_8002CF54* node = o->unk3C;
        if (node != 0 && node->fn_parent() != 0) {
            Struct_80031DC8_Matrix parent = node->fn_parent()->fn_80023F9C()->fn_matrix();
            Struct_80007C74 pos(m.unk0.unk30);
            pos += parent.unk30;
            fn_setPos(m.unk0, pos);
        }
        Struct_800EB7C0* b = a->fn_800EB7C0(&m, 0, name, from);
        if (b != 0) {
            b->unk48 = count;
            b->unk4C = size;
            b->unk40 = fn_randRange(2.0f, 4.0f);
            if (fabsf(a->unk104.unk0) > a->unk104.unk28) {
                b->unk50 = false;
                Struct_80031DC8_Matrix inv = a->Struct_80023F8C::unk4->fn_matrix();
                fn_80094840(&inv);
                b->unk2C = b->unk20;
                fn_transformPoint(&b->unk2C, b->unk2C, inv);
            }
            Struct_80021F3C* barnacle = fn_getObject(b->unk0);
            if (barnacle != 0 && barnacle->unk24 != 0) {
                a_thread->PushUser(static_cast<Struct_8004729C*>(barnacle->unk24)->fn_8004724C());
            }
        }
    }
    return GM_OK;
}

gmFunctionEntry lbl_8039B590[] = {
    {"BlisteringBarnacles_RegisterBarnacle", fn_800EE594},
    {"BlisteringBarnacles_UnregisterBarnacle", fn_800EE7A0},
    {"BlisteringBarnacles_GotBarnacle", fn_800EE91C},
};

// 0x800EEE68
// Registers the scripts' functions for the apparatus
void fn_800EEE68(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039B590, 3);
}
