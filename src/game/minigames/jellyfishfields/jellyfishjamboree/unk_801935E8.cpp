// Jellyfish Jamboree: The whirlpool object (type 0x56): it gives itself the whirlpool part
// (unk_80190E74.cpp), and tells the jellyfish manager when it's gone. The file name and the names
// in it are made up.
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_801935E8.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8018507C.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_80190E74.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017BA64.h"
#include "engine/system/unk_80020014.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/math/unk_80093884.h"

// 0x801935E8
Struct_801935E8::Struct_801935E8(const Struct_80026CAC& h)
    : Struct_80027A14(h, 0x80), unk70(1.0f, 1.0f, 1.0f)
{
}

// 0x80193654
Struct_801935E8::~Struct_801935E8()
{
}

// 0x801936D8
// Gives itself a whirlpool part
bool Struct_801935E8::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_80190EF8(this, data);
    return true;
}

// 0x80193724
Struct_80190E74* Struct_801935E8::fn_80193724() const
{
    return static_cast<Struct_80190E74*>(unk34);
}

// 0x8019372C
// Tells the manager the whirlpool is gone
bool Struct_801935E8::fn_vt34()
{
    Struct_80190E74* part = static_cast<Struct_80190E74*>(unk34);
    if (part != 0 && part->fn_801931E8() != 0) {
        Struct_8018507C* p =
            fn_8017BBA0(static_cast<Struct_80190E74*>(unk34)->fn_801931E8());
        if (p != 0) {
            Struct_80026CAC h = fn_80061590();
            fn_8017BBA0(static_cast<Struct_80190E74*>(unk34)->fn_801931E8())->fn_80185270(h, false);
        }
    }
    return Struct_80021F3C::fn_vt34();
}

// 0x801937A8
void Struct_801935E8::fn_vt0C()
{
    Struct_80021F3C::fn_vt0C();
    fn_80094F10(&unk6C->unk10, &unk70);
}

// 0x801937E4
void Struct_801935E8::fn_vt10()
{
    Struct_80021F3C::fn_vt10();
    static_cast<Struct_80190E74*>(unk34)->fn_vt40();
}
