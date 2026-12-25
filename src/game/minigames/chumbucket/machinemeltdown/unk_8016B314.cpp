// Machine Meltdown: The object of type 0x4F: when it's set up it gives itself the machines' manager
// (unk_8016A718.cpp) as its part. The file name and the names in it are made up.
#include "game/minigames/chumbucket/machinemeltdown/unk_8016B314.h"
#include "game/minigames/chumbucket/machinemeltdown/unk_8016A718.h"
#include "engine/input/unk_80029550.h"
#include "engine/world/unk_8005C3B0.h"

// 0x8016B314
// The object of type 0x4F
Struct_8016B314::Struct_8016B314(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x8016B35C
Struct_8016B314::~Struct_8016B314() {
}

// 0x8016B3C4
// Sets it up in world from data, and makes the machines' manager
bool Struct_8016B314::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_8016A79C(this, data);
    return true;
}

// 0x8016B410
bool Struct_8016B314::fn_vt34() {
    return Struct_80021F3C::fn_vt34();
}

// 0x8016B430
// Releases it
void Struct_8016B314::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}

// 0x8016B450
// Its type
unsigned int Struct_8016B314::fn_vt44() {
    return 0x4F;
}
