// Rock, Paper, Scissors: The manager object (type 0x78). The file name and the names in it are made
// up.

#include "game/minigames/tiebreakers/rockpaperscissors/unk_8021AC88.h"
#include "game/minigames/tiebreakers/rockpaperscissors/unk_8021AF54.h"
#include "engine/objects/unk_80027A14.h"
#include "game/minigames/tiebreakers/rockpaperscissors/unk_8021E170.h"
#include "game/system/unk_800FD4DC.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/system/unk_80020014.h"

// 0x8021AC88
// Makes the manager's object
Struct_8021AC88::Struct_8021AC88(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x8021ACD0
// Frees it
Struct_8021AC88::~Struct_8021AC88() {
}

// 0x8021AD38
// Sets it up from its data: keeps the game's settings and makes its mode part
bool Struct_8021AC88::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    Struct_8021AC88_Data* d = static_cast<Struct_8021AC88_Data*>(data);
    unk78 = d->unk80;
    unk7C = d->unk84;
    unk80 = d->unk88;
    memcpy(unk70, d->unk78, sizeof(unk70));
    unk34 = fn_8021B7C0(this, data);
    return true;
}

// 0x8021ADAC
// Its resources have loaded
void Struct_8021AC88::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}
