// Beats Me: The object players join the beat match as (type 0x6A). The file name and the names in
// it are made up.

#include "game/minigames/sandstadium/beatsme/unk_80209A88.h"
#include "engine/world/unk_8005C3B0.h"
#include "game/players/unk_800B608C.h"
#include "game/minigames/sandstadium/beatsme/unk_8020DAE8.h"

#include "engine/objects/parts/unk_800446B4.h"

// 0x80209A88
Struct_80209A88::Struct_80209A88(const Struct_80026CAC& h) : Struct_800B73C8(h, 0)
{
}

// 0x80209AD0
Struct_80209A88::~Struct_80209A88()
{
}

// What the player's render part calls before it draws
static void fn_80209C34(Struct_80042090* part);

// 0x80209B38
// Makes its beat match part
bool Struct_80209A88::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_8020DDA8(this, reinterpret_cast<Struct_8020DAE8_Data*>(data));
    if (unk38 != 0) {
        unk38->unk28 = (void (*)())fn_80209C34;
    }
    return true;
}

// 0x80209B9C
bool Struct_80209A88::fn_vt34()
{
    return Struct_800B73C8::fn_vt34();
}

// 0x80209BBC
void Struct_80209A88::fn_vt0C()
{
    Struct_800B73C8::fn_vt0C();
    static_cast<Struct_8020DAE8*>(fn_80209C90())->fn_8020EED0();
}

// 0x80209BF4
bool Struct_80209A88::fn_vt30()
{
    return Struct_80021F3C::fn_vt30();
}

// 0x80209C14
void Struct_80209A88::fn_vt10()
{
    Struct_80021F3C::fn_vt10();
}

// 0x80209C34
static void fn_80209C34(Struct_80042090* part)
{
    if (part == 0 || part->Struct_80023F8C::unk4 == 0 || part->Struct_80023F8C::unk4->fn_vt44() != 0x6A) {
        return;
    }
    static_cast<Struct_80209A88*>(part->Struct_80023F8C::unk4)->fn_80209C98();
}

// The player's two accessors. The original has them after fn_80209C34, in a file of their own with
// the rest of the player object: the beat match calls them, so it can't have seen their bodies.
// 0x80209C98
void Struct_80209A88::fn_80209C98()
{
}

// 0x80209C90
Struct_8002CE84* Struct_80209A88::fn_80209C90()
{
    return unk34;
}
