// The file name is made up (the original's isn't known).
// A rope between two objects: an object that finds the two (by name), and the part it makes, which
// keeps a rope held at their positions (or at the first one's and a length away from it) and kept
// inside a box. The names are made up.
// NON-MATCHING: 2 functions
#include "game/objects/unk_800B768C.h"
#include "game/players/unk_800B608C.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/files/unk_80063AFC.h"
#include <math.h>
#include <new>

extern "C" {
RwMatrix* RwFrameGetLTM(RwFrame* frame);
}

// The position of an object's frame
static inline void fn_getPosition(Struct_80021F3C* o, Struct_80007C74* pos) {
    RwV3d* p = &RwFrameGetLTM(o->unk6C)->unk30;
    pos->x = p->x;
    pos->y = p->y;
    pos->z = p->z;
}

// One of a vector's components
template <class T>
static inline float& fn_axis(T& v, int axis) {
    // NON-MATCHING: first draft
    float* f = &v.x;
    return f[axis];
}

// 0x800B768C
// Lays the rope out between its ends (the two objects' positions, or the first one's and a length
// away from it along the force), and lets it settle
bool Struct_800B768C::fn_vt14() {
    // NON-MATCHING: first draft
    Struct_800B7D34* o = static_cast<Struct_800B7D34*>(Struct_80023F8C::unk4);
    Struct_80021F3C* a = fn_getObject(o->unk70);
    Struct_80021F3C* b = fn_getObject(o->unk74);
    Struct_80007C74 start(0.0f, 0.0f, 0.0f);
    Struct_80007C74 end(0.0f, 0.0f, 0.0f);
    if (a != 0) {
        fn_getPosition(a, &start);
    }
    if (b != 0) {
        fn_getPosition(b, &end);
    } else if (a != 0) {
        Struct_80007C74 d = unk40;
        float len = sqrtf(d.fn_lengthSq());
        if (len == 0.0f) {
            d = Struct_80007C74(0.0f, 0.0f, 0.0f);
        } else {
            d *= 1.0f / len;
        }
        end = start + d * (unk9C * (float)Struct_80011A9C::unk0.unk4);
    }
    fn_80011D38(&start, &end);
    for (int i = 0; i < 10; i++) {
        fn_vt2C(0.05f);
    }
    return true;
}

// 0x800B7948
// Steps the rope on by dt (if it's waiting, it takes dt as how much longer to wait)
void Struct_800B768C::fn_vt2C(float dt) {
    if (unk94 != 0) {
        unk98 = dt;
        return;
    }
    fn_800B79F8();
}

// 0x800B797C
// Steps the rope on if it was told to wait
void Struct_800B768C::fn_800B797C() {
    if (unk98 > 0.0f) {
        fn_800B79F8();
        unk98 = 0.0f;
    }
}

// 0x800B79C0
// Sets how far along an axis the rope can go
void Struct_800B768C::fn_800B79C0(int axis, bool min, bool max, float limit) {
    unkBC[axis] = min;
    unkBF[axis] = max;
    if (min) {
        fn_axis(unkA4, axis) = limit;
    }
    if (max) {
        fn_axis(unkB0, axis) = limit;
    }
}

// How long v is
static inline float fn_lengthByPointer(const Struct_80007C74& v) {
    // NON-MATCHING: first draft
    const float* f = &v.x;
    float xx = *f * *f;
    f++;
    float yy = *f * *f;
    f++;
    float zz = *f * *f;
    return sqrtf(xx + yy + zz);
}

// Moves end to the object h is a handle to (if it's there)
static inline void fn_follow(const Struct_80026CAC& h, Struct_80007C74* end) {
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0) {
        fn_getPosition(o, end);
    }
}

