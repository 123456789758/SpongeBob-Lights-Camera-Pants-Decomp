// The Tide Piper: The jellyfish catcher's object type (0x33): the object that gets the catcher's
// part (unk_800E3B00.cpp) from its data. The file name and the names in it are made up.
#include "game/minigames/jellyfishfields/thetidepiper/unk_800E39AC.h"
#include "game/minigames/jellyfishfields/thetidepiper/unk_800E3B00.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/objects/unk_80021BB0.h"

// 0x800E39AC
// Made as an object of its own type
Struct_800E39AC::Struct_800E39AC(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x800E39F4
Struct_800E39AC::~Struct_800E39AC() {
}

// 0x800E3A5C
// Sets it up from its data, and gives it the catcher's part
bool Struct_800E39AC::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_800E3B9C(this, reinterpret_cast<Struct_800E3B9C_Data*>(data));
    return true;
}

// 0x800E3AA8
// Unloads it
bool Struct_800E39AC::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x800E3AC8
// Releases it
void Struct_800E39AC::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}

// 0x800E3AE8
// Its type
unsigned int Struct_800E39AC::fn_vt44() {
    return 0x33;
}
