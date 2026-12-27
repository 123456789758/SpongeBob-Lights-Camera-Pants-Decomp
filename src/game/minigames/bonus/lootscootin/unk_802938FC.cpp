// Loot Scootin': The Dutchman's object (type 0x84): it gives itself the Dutchman's part
// (unk_8028BA9C.cpp). The file name and the names in it are made up.
#include "game/minigames/bonus/lootscootin/unk_802938FC.h"
#include "game/minigames/bonus/lootscootin/unk_8028BA9C.h"

// 0x802938FC
Struct_802938FC::Struct_802938FC(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x80293944
Struct_802938FC::~Struct_802938FC() {
}

// 0x802939AC
// Sets it up, and gives it the Dutchman's part
bool Struct_802938FC::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_8028BD00(this, static_cast<Struct_8028BD00_Data*>(data));
    return true;
}

// 0x802939F8
// Frees it
void Struct_802938FC::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
    fn_80293A30(this)->fn_8028C838();
}

// 0x80293A30
// o's Dutchman part
Struct_8028BA9C* fn_80293A30(Struct_80021F3C* o) {
    return static_cast<Struct_8028BA9C*>(o->unk34);
}
