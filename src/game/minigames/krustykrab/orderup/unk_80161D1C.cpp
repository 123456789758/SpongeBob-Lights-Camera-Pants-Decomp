// Order Up: The waiter's object (type 0x4C): a player object that gives itself the waiter's part
// (unk_80165F14.cpp). The file name and the names in it are made up.
#include "game/minigames/krustykrab/orderup/unk_80161D1C.h"
#include "game/minigames/krustykrab/orderup/unk_80165F14.h"
#include "engine/system/unk_80020014.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/world/unk_8006E550.h"

// 0x80161D1C
Struct_80161D1C::Struct_80161D1C(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x80161D64
Struct_80161D1C::~Struct_80161D1C() {
}

// 0x80161DCC
// Sets it up from its data, then makes the waiter's part
bool Struct_80161D1C::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_80165F98(this, reinterpret_cast<Struct_80165F98_Data*>(data));
    return true;
}

// 0x80161E18
bool Struct_80161D1C::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x80161E38
void Struct_80161D1C::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}

// 0x80161E58
unsigned int Struct_80161D1C::fn_vt44() {
    return 0x4C;
}
