// Rock Bottom: The stage object (type 0x5C): it gets its script and gives itself the stage's part
// (unk_80195A7C.cpp). The file name and the names in it are made up.
#include "game/minigames/sandstadium/rockbottom/unk_80195774.h"
#include "game/minigames/sandstadium/rockbottom/unk_80198F7C.h"
#include "game/ui/unk_801F65A4.h"
#include "game/minigames/sandstadium/rockbottom/unk_80195A7C.h"
#include "engine/world/unk_8005C3B0.h"

// 0x80195774
Struct_80195774::Struct_80195774(const Struct_80026CAC& h) : Struct_80021F3C(h, 0)
{
}

// 0x801957D4
Struct_80195774::~Struct_80195774()
{
}

// 0x8019584C
// Gets its script and its part
bool Struct_80195774::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_80021F3C::fn_vt24(world, data);
    Struct_801956F0_Data* d = static_cast<Struct_801956F0_Data*>(data);
    if (d->unk60 != 0) {
        unk24 = fn_80046EA8(this, d->unk60, d->fn_findChunk(0xA0006));
    }
    unk34 = fn_80195B74(this, d);
    return true;
}

// 0x801958DC
void Struct_80195774::fn_vt0C()
{
}
