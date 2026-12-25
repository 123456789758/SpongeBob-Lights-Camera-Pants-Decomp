// Rope Burn: The battery carrier's player object (type 0x58), which is given the carrier's
// behaviour part. The file name and the names in it are made up.

#include "game/minigames/downtown/ropeburn/unk_801B2488.h"
#include "game/minigames/downtown/ropeburn/unk_801B25DC.h"
#include "game/players/unk_800B608C.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/system/unk_80020014.h"

// 0x801B2488
Struct_801B2488::Struct_801B2488(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x801B24D0
Struct_801B2488::~Struct_801B2488() {
}

// 0x801B2538
// Sets it up, with its behaviour part
bool Struct_801B2488::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_801B2660(this, reinterpret_cast<Struct_801B2660_Data*>(data));
    return true;
}

// 0x801B2584
bool Struct_801B2488::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x801B25A4
void Struct_801B2488::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}

// 0x801B25C4
// Its type
unsigned int Struct_801B2488::fn_vt44() {
    return 0x58;
}
