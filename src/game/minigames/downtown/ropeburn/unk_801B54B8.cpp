// Rope Burn: The winch puzzle's manager object (type 0x5A), which is given the manager's mode part.
// The file name and the names in it are made up.

#include "game/minigames/downtown/ropeburn/unk_801B54B8.h"
#include "game/minigames/downtown/ropeburn/unk_801B560C.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/unk_80027A14.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/world/unk_8005C3B0.h"

// 0x801B54B8
Struct_801B54B8::Struct_801B54B8(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x801B5500
Struct_801B54B8::~Struct_801B54B8() {
}

// 0x801B5568
// Sets it up, with its manager part
bool Struct_801B54B8::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_801B5690(this, static_cast<Struct_801B5690_Data*>(data));
    return true;
}

// 0x801B55B4
bool Struct_801B54B8::fn_vt34() {
    return Struct_80021F3C::fn_vt34();
}

// 0x801B55D4
void Struct_801B54B8::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}

// 0x801B55F4
// Its type
unsigned int Struct_801B54B8::fn_vt44() {
    return 0x5A;
}
