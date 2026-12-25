// Hook, Line & Cheddar: The line object (type 0x87), which makes the line's mode part (see
// unk_80276FC0.cpp). The file name and the names in it are made up.
#include "game/minigames/bonus/hooklineandcheddar/unk_802840BC.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_802765C8.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_80276FC0.h"
#include "game/effects/unk_800A6FC4.h"

inline Struct_80007C74::Struct_80007C74() {}

inline Struct_80007C74 operator+(const RwV3d& a, const Struct_80007C74& b) {
    return Struct_80007C74(a.x + b.x, a.y + b.y, a.z + b.z);
}

// 0x802765C8
Struct_802765C8::Struct_802765C8(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x80276628
Struct_802765C8::~Struct_802765C8() {
}

// 0x802766A0
// Sets it up from its data and makes its mode part
bool Struct_802765C8::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_802765C8_Data* d = static_cast<Struct_802765C8_Data*>(data);
    Struct_80027A14::fn_vt24(world, data);
    unk70 = d->unk78;
    unk74 = (Struct_800A76D8*)fn_80064600(d->unk7C);
    unk78 = d->unk80;
    unk7C = d->unk84;
    unk80 = d->unk88;
    unk84 = d->unk8C;
    unk8C = d->unk94;
    unk94 = d->unk9C;
    unk9C = d->unkA4;
    unkA8 = d->unkB0;
    unkB4 = d->unkBC;
    unkBC = d->unkC4;
    unkC4 = d->unkCC;
    unkC8 = d->unkD0;
    unkCC = d->unkD4;
    unkEC = d->unkF4;
    unk10C = d->unk114;
    unk124 = d->unk12C;
    unk13C = d->unk144;
    unk14C = d->unk154;
    unk15C = d->unk164;
    unk160 = d->unk168;
    unk164 = d->unk16C;
    unk168 = d->unk170;
    unk170 = d->unk178;
    unk174 = d->unk17C;
    unk180 = d->unk188;
    unk34 = fn_80278568(this, data);
    if (unk38 != 0) {
        unk38->unk28 = (void (*)())Struct_80276FC0::fn_802786B8;
    }
    return true;
}

// 0x80276948
// Its resources are loaded: the lightning effect is one of them
void Struct_802765C8::fn_vt0C() {
    unk74 = (Struct_800A76D8*)fn_800646AC((int)unk74);
    Struct_80021F3C::fn_vt0C();
}
