// Weight & Sea: The player object (type 0x5D), which is given the player's part. The file name and
// the names in it are made up.

#include "game/minigames/goolagoon/weightandsea/unk_8019D790.h"
#include "game/players/unk_800B608C.h"
#include "game/util/unk_8019C608.h"
#include "game/minigames/goolagoon/weightandsea/unk_801A5D60.h"
#include "engine/objects/unk_80021BB0.h"

// 0x8019D790
Struct_8019D790::Struct_8019D790(const Struct_80026CAC& h) : Struct_800B73C8(h, 0)
{
}

// 0x8019D7D8
Struct_8019D790::~Struct_8019D790()
{
}

// 0x8019D840
bool Struct_8019D790::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_801A5DE4(this, reinterpret_cast<Struct_801A5D60_Data*>(data));
    return true;
}

// 0x8019D88C
bool Struct_8019D790::fn_vt34()
{
    return Struct_800B73C8::fn_vt34();
}

// 0x8019D8AC
void Struct_8019D790::fn_vt0C()
{
    Struct_800B73C8::fn_vt0C();
}
