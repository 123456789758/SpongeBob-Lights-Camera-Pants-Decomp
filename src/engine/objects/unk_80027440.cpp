// The file name is made up (the original's isn't known).
// A handle's constructors and operators (looking one up is inline). The names are made up.
#include "engine/objects/unk_80021BB0.h"

Struct_80026CAC::Struct_80026CAC(Struct_80021F3C* o) {
    unk0 = o->unk58.unk0;
}

Struct_80026CAC::Struct_80026CAC(const Struct_80021F3C& o) {
    unk0 = o.unk58.unk0;
}

Struct_80026CAC& Struct_80026CAC::operator=(Struct_80021F3C* o) {
    if (o != 0) {
        unk0 = o->unk58.unk0;
    } else {
        unk0 = 0;
    }
    return *this;
}

bool Struct_80026CAC::operator==(Struct_80021F3C* o) const {
    return unk0 == o->unk58.unk0;
}
