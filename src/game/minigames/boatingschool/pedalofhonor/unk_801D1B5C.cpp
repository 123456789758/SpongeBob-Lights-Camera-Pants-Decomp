// Pedal of Honor: The object with ramps (type 99), which is given its script and the ramp part. The
// file name and the names in it are made up.

#include "game/minigames/boatingschool/pedalofhonor/unk_801D1B5C.h"
#include "game/minigames/boatingschool/pedalofhonor/unk_801D1E48.h"
#include "engine/objects/unk_80021BB0.h"
#include "game/minigames/boatingschool/pedalofhonor/unk_801D2C88.h"
#include "game/rendering/unk_801CFC2C.h"
#include "engine/world/unk_8006E550.h"

// 0x801D1B5C
Struct_801D1B5C::Struct_801D1B5C(const Struct_80026CAC& h) : Struct_80021F3C(h, 0) {
}

// 0x801D1BA4
Struct_801D1B5C::~Struct_801D1B5C() {
}

// 0x801D1C0C
bool Struct_801D1B5C::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80021F3C::fn_vt24(world, data);
    Struct_801D1ECC_Data* d = static_cast<Struct_801D1ECC_Data*>(data);
    if (d->unk60 != 0) {
        unk24 = fn_80046EA8(this, d->unk60, data->fn_findChunk(0xA0006));
    }
    unk34 = fn_801D1ECC(this, data);
    return true;
}

// 0x801D1C9C
bool Struct_801D1B5C::fn_vt34() {
    return Struct_80021F3C::fn_vt34();
}

// 0x801D1CBC
void Struct_801D1B5C::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}
