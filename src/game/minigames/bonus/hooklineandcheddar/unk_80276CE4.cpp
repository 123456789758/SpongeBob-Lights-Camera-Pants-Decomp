// Hook, Line & Cheddar: The player object (type 0x86), which makes the player's mode part (see
// unk_802840BC.cpp). The file name and the names in it are made up.
#include "game/minigames/bonus/hooklineandcheddar/unk_802840BC.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_80276CE4.h"
#include "game/effects/unk_800A6FC4.h"

// Makes the player's mode part: unk_802840BC.cpp (its header doesn't declare it)

// 0x80276CE4
Struct_80276CE4::Struct_80276CE4(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x80276DA4
Struct_80276CE4::~Struct_80276CE4() {
}

// 0x80276E54
// Sets it up from its data and makes its mode part
bool Struct_80276CE4::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80276CE4_Data* d = static_cast<Struct_80276CE4_Data*>(data);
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
    unkBC.unk0 = d->unk100;
    unkBC.unk4 = d->unk104;
    unkC8 = d->unk108;
    unkCC = d->unk10C;
    unkD0[0] = d->unk110;
    unkD0[1] = d->unk118;
    unkD0[2] = d->unk120;
    unkE8 = d->unk128;
    unk34 = fn_80285450(this, data);
    return true;
}

// 0x80276F88
void Struct_80276CE4::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}
