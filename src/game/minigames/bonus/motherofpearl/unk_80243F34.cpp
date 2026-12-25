// Mother of Pearl: The player object (type 0x7E), which makes the player's mode part (see
// unk_80244088.cpp). The file name and the names in it are made up.

#include "game/minigames/bonus/motherofpearl/unk_80243F34.h"
#include "game/minigames/bonus/motherofpearl/unk_80244088.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "engine/camera/unk_8004FA34.h"

// 0x80243F34
Struct_80243F34::Struct_80243F34(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x80243F7C
Struct_80243F34::~Struct_80243F34() {
}

// Sets up the object and makes its part
// 0x80243FE4
bool Struct_80243F34::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_802443C0(this, static_cast<Struct_802443C0_Data*>(static_cast<void*>(data)));
    return true;
}

// 0x80244030
bool Struct_80243F34::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x80244050
void Struct_80243F34::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}

// Its type
// 0x80244070
unsigned int Struct_80243F34::fn_vt44() {
    return 0x7E;
}
