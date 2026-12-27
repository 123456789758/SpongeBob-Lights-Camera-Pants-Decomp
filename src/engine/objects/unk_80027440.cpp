// The file name is made up (the original's isn't known).
// A handle's constructors and operators (looking one up is inline). The names are made up.
#include "engine/objects/unk_80021BB0.h"

// 0x80027440
Struct_80026CAC::Struct_80026CAC(Struct_80021F3C* o) {
    unk0 = o->unk58.unk0;
}

// 0x8002744C
Struct_80026CAC::Struct_80026CAC(const Struct_80021F3C& o) {
    unk0 = o.unk58.unk0;
}

// 0x80027458
Struct_80026CAC& Struct_80026CAC::operator=(Struct_80021F3C* o) {
    if (o != 0) {
        unk0 = o->unk58.unk0;
    } else {
        unk0 = 0;
    }
    return *this;
}

// 0x80027478
bool Struct_80026CAC::operator==(Struct_80021F3C* o) const {
    return unk0 == o->unk58.unk0;
}
