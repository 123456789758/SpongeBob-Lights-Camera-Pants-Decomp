// The file name is made up (the original's isn't known).
// The camera's base mode: where the camera is and what it looks at (in the space of what it's
// attached to), the field of view and roll, and the blend in from the last mode's. The names are
// made up.
#include "engine/camera/unk_8004CF80.h"
#include "engine/memory/unk_8009597C.h"
#include <math.h>

inline Struct_80007C74::Struct_80007C74() {}

// 0x8004CF80
Struct_8004CF80::Struct_8004CF80() : Struct_8002CE84(0, 0x10, 0) {
    unk28 = true;
    unk2C = 1.0f;
    unk30 = 1.0f;
    unk34 = 75.0f;
    unk38 = 75.0f;
    unk40 = 0.0f;
    unk3C = 0.0f;
}

// 0x8004CFFC
Struct_8004CF80* fn_8004CFFC(Struct_80023FF8* camera, Struct_80024768* data) {
    Struct_8004CF80* mode = new (fn_800959F4(sizeof(Struct_8004CF80), 0)) Struct_8004CF80;
    mode->fn_vt10(camera);
    return mode;
}

// The point d along dir from a point
static inline void fn_ahead(Struct_80007C74* out, const Struct_80007C74& from,
                            const Struct_80007C74& dir, float d) {
    out->x = dir.x * d + from.x;
    out->y = dir.y * d + from.y;
    out->z = dir.z * d + from.z;
}

// 0x8004D0AC
void Struct_8004CF80::fn_vt10(Struct_80021F3C* o) {
    Struct_80023FF8* camera = static_cast<Struct_80023FF8*>(o);
    const RwMatrixTag* m = &camera->unk6C->unk10;
    unk44 = m->pos;
    unk5C = unk44;
    fn_ahead(&unk50, unk44, m->at, 3.0f);
    unk68 = unk50;
    unk38 = unk34 = camera->unk70;
    unk28 = true;
    unk2C = 1.0f;
    Struct_80023F8C::unk4 = o;
}

// 0x8004D150
void Struct_8004CF80::fn_vt2C(float dt) {
    Struct_80023FF8* camera = fn_camera();
    if (camera->fn_shaking()) {
        camera->unk94->fn_80024CAC(dt);
    }
}

// p placed by m
static inline void fn_transform(Struct_80007C74* out, const RwV3d* p, const Struct_80007BC8* m) {
    out->x = p->x * m->unk0.x + p->y * m->unk10.x + p->z * m->unk20.x + m->unk30.x;
    out->y = p->x * m->unk0.y + p->y * m->unk10.y + p->z * m->unk20.y + m->unk30.y;
    out->z = p->x * m->unk0.z + p->y * m->unk10.z + p->z * m->unk20.z + m->unk30.z;
}

// 0x8004D1A4
void Struct_8004CF80::fn_vt44(float t, float fov, float roll, const RwV3d* pos,
                              const RwV3d* target) {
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
            Struct_80021F3C* parent = node->fn_parent()->fn_80023F9C();
            Struct_80007BC8 inv;
            inv.unkC = 0;
            fn_800948F4(&inv, (Struct_80007BC8*)RwFrameGetLTM(parent->unk6C));
            fn_transform(&unk5C, pos, &inv);
            fn_transform(&unk68, target, &inv);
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

// 0x8004D404
void Struct_8004CF80::fn_vt48() {
    if (fn_camera() != 0) {
        fn_camera()->fn_80024A28(unk34);
    }
}

// 0x8004D438
void Struct_8004CF80::fn_vt0C() {
    this->~Struct_8004CF80();
    fn_80095A24(this);
}

// How far a blend has gone at t (easing in and out)
static inline float fn_ease(float t) {
    return -0.5f * cosf(3.1415927f * t) + 0.5f;
}

// v blended from its value at the start of the blend, placed by what the camera's attached to
static inline Struct_80007C74 fn_blendPlace(const Struct_8004CF80* mode, const Struct_80007C74& to,
                                            const Struct_80007C74& from) {
    Struct_80007C74 p;
    if (mode->unk2C < 1.0f) {
        float t = fn_ease(mode->unk2C);
        p.x = t * (to.x - from.x) + from.x;
        p.y = t * (to.y - from.y) + from.y;
        p.z = t * (to.z - from.z) + from.z;
    } else {
        p.x = to.x;
        p.y = to.y;
        p.z = to.z;
    }
    Struct_8002CF54* node = mode->Struct_80023F8C::unk4->unk3C;
    if (node != 0 && node->fn_parent() != 0) {
        fn_placeHere(&p, RwFrameGetLTM(node->fn_parent()->fn_80023F9C()->unk6C));
    }
    return p;
}

// 0x8004D47C
Struct_80007C74 Struct_8004CF80::fn_8004D47C() {
    return fn_blendPlace(this, unk44, unk5C);
}

// 0x8004D5FC
Struct_80007C74 Struct_8004CF80::fn_8004D5FC() {
    return fn_blendPlace(this, unk50, unk68);
}

// From a to b, eased: c is the cosine of the blend's progress as an angle
static inline float fn_easeBetween(float a, float b, float c) {
    float t = -0.5f * c + 0.5f;
    return t * (b - a) + a;
}

// 0x8004D77C
float Struct_8004CF80::fn_8004D77C() {
    if (unk2C < 1.0f) {
        return fn_easeBetween(unk3C, unk40, cosf(3.1415927f * unk2C));
    }
    return unk40;
}
