// Pedal of Honor: The player object (type 98), which is given the player's part. The file name and
// the names in it are made up.

#include "game/minigames/boatingschool/pedalofhonor/unk_801D1CF4.h"
#include "engine/objects/unk_80021BB0.h"
#include "game/players/unk_800B608C.h"
#include "game/minigames/boatingschool/pedalofhonor/unk_801D2C88.h"
#include "game/rendering/unk_801CFC2C.h"
#include "engine/world/unk_8006E550.h"

// 0x801D1CF4
Struct_801D1CF4::Struct_801D1CF4(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x801D1D3C
Struct_801D1CF4::~Struct_801D1CF4() {
}

// 0x801D1DA4
bool Struct_801D1CF4::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_801D2E4C(this, data);
    return true;
}

// 0x801D1DF0
bool Struct_801D1CF4::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x801D1E10
void Struct_801D1CF4::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}
