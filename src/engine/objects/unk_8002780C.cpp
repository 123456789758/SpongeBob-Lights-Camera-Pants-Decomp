// The file name is made up (the original's isn't known).
// An object of type 1: it's given the parts its data names the kinds of. The names are made up.
#include "engine/objects/unk_80021BB0.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/objects/unk_8002780C.h"

// 0x8002780C
Struct_8002780C::Struct_8002780C(const Struct_80026CAC& h, int type)
    : Struct_80021F3C(h, type | 2) {}

// 0x80027854
Struct_8002780C::~Struct_8002780C() {}

// 0x800278BC
bool Struct_8002780C::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800278BC* d = static_cast<Struct_800278BC*>(data);
    Struct_80021F3C::fn_vt24(world, data);
    fn_80022900();
    if (d->unk64 != 0) {
        if (d->unk64->unk0 == 0) {
            unk28 = fn_8003CB24(this, d->unk64);
        } else if (d->unk64->unk0 == 1) {
            unk28 = fn_8003A04C(this, d->unk64, d);
        } else if (d->unk64->unk0 == 3) {
            unk28 = fn_8004038C(this, d->unk64);
        }
    }
    fn_80022A30();
    fn_80022998();
    if (d->unk60 != 0) {
        switch (d->unk60->unk0) {
        case 0:
            unk38 = fn_8011B6DC(this, d->unk60);
            break;
        case 1:
            unk38 = fn_8004273C(this, d->unk60);
            break;
        case 2:
            unk38 = fn_80044B78(this, d->unk60);
            break;
        case 3:
            unk38 = fn_800431AC(this, d->unk60);
            break;
        }
    }
    fn_8002294C();
    if (d->unk68 != 0) {
        unk2C = fn_80030604(this, d->unk68, &unk6C->unk10);
    }
    return true;
}
