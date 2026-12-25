// Charge!: The object of type 0x91, which makes the part that waits for three flattened charge
// objects of one checkpoint (see unk_802B7A3C.cpp). The file name and the names in it are made up.
#include "game/minigames/chumbucket/charge/unk_802B78E8.h"
#include "game/minigames/chumbucket/charge/unk_802B7A3C.h"
#include "game/system/unk_800DA9D0.h"
#include "engine/world/unk_8005C3B0.h"

// 0x802B78E8
Struct_802B78E8::Struct_802B78E8(const Struct_80026CAC& h) : Struct_80027A14(h, 0)
{
}

// 0x802B7930
Struct_802B78E8::~Struct_802B78E8()
{
}

// 0x802B7998
bool Struct_802B78E8::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_802B7AA4(this, data);
    return true;
}

// 0x802B79E4
bool Struct_802B78E8::fn_vt34()
{
    return Struct_80021F3C::fn_vt34();
}

// 0x802B7A04
void Struct_802B78E8::fn_vt0C()
{
    Struct_80021F3C::fn_vt0C();
}
