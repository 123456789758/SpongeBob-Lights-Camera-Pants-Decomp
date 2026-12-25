// The Bouncers: The tray players' object (type 103), which is given the player's part. The file
// name and the names in it are made up.

#include "engine/objects/parts/unk_80042014.h"
#include "game/minigames/krustykrab/thebouncers/unk_801D8218.h"
#include "game/minigames/krustykrab/thebouncers/unk_801DDCD0.h"

// 0x801D8218
Struct_801D8218::Struct_801D8218(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x801D82A8
Struct_801D8218::~Struct_801D8218() {
}

// 0x801D8338
bool Struct_801D8218::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    Struct_801D8218_Data* d = reinterpret_cast<Struct_801D8218_Data*>(data);
    unk80 = d->unkC4;
    unk84 = d->unkC8;
    unk88 = d->unkCC;
    unk8C = d->unkD0;
    unk90[0] = d->unkD4[0];
    unk90[1] = d->unkD4[1];
    unk98 = d->unkDC;
    unk9C = d->unkE0;
    unkA0 = d->unkE4;
    unk34 = fn_801DE214(this, data);
    if (unk38 != 0) {
        unk38->unk28 = reinterpret_cast<void (*)()>(fn_801DE4D4);
    }
    return true;
}

// 0x801D83F0
void Struct_801D8218::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}

// 0x801D8410
unsigned int Struct_801D8218::fn_vt44() {
    return 103;
}
