// Flingin' & Swingin': The player's object (type 0x44): it keeps its line, connection and effects
// (by name) and makes its part (unk_8013B844.cpp). The file name and the names in it are made up.
#include "game/minigames/downtown/flinginandswingin/unk_8013A068.h"
#include "game/minigames/downtown/flinginandswingin/unk_8013B844.h"

// 0x8013A068
// The player's object: its names start empty
Struct_8013A068::Struct_8013A068(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x8013A128
Struct_8013A068::~Struct_8013A068() {
}

// 0x8013A1D0
// Sets it up from its data (the names and numbers), and gives it its part
bool Struct_8013A068::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_8013A068_Data* d = static_cast<Struct_8013A068_Data*>(data);
    Struct_800B608C::fn_vt24(world, data);
    unk80 = d->unkC4;
    unk84 = d->unkC8;
    unk88 = d->unkCC;
    unk8C = d->unkD0;
    unk90 = d->unkD4;
    unk94 = d->unkD8;
    unk98 = d->unkDC;
    unk9C = d->unkE0;
    unkA0 = d->unkE4;
    unkA4 = d->unkE8;
    unkA8 = d->unkEC;
    unkAC = d->unkF0;
    unkB0 = d->unkF4;
    unkB4 = d->unkF8;
    unkB8 = d->unkFC;
    unk34 = fn_8013C56C(this, reinterpret_cast<Struct_800BEBE8_Data*>(d));
    return true;
}

// 0x8013A2A8
void Struct_8013A068::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}
