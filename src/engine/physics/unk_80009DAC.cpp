// The file name is made up (the original's isn't known).
// The collidable object's base class: its constructor and destructor, placing and moving it, and the
// box covering where it was and is (unk_80009DAC.h). The names are made up.
// NON-MATCHING: all 5 functions match, but .sdata2 doesn't: <math.h>'s sqrtf also leaves its two
// unused weak constants (_half and _three) here.
#include "engine/physics/unk_80013D40.h"
#include "engine/memory/unk_8009597C.h"

// In this file the vector's default constructor is known (and inlined)
inline Struct_80007C74::Struct_80007C74() {}

Struct_80009DAC::Struct_80009DAC() {
    unk70.unk0 = &unk70;
    unk70.unk4 = &unk70;
    Struct_80008A8C::unk4 = 0;
    Struct_80008A8C::unk0 = 0;
    unk48 = 6;
    unkC = 0;
    unk4C = 0;
    unk58 = 0;
    unk5C = 0;
    unk60 = 0;
    unk54 = 0;
    unk50 = 0;
    unk3C.x = unk3C.y = unk3C.z = 0.0f;
    unk90 = 0;
    unk64 = 0;
    unk8C = 0;
    unk8E = 0;
    unk92 = -1;
    unk78 = 0;
    unk14 = 0;
    unk9C = 0;
    unk94 = 0;
    unk98 = 0;
    unk88 = 0;
    unk18.x = unk18.y = unk18.z = 0.0f;
}

Struct_80009DAC::~Struct_80009DAC() {
    if (unk64 != 0) {
        fn_80095A24(unk64);
        unk64 = 0;
    }
    if (unk88 != 0) {
        fn_80095A24(unk88);
        unk88 = 0;
    }
}

bool Struct_80009DAC::fn_80009ECC(const Struct_80007C74* p) {
    if (unk4C == 0) {
        unk30 = *p;
        unk24 = *p;
        return true;
    }
    return false;
}

bool Struct_80009DAC::fn_80009F0C(const Struct_80007C74* p) {
    if (unk4C != 0) {
        unk24 = *p;
        unk4C->fn_800146B8(this);
        return true;
    }
    return false;
}

void Struct_80009DAC::fn_80009F64(Struct_80007C74* center, Struct_80007C74* extent) {
    float dx = unk24.x - unk30.x;
    float dy = unk24.y - unk30.y;
    float dz = unk24.z - unk30.z;
    float r = sqrtf(dx * dx + dy * dy + dz * dz);
    *center = unk30;
    extent->x = unk3C.x + r;
    extent->y = unk3C.y + r;
    extent->z = unk3C.z + r;
}
