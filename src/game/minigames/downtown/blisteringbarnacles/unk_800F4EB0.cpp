// Blistering Barnacles: The player's object (type 0x35), which gets the part that runs the player's
// character (in unk_800EF124.cpp). The file name and the names in it are made up.
#include "game/minigames/downtown/blisteringbarnacles/unk_800F4EB0.h"
#include "game/minigames/downtown/blisteringbarnacles/unk_800EF124.h"

// 0x800F4EB0
Struct_800F4EB0::Struct_800F4EB0(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x800F4EF8
Struct_800F4EB0::~Struct_800F4EB0() {
}

// 0x800F4F60
// Sets it up from its data, and gives it the part that runs the player
bool Struct_800F4EB0::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B73C8::fn_vt24(world, data);
    unk34 = fn_800EF1A8(this, data);
    return true;
}

// 0x800F4FAC
bool Struct_800F4EB0::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x800F4FCC
void Struct_800F4EB0::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}
