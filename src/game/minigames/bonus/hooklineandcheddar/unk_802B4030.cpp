// Hook, Line & Cheddar: The stretching arm's object (type 0x8E), which makes the arm's part (see
// unk_802B41DC.cpp). The file name and the names in it are made up.
#include "game/minigames/bonus/hooklineandcheddar/unk_802B4030.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_802B41DC.h"
#include "game/system/unk_800DA9D0.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_802840BC.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/system/unk_80020014.h"
#include "engine/rendering/unk_80062F18.h"

// 0x802B4030
Struct_802B4030::Struct_802B4030(const Struct_80026CAC& h) : Struct_80027A14(h, 0)
{
}

// 0x802B4090
Struct_802B4030::~Struct_802B4030()
{
}

// 0x802B4108
bool Struct_802B4030::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_80027A14::fn_vt24(world, data);
    Struct_802B4108_Data* d = static_cast<Struct_802B4108_Data*>(data);
    unk70 = d->unk78;
    unk74 = d->unk7C;
    unk78 = d->unk80;
    unk7C = d->unk84;
    unk80 = d->unk88;
    unk34 = fn_802B426C(this, d);
    return true;
}

// 0x802B4180
void Struct_802B4030::fn_vt0C()
{
    Struct_80021F3C::fn_vt0C();
    if (unk30 != 0) {
        unk30->unkB0->fn_8001D32C(unk70.unk0);
    }
}

// 0x802B41C4
unsigned int Struct_802B4030::fn_vt44()
{
    return 0x8E;
}
