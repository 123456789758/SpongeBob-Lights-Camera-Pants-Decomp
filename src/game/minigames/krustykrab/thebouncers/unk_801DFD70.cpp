// The Bouncers: The path object (type 0x68), which reads the names of its spawner and points and is
// given the tray path part. The file name and the names in it are made up.

#include "game/minigames/krustykrab/thebouncers/unk_801DFD70.h"
#include "game/minigames/krustykrab/thebouncers/unk_801DFF1C.h"
#include "engine/objects/unk_80027A14.h"
#include "engine/objects/unk_80021BB0.h"
#include "game/minigames/krustykrab/thebouncers/unk_801DDCD0.h"

// 0x801DFD70
Struct_801DFD70::Struct_801DFD70(const Struct_80026CAC& h) : Struct_80027A14(h, 0)
{
}

// 0x801DFDE8
Struct_801DFD70::~Struct_801DFD70()
{
}

// 0x801DFE6C
// Reads the names and makes its path part
bool Struct_801DFD70::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_80027A14::fn_vt24(world, data);
    Struct_801DFE6C_Data* d = static_cast<Struct_801DFE6C_Data*>(data);
    unk70 = d->unk78;
    unk74 = d->unk7C;
    unk78 = d->unk80 != 0;
    unk34 = fn_801DFFE4(this, data);
    return true;
}

// 0x801DFEE4
void Struct_801DFD70::fn_vt0C()
{
    Struct_80021F3C::fn_vt0C();
}
