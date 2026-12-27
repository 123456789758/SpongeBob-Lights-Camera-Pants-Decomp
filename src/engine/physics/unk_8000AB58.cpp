// The file name is made up (the original's isn't known).
// The mesh (kind 3): a collidable that tests against collision mesh data placed by a transform
// (unk_80009DAC.h). The names are made up.
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/physics/unk_8000C478.h"
#include "engine/physics/unk_8000AB58.h"

// In this file the vector's default constructor is known (and inlined)
inline Struct_80007C74::Struct_80007C74() {}

void fn_80007BC8(const Struct_800059D4* extent, const float (*m)[4], Struct_800059D4* out);

// A vector as the geometry functions take it
#define VEC(p) ((const Struct_800059D4*)(p))

// 0x8000AB58
Struct_8000AB58::Struct_8000AB58() {
    unkA0.unkC = 0;
    unkE0.unkC = 0;
    unk48 = 3;
    unk12C = 0;
    unk120.x = unk120.y = unk120.z = 0.0f;
}

// 0x8000ABBC
Struct_8000AB58::~Struct_8000AB58() {
    if (unk12C != 0) {
        unk12C->fn_8000C524();
    }
}

// 0x8000AC30
bool Struct_8000AB58::fn_8000A59C(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  void* out) {
    Struct_80007C74 a;
    Struct_80007C74 b;
    fn_transform(&a, p0, &unkE0);
    fn_transform(&b, p1, &unkE0);
    return unk12C->fn_8000CB28(&a, &b, out);
}

// 0x8000AD1C
bool Struct_8000AB58::fn_8000A5A4(float*, void*, float) {
    return false;
}

// 0x8000AD24
bool Struct_8000AB58::fn_8000A5AC(const Struct_80007C74* center, const Struct_80007C74* extent,
                                  void* out) {
    return unk12C->fn_8000CDDC(center, extent, &unkA0, &unkE0, out);
}

// 0x8000AD58
bool Struct_8000AB58::fn_8000A5BC(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  Struct_8000A870* hit) {
    Struct_80007C74 a;
    Struct_80007C74 b;
    fn_transform(&a, p0, &unkE0);
    fn_transform(&b, p1, &unkE0);
    if (unk12C->fn_8000CF94(&a, &b, hit)) {
        fn_rotate(&hit->unk0, &unkA0);
        float len = sqrtf(hit->unk0.x * hit->unk0.x + hit->unk0.y * hit->unk0.y +
                          hit->unk0.z * hit->unk0.z);
        if (len == 0.0f) {
            hit->unk0.x = hit->unk0.y = hit->unk0.z = 0.0f;
        } else {
            float inv = 1.0f / len;
            hit->unk0.x *= inv;
            hit->unk0.y *= inv;
            hit->unk0.z *= inv;
        }
        fn_place(&hit->unkC, &unkA0);
        hit->unk24 = this;
        return true;
    }
    return false;
}

// 0x8000B08C
bool Struct_8000AB58::fn_8000A5C4(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  Struct_8000A870* hit, float radius) {
    hit->unk24 = this;
    return unk12C->fn_8000D280(p0, p1, hit, &unkA0, &unkE0, radius);
}

// 0x8000B0BC
bool Struct_8000AB58::fn_8000A5CC(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  const Struct_80007C74* extent, Struct_8000A870* hit) {
    hit->unk24 = this;
    return unk12C->fn_8000D864(p0, p1, extent, hit, &unkA0, &unkE0);
}

// 0x8000B0EC
bool Struct_8000AB58::fn_8000A5D4(int i, Struct_8000DBA0* poly) const {
    return unk12C->fn_8000DCDC(i, poly, &unkA0);
}

// 0x8000B118
bool Struct_8000AB58::fn_8000B118(Struct_8000C478* data) {
    if (unk4C == 0) {
        if (unk12C != 0) {
            unk12C->fn_8000C524();
        }
        unk12C = data;
        if (unk12C != 0) {
            unk12C->fn_8000C514();
        }
        return true;
    }
    return false;
}

// 0x8000B188
bool Struct_8000AB58::fn_8000B188(const Struct_80007BC8* m) {
    if (unk4C == 0) {
        fn_8000B1CC(m);
        return true;
    }
    return false;
}

// 0x8000B1CC
void Struct_8000AB58::fn_8000B1CC(const Struct_80007BC8* m) {
    unkA0 = *m;
    fn_800948F4(&unkE0, &unkA0);
    fn_transform(&unk30, &unk12C->unk18, &unkA0);
    Struct_800059D4 pos = unkA0.unk30;
    unk120.x = unk30.x - pos.x;
    unk120.y = unk30.y - pos.y;
    unk120.z = unk30.z - pos.z;
    fn_80007BC8(VEC(&unk12C->unk24), (const float(*)[4])&unkA0, (Struct_800059D4*)&unk3C);
}

// 0x8000B358
void Struct_8000AB58::fn_8000A5DC(void* arg) {
    if (unk12C != 0) {
        unk12C->fn_8000E068((const Struct_8000E068*)arg, &unkA0);
    }
}

// 0x8000B38C
bool Struct_8000AB58::fn_80009F0C(const Struct_80007C74*) {
    return false;
}

// 0x8000B394
void Struct_8000AB58::fn_8000A2BC(const Struct_80007C74*) {}
