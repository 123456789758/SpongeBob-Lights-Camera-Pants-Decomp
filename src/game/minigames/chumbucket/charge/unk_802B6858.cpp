// Charge!: The flattening charge object (type 0x90), which makes its part (see unk_802B6AFC.cpp).
// The file name and the names in it are made up.
#include "game/minigames/chumbucket/charge/unk_802B6858.h"
#include "game/minigames/chumbucket/charge/unk_802B6AFC.h"
#include "engine/world/unk_8005C3B0.h"

// 0x802B6858
Struct_802B6858::Struct_802B6858(const Struct_80026CAC& h, int type) : Struct_80127590(h, type)
{
}

// 0x802B689C
Struct_802B6858::~Struct_802B6858()
{
}

// 0x802B6904
bool Struct_802B6858::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_802B6B64(this, data);
    return true;
}

// 0x802B6950
bool Struct_802B6858::fn_vt34()
{
    return Struct_80127590::fn_vt34();
}

// 0x802B6970
void Struct_802B6858::fn_vt0C()
{
    Struct_80127590::fn_vt0C();
}
