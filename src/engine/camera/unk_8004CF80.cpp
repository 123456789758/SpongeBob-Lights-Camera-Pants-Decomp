// The file name is made up (the original's isn't known).
// The camera's base mode: where the camera is and what it looks at (in the space of what it's
// attached to), the field of view and roll, and the blend in from the last mode's. The names are
// made up.
// NON-MATCHING: fn_vt10, fn_vt44 and fn_8004D47C/D5FC/D77C differ in float register allocation and
// scheduling only (fn_8004D5FC also builds its RwV3d result through a stack copy).
#include "engine/camera/unk_8004CF80.h"
#include "engine/memory/unk_8009597C.h"
#include <math.h>

inline Struct_80007C74::Struct_80007C74() {}

Struct_8004CF80::Struct_8004CF80() : Struct_8002CE84(0, 0x10, 0) {
    unk28 = true;
    unk2C = 1.0f;
    unk30 = 1.0f;
    unk34 = 75.0f;
    unk38 = 75.0f;
    unk40 = 0.0f;
    unk3C = 0.0f;
}

Struct_8004CF80* fn_8004CFFC(Struct_80023FF8* camera, Struct_80024768* data) {
    Struct_8004CF80* mode = new (fn_800959F4(sizeof(Struct_8004CF80), 0)) Struct_8004CF80;
    mode->fn_vt10(camera);
    return mode;
}

void Struct_8004CF80::fn_vt10(Struct_80021F3C* o) {
    // NON-MATCHING: instruction order; register allocation (integer and float), offsets or constants
    Struct_80023FF8* camera = static_cast<Struct_80023FF8*>(o);
    const RwMatrix* m = &camera->unk6C->unk10;
    unk44 = m->unk30;
    unk5C = unk44;
    unk50.x = m->unk20.x * 3.0f + unk44.x;
    unk50.y = m->unk20.y * 3.0f + unk44.y;
    unk50.z = m->unk20.z * 3.0f + unk44.z;
    unk68 = unk50;
    unk38 = unk34 = camera->unk70;
    unk28 = true;
    unk2C = 1.0f;
    Struct_80023F8C::unk4 = o;
}

void Struct_8004CF80::fn_vt2C(float dt) {
    Struct_80023FF8* camera = fn_camera();
    if (camera->fn_shaking()) {
        camera->unk94->fn_80024CAC(dt);
    }
}

void Struct_8004CF80::fn_vt44(float t, float fov, float roll, const RwV3d* pos,
                              const RwV3d* target) {
    // NON-MATCHING: register moves, loads and stores; register allocation (integer and float)
    unk28 = true;
    if (t < 0.1f) {
        unk2C = 1.0f;
        unk30 = 100.0f;
    } else {
        unk2C = 0.0f;
        unk30 = 1.0f / t;
        Struct_8002CF54* node = fn_camera()->unk3C;
        if (node != 0 && node->fn_parent() != 0) {
            // Into the space of what the camera's attached to
            Struct_80007BC8 inv;
            inv.unkC = 0;
            fn_800948F4(&inv, (Struct_80007BC8*)RwFrameGetLTM(node->fn_parent()->fn_80023F9C()->unk6C));
            Struct_80007C74 p(*pos);
            Struct_80007C74 q(*target);
            fn_transform(&unk5C, &p, &inv);
            fn_transform(&unk68, &q, &inv);
        } else {
            unk5C = *pos;
            unk68 = *target;
        }
        unk38 = fov;
        unk3C = roll;
    }
    if (fn_camera()->unk5C != 0) {
        fn_vt2C(0.0f);
    }
}

void Struct_8004CF80::fn_vt48() {
    if (fn_camera() != 0) {
        fn_camera()->fn_80024A28(unk34);
    }
}

void Struct_8004CF80::fn_vt0C() {
    this->~Struct_8004CF80();
    fn_80095A24(this);
}

// How far a blend has gone at t (easing in and out)
static inline float fn_ease(float t) {
    return -0.5f * (float)cos(3.1415927f * t) + 0.5f;
}

// v blended from its value at the start of the blend, placed by what the camera's attached to
static inline Struct_80007C74 fn_blendPlace(const Struct_8004CF80* mode, const Struct_80007C74& to,
                                            const Struct_80007C74& from) {
    float x, y, z;
    if (mode->unk2C < 1.0f) {
        float t = fn_ease(mode->unk2C);
        x = t * (to.x - from.x) + from.x;
        y = t * (to.y - from.y) + from.y;
        z = t * (to.z - from.z) + from.z;
    } else {
        x = to.x;
        y = to.y;
        z = to.z;
    }
    Struct_80007C74 p(x, y, z);
    Struct_8002CF54* node = mode->Struct_80023F8C::unk4->unk3C;
    if (node != 0 && node->fn_parent() != 0) {
        fn_placeHere(&p, RwFrameGetLTM(node->fn_parent()->fn_80023F9C()->unk6C));
    }
    return p;
}

Struct_80007C74 Struct_8004CF80::fn_8004D47C() {
    // NON-MATCHING: instruction order; float register allocation, offsets or constants
    return fn_blendPlace(this, unk44, unk5C);
}

RwV3d Struct_8004CF80::fn_8004D5FC() {
    // NON-MATCHING: loads and stores; register allocation (integer and float), stack layout (6 more instructions than the original)
    Struct_80007C74 p = fn_blendPlace(this, unk50, unk68);
    RwV3d v;
    v.x = p.x;
    v.y = p.y;
    v.z = p.z;
    return v;
}

float Struct_8004CF80::fn_8004D77C() {
    // NON-MATCHING: instruction order; float register allocation
    if (unk2C < 1.0f) {
        float t = fn_ease(unk2C);
        return t * (unk40 - unk3C) + unk3C;
    }
    return unk40;
}
