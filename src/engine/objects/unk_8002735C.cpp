// The file name is made up (the original's isn't known).
// An object of type 7: an object of type 2 with nothing of its own. The names are made up.
#include "engine/objects/unk_80021BB0.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/objects/unk_80027A14.h"
#include "engine/objects/unk_8002735C.h"

// 0x8002735C
Struct_8002735C::Struct_8002735C(const Struct_80026CAC& h, int type)
    : Struct_80027A14(h, type | 0x80) {}

// 0x800273A4
Struct_8002735C::~Struct_8002735C() {}

// 0x8002740C
bool Struct_8002735C::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    return true;
}
