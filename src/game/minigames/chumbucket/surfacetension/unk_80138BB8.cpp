// Surface Tension: The object of type 0x2F: it gets its collision part and the manager's part
// (unk_80127890.cpp). The file name and the names in it are made up.
#include "game/minigames/chumbucket/surfacetension/unk_80138BB8.h"
#include "game/minigames/chumbucket/surfacetension/unk_80127890.h"

// 0x80138BB8
Struct_80138BB8::Struct_80138BB8(const Struct_80026CAC& h) : Struct_80021F3C(h, 0) {
}

// 0x80138C00
Struct_80138BB8::~Struct_80138BB8() {
}

// 0x80138C68
// Sets it up from its data: gives it the collision part, and the part that tells where a character
// falls
bool Struct_80138BB8::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80138C68_Data* d = static_cast<Struct_80138C68_Data*>(data);
    Struct_80021F3C::fn_vt24(world, data);
    if (d->unk60 != 0) {
        unk24 = fn_80046EA8(this, d->unk60, d->fn_findChunk(0xA0006));
    }
    unk34 = fn_8012792C(this, static_cast<Struct_8012792C_Data*>(data));
    return true;
}

// 0x80138CF8
bool Struct_80138BB8::fn_vt34() {
    return Struct_80021F3C::fn_vt34();
}

// 0x80138D18
void Struct_80138BB8::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}
