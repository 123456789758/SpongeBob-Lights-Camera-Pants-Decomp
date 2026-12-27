// The file name is made up (the original's isn't known).
// An object of type 2: an object of type 1 that can also be given more kinds of parts by its data.
// The names are made up.
#include "engine/objects/unk_80021BB0.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/objects/unk_8002780C.h"
#include "engine/objects/unk_80027A14.h"
#include "engine/objects/parts/unk_8002EAFC.h"

// 0x80027A14
Struct_80027A14::Struct_80027A14(const Struct_80026CAC& h, int type)
    : Struct_8002780C(h, type | 4) {}

// 0x80027A5C
Struct_80027A14::~Struct_80027A14() {}

// 0x80027AC4
bool Struct_80027A14::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027AC4* d = static_cast<Struct_80027AC4*>(data);
    Struct_8002780C::fn_vt24(world, data);
    if (d->unk64 != 0) {
        if (d->unk64->unk0 == 2) {
            unk28 = fn_80033064(this, d->unk64);
        } else if (d->unk64->unk0 == 4) {
            unk28 = fn_800DC2D4(this, d->unk64);
        }
    }
    if (d->unk6C != 0) {
        unk24 = fn_80046EA8(this, d->unk6C, d->fn_findChunk(0xA0006));
    }
    if (d->unk70 != 0) {
        unk40 = fn_8002EC4C(this, d->unk70);
        fn_8002FAB0(world->unk60, unk40);
    }
    if (d->unk74 != 0) {
        unk44 = fn_80048B6C(world->unk64, this, d->unk74);
    }
    return true;
}
