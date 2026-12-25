// Flippin' Out: The kitchen's bench object (type 0x39), which gets the part that runs the bench
// (unk_80104D88.cpp) from its data. The file name and the names in it are made up.
#include "game/minigames/krustykrab/flippinout/unk_80104A9C.h"
#include "game/minigames/krustykrab/flippinout/unk_80104D88.h"
#include "engine/objects/unk_80021BB0.h"

// 0x80104A9C
// The bench's object
Struct_80104A9C::Struct_80104A9C(const Struct_80026CAC& h) : Struct_80021F3C(h, 0) {
}

// 0x80104AE4
Struct_80104A9C::~Struct_80104A9C() {
}

// 0x80104B4C
// Sets it up from its data: the part that runs the bench
bool Struct_80104A9C::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80104E6C_Data* d = static_cast<Struct_80104E6C_Data*>(data);
    Struct_80021F3C::fn_vt24(world, data);
    if (d->unk60 != 0) {
        unk24 = fn_80046EA8(this, d->unk60, d->fn_findChunk(0xA0006));
    }
    unk34 = fn_80104E6C(this, data);
    return true;
}

// 0x80104BDC
bool Struct_80104A9C::fn_vt34() {
    return Struct_80021F3C::fn_vt34();
}

// 0x80104BFC
void Struct_80104A9C::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}
