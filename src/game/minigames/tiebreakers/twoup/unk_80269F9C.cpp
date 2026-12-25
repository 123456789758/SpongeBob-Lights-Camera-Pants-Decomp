// Two Up: The player object (type 0x7B), which makes the player part and remembers the manager's
// name. The file name and the names in it are made up.

#include "game/minigames/tiebreakers/twoup/unk_80269F9C.h"
#include "game/minigames/tiebreakers/twoup/unk_8026C7D4.h"
#include "game/system/unk_800FD4DC.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "engine/world/unk_8005C3B0.h"

// 0x80269F9C
Struct_80269F9C::Struct_80269F9C(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x80269FFC
Struct_80269F9C::~Struct_80269F9C() {
}

// 0x8026A074
// Sets it up: keeps the manager's name and makes the player part
bool Struct_80269F9C::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    Struct_80269F9C_Data* d = reinterpret_cast<Struct_80269F9C_Data*>(data);
    unk80 = d->unkC4;
    unk34 = fn_8026CE04(this, d);
    return true;
}

// 0x8026A0CC
// Releases it
void Struct_80269F9C::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}

// 0x8026A0EC
unsigned int Struct_80269F9C::fn_vt44() {
    return 0x7B;
}
