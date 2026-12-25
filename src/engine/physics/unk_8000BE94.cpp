// The file name is made up (the original's isn't known).
// The trigger (kind 4): a sphere, box or oriented box that keeps a list of the objects touching it
// (unk_80009DAC.h). The names are made up.
// NON-MATCHING: all 10 functions match, apart from 2 literal pools' names. This file also emits an
// unused weak copy of the vector's destructor (the constructor refers to it), which the original's
// linker would have stripped.
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/physics/unk_8000BE94.h"

void fn_80007BC8(const Struct_800059D4* extent, const float (*m)[4], Struct_800059D4* out);

// The draw hooks (unk_8000C478.cpp). The trigger calls them without the object the other
// collidables pass last, so they're declared here without it.
extern void (*lbl_804E6708)(const Struct_80007C74* center, const Struct_80007C74* extent, void* arg);
extern void (*lbl_804E670C)(const Struct_80007C74* center, const Struct_80007C74* axes,
                            const Struct_800059D4* extent, void* arg);
extern void (*lbl_804E6710)(const Struct_80007C74* center, void* arg, float radius);

Struct_8000BE94::Struct_8000BE94() {
    unk48 = 4;
    unkB4 = 0;
    unkF4 = 1.0f;
    unkA0 = 0;
}

Struct_8000BE94::~Struct_8000BE94() {}

bool Struct_8000BE94::fn_8000BF98(float r) {
    unkB4 = 0;
    unkF4 = r;
    unk3C.x = unk3C.y = unk3C.z = r;
    return true;
}

bool Struct_8000BE94::fn_8000BFB8(const Struct_80007C74* e) {
    unkB4 = 1;
    unk3C = *e;
    return true;
}

bool Struct_8000BE94::fn_8000BFE0(const Struct_80007C74* axes, const Struct_800059D4* extent) {
    unkB4 = 2;
    Struct_80007BC8 m;
    m.fn_identity();
    m.unk0.x = axes[0].x;
    m.unk0.y = axes[0].y;
    m.unk0.z = axes[0].z;
    m.unk10.x = axes[1].x;
    m.unk10.y = axes[1].y;
    m.unk10.z = axes[1].z;
    m.unk20.x = axes[2].x;
    m.unk20.y = axes[2].y;
    m.unk20.z = axes[2].z;
    fn_80007BC8(extent, (const float(*)[4])&m, (Struct_800059D4*)&unk3C);
    unkB8.unk24 = *extent;
    unkB8.unk0[0] = axes[0];
    unkB8.unk0[1] = axes[1];
    unkB8.unk0[2] = axes[2];
    unkB8.unk30.x = unk30.x;
    unkB8.unk30.y = unk30.y;
    unkB8.unk30.z = unk30.z;
    return true;
}

bool Struct_8000BE94::fn_8000C158(Struct_80009DAC* o) {
    switch (unkB4) {
    case 0:
        return o->fn_8000A5A4(&unk30.x, 0, unkF4);
    case 1:
        return o->fn_8000A5AC(&unk30, &unk3C, 0);
    case 2:
        return o->fn_8000A5B4(&unkB8, 0);
    }
    return false;
}

bool Struct_8000BE94::fn_8000C20C(Struct_80009DAC* o) {
    unkA4.fn_80009A94(o);
    if (unkA0 != 0) {
        unkA0(this, o, false);
    }
    return true;
}

bool Struct_8000BE94::fn_8000C29C(Struct_80009DAC* o) {
    unsigned int i = unkA4.fn_find(o);
    if (i < unkA4.unk4) {
        unkA4.fn_erase(i);
    }
    if (unkA0 != 0) {
        unkA0(this, o, true);
    }
    return true;
}

void Struct_8000BE94::fn_8000A2D8() {
    Struct_80009DAC::fn_8000A2D8();
    for (unsigned int i = 0; i < unkA4.unk4; i++) {
        unkA4.unk0[i]->fn_8000A500(this);
    }
    unkA4.fn_resize(0);
}

void Struct_8000BE94::fn_8000A5DC(void* arg) {
    switch (unkB4) {
    case 0:
        lbl_804E6710(&unk30, arg, unkF4);
        break;
    case 1:
        lbl_804E6708(&unk30, &unk3C, arg);
        break;
    case 2:
        lbl_804E670C(&unk30, unkB8.unk0, &unkB8.unk24, arg);
        break;
    }
}
