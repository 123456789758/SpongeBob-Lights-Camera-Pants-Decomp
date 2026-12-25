// The file name is made up (the original's isn't known).
// The collection browser's object (type 0x88), which makes the browser's mode part (see
// unk_802A6F78.cpp). The names are made up.

#include "game/menus/unk_802AA500.h"
#include "engine/world/unk_8005C3B0.h"
#include "game/minigames/bonus/lootscootin/unk_80263950.h"
#include "game/util/unk_8019C608.h"
#include "game/minigames/bonus/lootscootin/unk_8028FAF4.h"
#include "game/menus/unk_802A6F78.h"
#include "game/ui/unk_801E47AC.h"

// 0x802AA500
Struct_802AA500::Struct_802AA500(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x802AA548
Struct_802AA500::~Struct_802AA500() {
}

// 0x802AA5B0
bool Struct_802AA500::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80021F3C::fn_vt24(world, data);
    unk34 = fn_802A7128(this, static_cast<Struct_802AA500_Data*>(data));
    return true;
}

// 0x802AA5FC
bool Struct_802AA500::fn_vt34() {
    return Struct_80021F3C::fn_vt34();
}

// 0x802AA61C
void Struct_802AA500::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}

// 0x802AA63C
unsigned int Struct_802AA500::fn_vt44() {
    return 0x88;
}
