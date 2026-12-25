// Order Up: The customer's object type (0x50): a player object that gives itself the customer's
// behaviour part (unk_80172180.cpp). The file name and the names in it are made up.
#include "game/minigames/krustykrab/orderup/unk_80175A30.h"
#include "game/rendering/unk_801786C8.h"
#include "game/minigames/krustykrab/orderup/unk_80172180.h"

// 0x80175A30
Struct_80175A30::Struct_80175A30(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x80175A78
Struct_80175A30::~Struct_80175A30() {
}

// 0x80175AE0
// Makes its parts and the customer's behaviour
bool Struct_80175A30::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_80172204(this, data);
    return true;
}

// 0x80175B2C
bool Struct_80175A30::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x80175B4C
void Struct_80175A30::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}

// 0x80175B6C
unsigned int Struct_80175A30::fn_vt44() {
    return 0x50;
}
