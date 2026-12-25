// Weight & Sea: The lifting machine object (type 0x5E), which is given the lifter's part. The file
// name and the names in it are made up.

#include "game/minigames/goolagoon/weightandsea/unk_8019D4A4.h"
#include "game/minigames/goolagoon/weightandsea/unk_8019D8E4.h"
#include "game/players/unk_800B608C.h"
#include "game/util/unk_8019C608.h"
#include "game/minigames/goolagoon/weightandsea/unk_801A23D0.h"
#include "engine/objects/unk_80021BB0.h"

// 0x8019D4A4
Struct_8019D4A4::Struct_8019D4A4(const Struct_80026CAC& h) : Struct_800B73C8(h, 0)
{
}

// 0x8019D4EC
Struct_8019D4A4::~Struct_8019D4A4()
{
}

// 0x8019D554
bool Struct_8019D4A4::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_8019D968(this, reinterpret_cast<Struct_8019D448_Data*>(data));
    return true;
}

// 0x8019D5A0
bool Struct_8019D4A4::fn_vt34()
{
    return Struct_800B73C8::fn_vt34();
}

// 0x8019D5C0
void Struct_8019D4A4::fn_vt0C()
{
    Struct_800B73C8::fn_vt0C();
}
