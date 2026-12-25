// Inflatable Pants: The manager object (type 0x60), which gets the manager's part
// (unk_801BCAB8.cpp). The file name and the names in it are made up.

#include "game/minigames/goolagoon/inflatablepants/unk_801B88D0.h"
#include "game/players/unk_800BE874.h"
#include "engine/objects/unk_80027A14.h"
#include "game/util/unk_8019C608.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801BCAB8.h"
#include "engine/world/unk_8005C3B0.h"

// 0x801B88D0
Struct_801B88D0::Struct_801B88D0(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x801B8918
Struct_801B88D0::~Struct_801B88D0() {
}

// 0x801B8980
// Sets it up, with its mode part
bool Struct_801B88D0::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_801BCD64(this, data);
    return true;
}

// 0x801B89CC
bool Struct_801B88D0::fn_vt34() {
    return Struct_80021F3C::fn_vt34();
}

// 0x801B89EC
void Struct_801B88D0::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}

// 0x801B8A0C
Struct_801BCA70* Struct_801B88D0::fn_801B8A0C() const {
    return reinterpret_cast<Struct_801BCA70*>(unk34);
}
