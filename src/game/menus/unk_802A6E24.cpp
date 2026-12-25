// The file name is made up (the original's isn't known).
// The credits screen's object (type 0x8B), which makes the credits' mode part. The names are made
// up.

#include "game/menus/unk_802A6E24.h"
#include "game/menus/unk_802A6B50.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "engine/sound/unk_80047788.h"
#include "engine/world/unk_8005C3B0.h"
#include "game/system/unk_800DA9D0.h"
#include "game/system/unk_800FD4DC.h"
#include "game/ui/widgets/unk_801F377C.h"
#include "game/ui/unk_801E47AC.h"
#include "game/rendering/unk_8010BC20.h"

// 0x802A6E24
Struct_802A6E24::Struct_802A6E24(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x802A6E6C
Struct_802A6E24::~Struct_802A6E24() {
}

// 0x802A6ED4
bool Struct_802A6E24::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80021F3C::fn_vt24(world, data);
    unk34 = fn_802A6BB8(this, data);
    return true;
}

// 0x802A6F20
bool Struct_802A6E24::fn_vt34() {
    return Struct_80021F3C::fn_vt34();
}

// 0x802A6F40
void Struct_802A6E24::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}

// 0x802A6F60
unsigned int Struct_802A6E24::fn_vt44() {
    return 0x8B;
}
