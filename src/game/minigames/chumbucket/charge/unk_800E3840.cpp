// Charge!: The charger's object type (0x30): the object that gets the charger's part
// (unk_800DF5FC.cpp) from its data. The file name and the names in it are made up.
#include "game/minigames/chumbucket/charge/unk_800E3840.h"
#include "game/minigames/chumbucket/charge/unk_800DF5FC.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/objects/unk_80021BB0.h"

// 0x800E3840
// Made as an object of its own type
Struct_800E3840::Struct_800E3840(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x800E3888
Struct_800E3840::~Struct_800E3840() {
}

// 0x800E38F0
// Sets it up from its data, and gives it the charger's part
bool Struct_800E3840::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_800DF6D0(this, reinterpret_cast<Struct_800DF6D0_Data*>(data));
    if (unk38 != 0) {
        unk38->unk28 = (void (*)())&fn_800DFB28;
    }
    return true;
}

// 0x800E3954
// Unloads it
bool Struct_800E3840::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x800E3974
// Releases it
void Struct_800E3840::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}

// 0x800E3994
// Its type
unsigned int Struct_800E3840::fn_vt44() {
    return 0x30;
}