// 0x800B79F8
// Moves the rope's ends to the two objects, steps it, and keeps its points inside the box
void Struct_800B768C::fn_800B79F8() {
    // NON-MATCHING: first draft
    Struct_800B7D34* o = static_cast<Struct_800B7D34*>(Struct_80023F8C::unk4);
    fn_follow(o->unk70, &unk4C);
    fn_follow(o->unk74, &unk58);
    if (unkA0 > 0.0f) {
        Struct_80007C74 d = unk4C - unk58;
        fn_setLength(unkA0 * (fn_lengthByPointer(d) / (float)(Struct_80011A9C::unk0.unk4 - 1)));
    }
    fn_80011E50(0.022222223f);
    unsigned int i;
    for (int axis = 0; axis < 3; axis++) {
        if (unkBC[axis]) {
            for (i = 0; i < unk30.unk4; i++) {
                if (fn_axis(Struct_80011A9C::unk0.unk0[i], axis) < fn_axis(unkA4, axis)) {
                    fn_axis(Struct_80011A9C::unk0.unk0[i], axis) = fn_axis(unkA4, axis);
                }
            }
        }
        if (unkBF[axis]) {
            for (i = 0; i < unk30.unk4; i++) {
                if (fn_axis(Struct_80011A9C::unk0.unk0[i], axis) > fn_axis(unkB0, axis)) {
                    fn_axis(Struct_80011A9C::unk0.unk0[i], axis) = fn_axis(unkB0, axis);
                }
            }
        }
    }
}

// 0x800B7D34
// Made as a rope between two objects, with no ends yet
Struct_800B7D34::Struct_800B7D34(const Struct_80026CAC& h) : Struct_80021F3C(h, 0) {
    unk70.unk0 = 0;
    unk74.unk0 = 0;
    unk80 = -1;
    unk84 = 0;
}

// 0x800B7DCC
Struct_800B7D34::~Struct_800B7D34() {
}

// 0x800B7E50
// Sets it up from its data: the mesh, the names of the two objects, and its rope part
bool Struct_800B7D34::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B7D34_Data* d = static_cast<Struct_800B7D34_Data*>(data);
    Struct_80021F3C::fn_vt24(world, data);
    unk80 = fn_80064600(d->unk60);
    unk78 = d->unk80;
    unk7C = d->unk84;
    unk38 = fn_80042014(this, (void (*)())&fn_800B80E8);
    unk34 = new Struct_800B768C(this, d->unk74, &d->unk64, d->unk78, d->unk7C,
                               d->unk70);
    return true;
}

// 0x800B7F70
// Lets go of its mesh, then unloads it
bool Struct_800B7D34::fn_vt34() {
    unk84 = 0;
    return Struct_80021F3C::fn_vt34();
}

// 0x800B7F98
// Finds its mesh and the two objects it hangs between, and sets the mesh up
void Struct_800B7D34::fn_vt0C() {
    unk84 = static_cast<Struct_800A76D8*>(fn_800646AC(unk80));
    Struct_80021F3C* a = unk50->fn_8005E4E0(unk78.fn_80069074());
    if (a != 0) {
        unk70 = a->fn_80061590();
    }
    Struct_80021F3C* b = unk50->fn_8005E4E0(unk7C.fn_80069074());
    if (b != 0) {
        unk74 = b->fn_80061590();
    }
    Struct_80021F3C::fn_vt0C();
    if (unk84 != 0) {
        unk84->fn_800A7608(static_cast<Struct_800B768C*>(unk34)->Struct_80011A9C::unk0.unk4 - 1);
        unk84->unkD8_10 = 1;
    }
}

// 0x800B8040
// Copies the rope's points into the mesh and has it take them
void Struct_800B7D34::fn_800B8040() {
    Struct_800B768C* part = static_cast<Struct_800B768C*>(unk34);
    part->fn_800B797C();
    if (unk84 != 0) {
        Struct_800A7DC4* points = unk84->fn_800A7DC4(0);
        for (unsigned int i = 0; i < part->Struct_80011A9C::unk0.unk4; i++) {
            points[i] = part->Struct_80011A9C::unk0.unk0[i];
        }
        unk84->fn_vt18();
    }
}
