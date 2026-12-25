// Charge!: The turntable's object (type 0x8F). The file name and the names in it are made up.
#include "game/minigames/chumbucket/charge/unk_802B69A8.h"
#include "game/minigames/chumbucket/charge/unk_802B603C.h"
#include "engine/world/unk_8005C3B0.h"

// 0x802B69A8
Struct_802B69A8::Struct_802B69A8(const Struct_80026CAC& h) : Struct_80027A14(h, 0)
{
}

// 0x802B69F0
Struct_802B69A8::~Struct_802B69A8()
{
}

// 0x802B6A58
bool Struct_802B69A8::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_802B60A4(this, data);
    return true;
}

// 0x802B6AA4
bool Struct_802B69A8::fn_vt34()
{
    return Struct_80021F3C::fn_vt34();
}

// 0x802B6AC4
void Struct_802B69A8::fn_vt0C()
{
    Struct_80021F3C::fn_vt0C();
}
