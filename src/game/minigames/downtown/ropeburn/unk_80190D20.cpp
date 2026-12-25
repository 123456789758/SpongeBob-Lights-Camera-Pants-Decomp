// Rope Burn: The climber object (type 0x57): a player object that gives itself the climber's part
// (unk_8018D6C4.cpp). The file name and the names in it are made up.
#include "game/minigames/downtown/ropeburn/unk_80190D20.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017F308.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_80187194.h"
#include "game/minigames/downtown/ropeburn/unk_8018D6C4.h"
#include "engine/world/unk_8005C3B0.h"

// 0x80190D20
Struct_80190D20::Struct_80190D20(const Struct_80026CAC& h) : Struct_800B73C8(h, 0)
{
}

// 0x80190D68
Struct_80190D20::~Struct_80190D20()
{
}

// 0x80190DD0
// Sets it up with a climber's part
bool Struct_80190D20::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_8018D780(this, reinterpret_cast<Struct_8018D6C4_Data*>(data));
    return true;
}

// 0x80190E1C
bool Struct_80190D20::fn_vt34()
{
    return Struct_800B73C8::fn_vt34();
}

// 0x80190E3C
void Struct_80190D20::fn_vt0C()
{
    Struct_800B73C8::fn_vt0C();
}
