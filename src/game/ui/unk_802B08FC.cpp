// The file name is made up (the original's isn't known).
// The mini map's object (type 0x8C), which makes the mini map's part. The names are made up.
#include "game/ui/unk_802B08FC.h"
#include "game/system/unk_800FD4DC.h"
#include "game/ui/unk_802AE2AC.h"
#include "game/ui/unk_801E47AC.h"
#include "game/ui/widgets/unk_801F377C.h"
#include "engine/camera/unk_80023FF8.h"

// 0x802B08FC
Struct_802B08FC::Struct_802B08FC(const Struct_80026CAC& h) : Struct_80027A14(h, 0)
{
}

// 0x802B0944
Struct_802B08FC::~Struct_802B08FC()
{
}

// 0x802B09AC
bool Struct_802B08FC::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_802AE46C(this, (Struct_802AE46C_Data*)data);
    return true;
}

// 0x802B09F8
bool Struct_802B08FC::fn_vt34()
{
    return Struct_80021F3C::fn_vt34();
}

// 0x802B0A18
void Struct_802B08FC::fn_vt0C()
{
    Struct_80021F3C::fn_vt0C();
}

// 0x802B0A38
unsigned int Struct_802B08FC::fn_vt44()
{
    return 0x8C;
}
