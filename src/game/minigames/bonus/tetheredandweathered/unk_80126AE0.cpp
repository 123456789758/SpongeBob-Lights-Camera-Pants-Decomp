// Tethered & Weathered: The object of type 0x41: like type 0x40's (unk_80127590.cpp), but it gets
// the wind meter's part (unk_801257B8.cpp) from its data. The file name and the names in it are
// made up.
#include "game/minigames/bonus/tetheredandweathered/unk_80126AE0.h"
#include "game/minigames/bonus/tetheredandweathered/unk_801257B8.h"
#include "game/objects/unk_80127590.h"

// 0x80126AE0
// The object of type 0x41
Struct_80126AE0::Struct_80126AE0(const Struct_80026CAC& h, int type) : Struct_80127590(h, type) {
}

// 0x80126B24
Struct_80126AE0::~Struct_80126AE0() {
}

// 0x80126B8C
// Sets it up in world from data, and makes its mode part
bool Struct_80126AE0::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_801268A0(this, data);
    return true;
}
