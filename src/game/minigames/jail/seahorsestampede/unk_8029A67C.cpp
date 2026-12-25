// Seahorse Stampede: The player object (type 0x8A), which makes the player part (see
// unk_802A07D8.cpp). The file name and the names in it are made up.
#include "game/minigames/jail/seahorsestampede/unk_8029A67C.h"
#include "game/minigames/jail/seahorsestampede/unk_802A07D8.h"
#include "engine/world/unk_8005C3B0.h"

// 0x8029A67C
Struct_8029A67C::Struct_8029A67C(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x8029A6C4
Struct_8029A67C::~Struct_8029A67C() {
}

// 0x8029A72C
// Sets it up, and makes its player part
bool Struct_8029A67C::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_802A0A0C(this, reinterpret_cast<Struct_802A0A0C_Data*>(data));
    return true;
}

// 0x8029A778
bool Struct_8029A67C::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x8029A798
void Struct_8029A67C::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}

// 0x8029A7B8
unsigned int Struct_8029A67C::fn_vt44() {
    return 0x8A;
}
