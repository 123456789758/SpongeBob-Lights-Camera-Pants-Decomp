// The file name is made up (the original's isn't known).
// An object of type 8: set up from its data, it takes a cut scene player part (made by
// unk_80054EDC.cpp). The names are made up.
#include "engine/objects/unk_80021BB0.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/cutscenes/unk_80026928.h"
#include "engine/cutscenes/unk_80054C8C.h"

// The cut scene object whose scene is playing (0 if none)
Struct_80021F3C* lbl_804E6798;

// 0x80026928
Struct_80026928::Struct_80026928(const Struct_80026CAC& h, int type)
    : Struct_80021F3C(h, type | 0x100) {
    unk78 = 0;
}

// 0x80026978
Struct_80026928::~Struct_80026928() {}

// 0x800269E0
bool Struct_80026928::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800269E0* d = static_cast<Struct_800269E0*>(data);
    if (d->unk64 == 0 || *d->unk64 == '\0') {
        return false;
    }
    if (!Struct_80021F3C::fn_vt24(world, data)) {
        return false;
    }
    if (d->unk60 != 0) {
        unk24 = fn_80046EA8(this, d->unk60, d->fn_findChunk(0xA0006));
    }
    unk70 = d->unk68;
    unk74 = d->unk6C;
    unk78 = d->unk64;
    fn_80022CB8(new Struct_8005583C(this));
    return true;
}
