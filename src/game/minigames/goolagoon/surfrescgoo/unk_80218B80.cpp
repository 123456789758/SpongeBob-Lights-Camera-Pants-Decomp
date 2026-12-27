// Surf Resc-Goo: The whirlpool's object. The file name and the names in it are made up.

#include "game/minigames/goolagoon/surfrescgoo/unk_8021877C.h"
#include "game/minigames/goolagoon/surfrescgoo/unk_80218D18.h"
#include "game/system/unk_800FD4DC.h"
#include "game/ui/unk_801E1008.h"

// 0x80218B80
// Makes a whirlpool's object
Struct_80218B80::Struct_80218B80(const Struct_80026CAC& h) : Struct_80021F3C(h, 0) {
}

// 0x80218BC8
// Destroys it
Struct_80218B80::~Struct_80218B80() {
}

// 0x80218C30
// Gets its script and its whirlpool
bool Struct_80218B80::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80021F3C::fn_vt24(world, data);
    Struct_80218D9C_Data* d = static_cast<Struct_80218D9C_Data*>(data);
    if (d->unk60 != 0) {
        unk24 = fn_80046EA8(this, d->unk60, d->fn_findChunk(0xA0006));
    }
    unk34 = fn_80218D9C(this, d);
    return true;
}

// 0x80218CC0
// Passes on to the base
bool Struct_80218B80::fn_vt34() {
    return Struct_80021F3C::fn_vt34();
}

// 0x80218CE0
// Releases it
void Struct_80218B80::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}

// 0x80218D00
// Its type
unsigned int Struct_80218B80::fn_vt44() {
    return 0x77;
}
