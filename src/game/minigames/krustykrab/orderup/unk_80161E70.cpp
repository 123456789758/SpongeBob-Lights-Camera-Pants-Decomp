// Order Up: The kitchen hand's object (type 0x46): a player object that gives itself the kitchen
// hand's part (unk_8015CD60.cpp). The file name and the names in it are made up.
#include "game/minigames/krustykrab/orderup/unk_80161E70.h"
#include "game/minigames/krustykrab/orderup/unk_8015CD60.h"
#include "engine/system/unk_80020014.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/world/unk_8006E550.h"

// 0x80161E70
Struct_80161E70::Struct_80161E70(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x80161EB8
Struct_80161E70::~Struct_80161E70() {
}

// 0x80161F20
// Sets it up from its data, then makes the kitchen hand's part
bool Struct_80161E70::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_8015CDE4(this, reinterpret_cast<Struct_8015CDE4_Data*>(data));
    return true;
}

// 0x80161F6C
bool Struct_80161E70::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x80161F8C
void Struct_80161E70::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}

// 0x80161FAC
unsigned int Struct_80161E70::fn_vt44() {
    return 0x46;
}
