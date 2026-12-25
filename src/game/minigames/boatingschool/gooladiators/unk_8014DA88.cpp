// Goo-ladiators: The pinball table's object (type 0x49): when it's set up it gives itself the
// table's part (the pinballs and power-ups, unk_8014AAD8.cpp). The file name and the names in it
// are made up.
#include "game/minigames/boatingschool/gooladiators/unk_8014DA88.h"
#include "game/minigames/boatingschool/gooladiators/unk_8014AAD8.h"
#include "game/effects/unk_800A6FC4.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/world/unk_8006E550.h"

// 0x8014DA88
Struct_8014DA88::Struct_8014DA88(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x8014DAD0
Struct_8014DA88::~Struct_8014DA88() {
}

// 0x8014DB38
// Sets it up in world from data, and gives it its part
bool Struct_8014DA88::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_8014ADA0(this, static_cast<Struct_8014DA88_Data*>(data));
    return true;
}

// 0x8014DB84
// Loads it and unloads it
bool Struct_8014DA88::fn_vt34() {
    return Struct_80027A14::fn_vt34();
}

// 0x8014DBA4
// Frees it
void Struct_8014DA88::fn_vt0C() {
    Struct_80027A14::fn_vt0C();
}
