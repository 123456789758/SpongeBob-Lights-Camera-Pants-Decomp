// Blistering Barnacles: The apparatus's object (type 0x34), which gets the apparatus as its part
// (in unk_800E979C.cpp). The file name and the names in it are made up.
#include "game/minigames/downtown/blisteringbarnacles/unk_800EEFB8.h"
#include "game/minigames/downtown/blisteringbarnacles/unk_800E979C.h"
#include "engine/objects/parts/unk_80042014.h"

// 0x800EEFB8
Struct_800EEFB8::Struct_800EEFB8(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x800EF000
Struct_800EEFB8::~Struct_800EEFB8() {
}

// 0x800EF068
// Sets it up from its data, and gives it the apparatus as its part
bool Struct_800EEFB8::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_800E9AE0(this, static_cast<Struct_800E9AE0*>(data));
    if (unk38 != 0) {
        unk38->unk28 = fn_800EA1F4;
    }
    return true;
}

// 0x800EF0CC
bool Struct_800EEFB8::fn_vt34() {
    return Struct_80021F3C::fn_vt34();
}

// 0x800EF0EC
void Struct_800EEFB8::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}
