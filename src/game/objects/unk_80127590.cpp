// The file name is made up (the original's isn't known).
// The object of type 0x40: an object with more parts that gets the three-way animation blend
// (unk_80126BF0.cpp) as its mode part. The names are made up.
#include "game/objects/unk_80127590.h"
#include "game/objects/unk_80126BF0.h"
#include "engine/objects/parts/unk_8002A6E8.h"

// 0x80127590
// The object of type 0x40
Struct_80127590::Struct_80127590(const Struct_80026CAC& h, int type) : Struct_80027A14(h, type) {
}

// 0x801275D4
Struct_80127590::~Struct_80127590() {
}

// 0x8012763C
// Sets it up in world from data, and makes its mode part
bool Struct_80127590::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_80126D20(this, data);
    return true;
}

// 0x80127688
// Stops the animations playing before it goes
bool Struct_80127590::fn_vt34() {
    if (unk30 != 0) {
        Struct_8001CAB8* controller = unk30->unkB0;
        controller->fn_8001D09C(0.0f);
        controller->fn_8001CC84();
    }
    return Struct_80021F3C::fn_vt34();
}

// 0x801276E4
// Releases it, and gives its animation part the animation set the blend names
void Struct_80127590::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
    if (unk30 != 0) {
        unk30->unkB0->fn_8001D32C(static_cast<Struct_80126BF0*>(unk34)->unk19C);
    }
}
