// Weight & Sea: The weight station object (type 0x5F), which is given its script and the station's
// part. The file name and the names in it are made up.

#include "game/minigames/goolagoon/weightandsea/unk_8019D5F8.h"
#include "game/players/unk_800BE874.h"
#include "game/util/unk_8019C608.h"
#include "game/minigames/goolagoon/weightandsea/unk_801A23D0.h"
#include "engine/objects/unk_80021BB0.h"

// 0x8019D5F8
Struct_8019D5F8::Struct_8019D5F8(const Struct_80026CAC& h) : Struct_80021F3C(h, 0)
{
}

// 0x8019D640
Struct_8019D5F8::~Struct_8019D5F8()
{
}

// 0x8019D6A8
bool Struct_8019D5F8::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_80021F3C::fn_vt24(world, data);
    Struct_80024768* script = *reinterpret_cast<Struct_80024768**>(data + 1);
    if (script != 0) {
        unk24 = fn_80046EA8(this, script, data->fn_findChunk(0xA0006));
    }
    unk34 = fn_801A2490(this, data);
    return true;
}

// 0x8019D738
bool Struct_8019D5F8::fn_vt34()
{
    return Struct_80021F3C::fn_vt34();
}

// 0x8019D758
void Struct_8019D5F8::fn_vt0C()
{
    Struct_80021F3C::fn_vt0C();
}
