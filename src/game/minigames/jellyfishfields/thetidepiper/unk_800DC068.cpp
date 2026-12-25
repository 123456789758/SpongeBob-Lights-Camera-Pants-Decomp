// The Tide Piper: The jellyfish's scripts' functions (getting and setting its thrust part's values,
// registered on the jellyfish's type), and the jellyfish object itself: made from its data with a
// thrust part, holding the name of its animation and how much its model is scaled. The file name
// and the names in it are made up.
#include "game/minigames/jellyfishfields/thetidepiper/unk_800DC068.h"
#include "game/minigames/jellyfishfields/thetidepiper/unk_800DB18C.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/unk_80027A14.h"
#include "engine/util/unk_8009A140.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmCallScript.h"
#include "engine/math/unk_80093884.h"

// 0x800DC068
Struct_800DC068::Struct_800DC068(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
    unk70 = 1.0f;
    unk74 = 1.0f;
    unk78 = 1.0f;
}

// 0x800DC0D8
Struct_800DC068::~Struct_800DC068() {
}

// 0x800DC150
// Sets it up in world from data, and gives it its thrust part
bool Struct_800DC068::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk7C = static_cast<Struct_800DC068_Data*>(data)->unk78;
    unk34 = fn_800DB2AC(this, static_cast<Struct_800DC068_Data*>(data));
    return true;
}

// 0x800DC1A8
// Loads it and unloads it: it stops its animation first
bool Struct_800DC068::fn_vt34() {
    if (unk30 != 0) {
        Struct_8001CAB8* blender = unk30->unkB0;
        if (blender != 0) {
            blender->fn_8001D09C(0.0f);
            blender->fn_8001CC84();
        }
    }
    return Struct_80027A14::fn_vt34();
}

// 0x800DC20C
// Takes the scale out of its matrix
void Struct_800DC068::fn_800DC20C() {
    fn_80094F10(&unk6C->unk10, (Struct_80007C74*)&unk70);
}

// 0x800DC238
// Frees it
void Struct_800DC068::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
    fn_800DC20C();
    fn_800DC27C();
}

// 0x800DC27C
// Plays its animation
void Struct_800DC068::fn_800DC27C() {
    if (unk30 != 0) {
        Struct_8001CAB8* blender = unk30->unkB0;
        if (blender != 0) {
            blender->fn_8001D32C(unk7C.fn_80069074());
        }
    }
}
