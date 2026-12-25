// Breakin' Out: The players: an object (type 0x71) that keeps a mode part made from its data. The
// file name and the names in it are made up.
#include "game/minigames/jail/breakinout/unk_802263E0.h"
#include "game/minigames/jail/breakinout/unk_802384A8.h"

// 0x802263E0
// Makes the player
Struct_802263E0::Struct_802263E0(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x80226428
// Frees it
Struct_802263E0::~Struct_802263E0() {
}

// 0x80226490
// Sets it up from its data: makes its mode part
bool Struct_802263E0::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_802388D4(this, data);
    return true;
}

// 0x802264DC
// Unloads it
bool Struct_802263E0::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x802264FC
// Its resources have loaded
void Struct_802263E0::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}

// 0x8022651C
// Puts its parts on the world's lists, then tells its mode part
void Struct_802263E0::fn_vt28() {
    Struct_80021F3C::fn_vt28();
    fn_80226554()->fn_80239C1C();
}

// 0x80226554
// Its mode part
Struct_802384A8* Struct_802263E0::fn_80226554() {
    return static_cast<Struct_802384A8*>(unk34);
}
