// Rock Bottom: A player's place (object type 0x5B): a player object that gives itself the player's
// part (unk_80198F7C.cpp). The file name and the names in it are made up.
#include "game/minigames/sandstadium/rockbottom/unk_801958F8.h"
#include "game/minigames/sandstadium/rockbottom/unk_80198F7C.h"
#include "game/ui/unk_801F65A4.h"
#include "engine/world/unk_8005C3B0.h"

// 0x801958F8
Struct_801958F8::Struct_801958F8(const Struct_80026CAC& h) : Struct_800B73C8(h, 0)
{
}

// 0x80195940
Struct_801958F8::~Struct_801958F8()
{
}

// 0x801959A8
bool Struct_801958F8::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_800B73C8::fn_vt24(world, data);
    return true;
}

// 0x801959CC
void Struct_801958F8::fn_vt5C(Struct_80022270* data)
{
    Struct_80198178_Data* d = reinterpret_cast<Struct_80198178_Data*>(data);
    Struct_80198178* part = fn_80199030(this, &d->unkC4);
    part->fn_800BEBE8(d, true);
    unk34 = part;
}

// 0x80195A24
bool Struct_801958F8::fn_vt34()
{
    return Struct_800B73C8::fn_vt34();
}

// 0x80195A44
void Struct_801958F8::fn_vt0C()
{
    Struct_800B73C8::fn_vt0C();
}
