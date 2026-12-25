// Floor It: The car race's player object (type 0x69), which is given the car's behaviour part. The
// file name and the names in it are made up.

#include "game/minigames/boatingschool/floorit/unk_80201508.h"
#include "game/minigames/boatingschool/floorit/unk_80201614.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/camera/unk_8004CF80.h"
#include "game/players/unk_800B608C.h"
#include "engine/input/unk_80029550.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/world/unk_8006E550.h"

// 0x80201508
Struct_80201508::Struct_80201508(const Struct_80026CAC& h) : Struct_800B73C8(h, 0)
{
}

// 0x80201550
Struct_80201508::~Struct_80201508()
{
}

// 0x802015B8
bool Struct_80201508::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_80201858(this, reinterpret_cast<Struct_80201858_Data*>(data));
    return true;
}
