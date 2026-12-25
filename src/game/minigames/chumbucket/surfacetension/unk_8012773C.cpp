// Surface Tension: The player object (type 0x2E), which gets the player's part (unk_8012F5DC.cpp).
// The file name and the names in it are made up.
#include "game/minigames/chumbucket/surfacetension/unk_8012773C.h"
#include "game/minigames/chumbucket/surfacetension/unk_8012F5DC.h"
#include "engine/world/unk_8005C3B0.h"

// 0x8012773C
// The object of type 0x2E, a player of the bubble game
Struct_8012773C::Struct_8012773C(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x80127784
Struct_8012773C::~Struct_8012773C() {
}

// 0x801277EC
// Sets it up in world from data, and makes the player's part
bool Struct_8012773C::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_8012F660(this, (Struct_8012F660_Data*)data);
    return true;
}

// 0x80127838
bool Struct_8012773C::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x80127858
void Struct_8012773C::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}
