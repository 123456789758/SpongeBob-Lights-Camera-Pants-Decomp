// Hook, Line & Cheddar: The line manager object (type 0x85), which keeps the settings and lists of
// names from its data and makes the manager's part. The file name and the names in it are made up.
#include "game/minigames/bonus/hooklineandcheddar/unk_802769A0.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_8028010C.h"
#include "game/effects/unk_800A6FC4.h"
#include "game/minigames/jail/rubblerabble/unk_80117940.h"

inline Struct_80007C74::Struct_80007C74() {}

// A number from 0 to n - 1
static inline unsigned int fn_random(unsigned int n) {
    return rand() % n;
}

// 0x802769A0
Struct_802769A0::Struct_802769A0(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x80276A34
Struct_802769A0::~Struct_802769A0() {
}

// 0x80276ADC
// Sets it up from its data and makes its part
bool Struct_802769A0::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_802769A0_Data* d = static_cast<Struct_802769A0_Data*>(data);
    Struct_80027A14::fn_vt24(world, data);
    unk70 = d->unk78;
    unkA4 = d->unk88;
    unkA8 = d->unk8C;
    unkAC = d->unk90;
    unkB0 = d->unk94;
    unkB4 = d->unk98;
    unkB8 = d->unk9C;
    unkBC = d->unkA0;
    unkC8 = d->unkAC;
    unkD0 = d->unkB4;
    unkD8 = d->unkBC;
    unkDC = d->unkC0;
    unkE0 = d->unkC4;
    unkE4 = d->unkC8;
    unkE8 = d->unkCC;
    fn_80117940(d->unk7C, &unk74, ",");
    fn_80117940(d->unk80, &unk84, ",");
    fn_80117940(d->unk84, &unk94, ",");
    unk34 = fn_802801C0(this, data);
    return true;
}

// 0x80276C48
void Struct_802769A0::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}

// 0x80276C68
Struct_8009A2A8 Struct_802769A0::fn_80276C68() {
    return unk84.unk0[fn_random(unk84.unk4)];
}
