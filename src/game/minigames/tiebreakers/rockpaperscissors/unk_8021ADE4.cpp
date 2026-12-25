// Rock, Paper, Scissors: The player object (type 0x79). The file name and the names in it are made
// up.

#include "game/minigames/tiebreakers/rockpaperscissors/unk_8021ADE4.h"
#include "game/players/unk_800B608C.h"
#include "game/minigames/tiebreakers/rockpaperscissors/unk_8021E170.h"
#include "game/system/unk_800FD4DC.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/system/unk_80020014.h"

// 0x8021ADE4
// Makes a player's object
Struct_8021ADE4::Struct_8021ADE4(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x8021AE44
// Frees it
Struct_8021ADE4::~Struct_8021ADE4() {
}

// 0x8021AEBC
// Sets it up from its data: keeps the manager's name and makes its mode part
bool Struct_8021ADE4::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    Struct_8021ADE4_Data* d = static_cast<Struct_8021ADE4_Data*>(data);
    unk80 = d->unkC4;
    unk84 = d->unkC8;
    unk34 = fn_8021E898(this, data);
    return true;
}

// 0x8021AF1C
// Its resources have loaded
void Struct_8021ADE4::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}
