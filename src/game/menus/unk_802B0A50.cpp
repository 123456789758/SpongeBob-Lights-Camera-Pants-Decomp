// The file name is made up (the original's isn't known).
// The progress map's object (type 0x8D), which makes the map's part (see unk_802B0BE8.cpp). The
// names are made up.
#include "game/menus/unk_802B0A50.h"
#include "game/menus/unk_802B0BE8.h"
#include "game/system/unk_800FD4DC.h"
#include "game/ui/unk_802AE2AC.h"
#include "game/ui/unk_801E47AC.h"
#include "game/ui/widgets/unk_801F377C.h"
#include "engine/camera/unk_80023FF8.h"

// 0x802B0A50
Struct_802B0A50::Struct_802B0A50(const Struct_80026CAC& h) : Struct_80021F3C(h, 0)
{
}

// 0x802B0A98
Struct_802B0A50::~Struct_802B0A50()
{
}

// 0x802B0B00
bool Struct_802B0A50::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_80021F3C::fn_vt24(world, data);
    Struct_802B0C74_Data* d = static_cast<Struct_802B0C74_Data*>(data);
    if (d->unk60 != 0) {
        unk24 = fn_80046EA8(this, (Struct_80024768*)d->unk60, data->fn_findChunk(0xA0006));
    }
    unk34 = fn_802B0C74(this, d);
    return true;
}

// 0x802B0B90
bool Struct_802B0A50::fn_vt34()
{
    return Struct_80021F3C::fn_vt34();
}

// 0x802B0BB0
void Struct_802B0A50::fn_vt0C()
{
    Struct_80021F3C::fn_vt0C();
}

// 0x802B0BD0
unsigned int Struct_802B0A50::fn_vt44()
{
    return 0x8D;
}
