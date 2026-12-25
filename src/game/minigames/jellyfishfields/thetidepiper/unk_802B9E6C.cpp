// The Tide Piper: King Jellyfish's object (type 0x92) and its values; its part is in
// unk_802B8354.cpp. The file name and the names in it are made up.
#include "game/minigames/jellyfishfields/thetidepiper/unk_802B9E6C.h"
#include "game/minigames/jellyfishfields/thetidepiper/unk_802B8354.h"
#include "game/system/unk_800DA9D0.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"

// 0x802B9E6C
Struct_802B9E6C::Struct_802B9E6C(const Struct_80026CAC& h, int type)
    : Struct_80127590(h, type), unk70(0), unk80(0), unk84(0), unkAC(0), unkB0(0)
{
}

// 0x802B9EC8
Struct_802B9E6C::~Struct_802B9E6C()
{
}

// King Jellyfish's values in its object data
struct Struct_802B9F30_Data {
    /* 0x00 */ char unk0[0x7C];
    /* 0x7C */ const char* unk7C;
    /* 0x80 */ float unk80, unk84, unk88;
    /* 0x8C */ const char* unk8C;
    /* 0x90 */ const char* unk90;
    /* 0x94 */ float unk94, unk98, unk9C, unkA0, unkA4, unkA8, unkAC, unkB0;
    /* 0xB4 */ const char* unkB4;
    /* 0xB8 */ const char* unkB8;
    /* 0xBC */ float unkBC, unkC0, unkC4, unkC8, unkCC, unkD0, unkD4, unkD8, unkDC, unkE0, unkE4;
};

// 0x802B9F30
bool Struct_802B9E6C::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_80127590::fn_vt24(world, data);
    const Struct_802B9F30_Data* d = (const Struct_802B9F30_Data*)data;
    unk70 = d->unk7C;
    unk74 = d->unk80;
    unk78 = d->unk84;
    unk7C = d->unk88;
    unk80 = d->unk8C;
    unk84 = d->unk90;
    unk88 = d->unk94;
    unk8C = d->unk98;
    unk90 = d->unk9C;
    unk94 = 0.017453292f * d->unkA0;
    unk98 = d->unkA4;
    unk9C = d->unkA8;
    unkA0 = d->unkAC;
    unkA4 = d->unkB0;
    unkAC = d->unkB4;
    unkB0 = d->unkB8;
    unkB4 = d->unkBC;
    unkB8 = d->unkC0;
    unkBC = d->unkC4;
    unkC0 = d->unkC8;
    unkC4 = d->unkCC;
    unkC8 = d->unkD0;
    // (the last four weights all go into the same value: the other three are never set)
    unkCC = d->unkD4;
    unkCC = d->unkD8;
    unkCC = d->unkDC;
    unkCC = d->unkE0;
    unkA8 = d->unkE4;
    unk34 = fn_802B83BC(this, data);
    return true;
}
