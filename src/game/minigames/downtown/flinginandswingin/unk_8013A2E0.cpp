// Flingin' & Swingin': The object of type 0x45: it picks one of a list of names at random and finds
// the object that has it. The file name and the names in it are made up.
#include "game/minigames/downtown/flinginandswingin/unk_8013A2E0.h"
#include "game/minigames/jail/rubblerabble/unk_80117940.h"
#include "game/minigames/downtown/flinginandswingin/unk_80143C28.h"
#include <stdlib.h>

// 0x8013A2E0
// The object that names the anchors
Struct_8013A2E0::Struct_8013A2E0(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x8013A388
Struct_8013A2E0::~Struct_8013A2E0() {
}

// 0x8013A428
// Sets it up from its data: the names are split at the commas, and the numbers are copied
bool Struct_8013A2E0::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_8013A2E0_Data* d = static_cast<Struct_8013A2E0_Data*>(data);
    Struct_80027A14::fn_vt24(world, data);
    unk80 = d->unk7C[0];
    unk84 = d->unk7C[1];
    unk88 = d->unk7C[2];
    unk8C = d->unk7C[3];
    unk90 = d->unk7C[4];
    unk94 = d->unk7C[5];
    unk98 = d->unk7C[6];
    unk9C = d->unk7C[7];
    unkA0 = d->unk7C[8];
    unkA4 = d->unk7C[9];
    unkA8 = d->unk7C[10];
    unkAC = d->unk7C[11];
    unkB0 = d->unk7C[12];
    unkB4 = d->unk7C[13];
    unkB8 = d->unk7C[14];
    unkBC = d->unk7C[15];
    unkC0 = d->unk7C[16];
    unkC4 = d->unk7C[17];
    unkC8 = d->unk7C[18];
    unkCC = d->unk7C[19];
    unkD0 = d->unk7C[20];
    unkD4 = d->unk7C[21];
    unkD8 = d->unk7C[22];
    unkDC = d->unk7C[23];
    unkE0 = d->unk7C[24];
    unkE4 = d->unk7C[25];
    unkE8 = d->unkE4;
    unkEC = d->unkE8;
    unkF0 = d->unkEC;
    unkF4 = d->unkF0;
    unkF8 = d->unkF4;
    unkFC = d->unkF8;
    fn_80117940(Struct_8009A2A8(d->unk78), &unk70, ",");
    unk34 = fn_8014495C(this, data);
    return true;
}

// 0x8013A5AC
// Finds the object with one of its names, picked at random
void Struct_8013A2E0::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
    unsigned int count = unk70.unk4;
    unk100 = unk50->fn_8005E4E0(unk70.unk0[rand() % count].fn_80069074());
}
