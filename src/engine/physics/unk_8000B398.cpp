// The file name is made up (the original's isn't known).
// The moving mesh (kind 5): a mesh that also keeps where it's going, so its box covers both
// (unk_80009DAC.h). The names are made up.
// .sdata2 also gets <math.h>'s unused weak sqrtf constants.
#include "engine/physics/unk_80013D40.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/physics/unk_8000B398.h"

// In this file the vector's default constructor is known (and inlined)
inline Struct_80007C74::Struct_80007C74() {}

void fn_80007BC8(const Struct_800059D4* extent, const float (*m)[4], Struct_800059D4* out);

// A vector as the geometry functions take it
#define VEC(p) ((const Struct_800059D4*)(p))

// The smaller and larger of two floats
static inline float fn_min(float a, float b) {
    return b < a ? b : a;
}
static inline float fn_max(float a, float b) {
    return b > a ? b : a;
}

// 0x8000B398
Struct_8000B398::Struct_8000B398() {
    unk140.unkC = 0;
    unk180.unkC = 0;
    unk48 = 5;
    unk130 = 0;
}

// 0x8000B3EC
Struct_8000B398::~Struct_8000B398() {}

// 0x8000B44C
void Struct_8000B398::fn_80009F64(Struct_80007C74* center, Struct_80007C74* extent) {
    Struct_80007C74 c;
    fn_transform(&c, &unk12C->unk18, &unk140);
    Struct_800059D4 e;
    fn_80007BC8(VEC(&unk12C->unk24), (const float(*)[4])&unk140, &e);
    Struct_80007C74 ext = unk3C;
    float hi[3];
    float lo[3];
    for (int i = 0; i < 3; i++) {
        float& l = lo[i];
        l = fn_min(c[i] - e[i], unk30[i] - ext[i]);
        float& h = hi[i];
        h = fn_max(c[i] + e[i], unk30[i] + ext[i]);
    }
    extent->x = hi[0] - lo[0];
    extent->y = hi[1] - lo[1];
    extent->z = hi[2] - lo[2];
    extent->x *= 0.5f;
    extent->y *= 0.5f;
    extent->z *= 0.5f;
    center->x = lo[0] + extent->x;
    center->y = lo[1] + extent->y;
    center->z = lo[2] + extent->z;
}

// 0x8000B640
bool Struct_8000B398::fn_8000B640(const Struct_80007BC8* m) {
    if (unk4C != 0) {
        for (int i = 0; i < 3; i++) {
            unk140.unk0[i] = m->unk0[i];
            unk140.unk10[i] = m->unk10[i];
            unk140.unk20[i] = m->unk20[i];
            unk140.unk30[i] = m->unk30[i];
        }
        fn_800948F4(&unk180, m);
        unk4C->fn_800146B8(this);
        return true;
    }
    return false;
}

// 0x8000B6F4
bool Struct_8000B398::fn_80009F0C(const Struct_80007C74*) {
    return false;
}

// 0x8000B6FC
void Struct_8000B398::fn_8000A2BC(const Struct_80007C74*) {}
