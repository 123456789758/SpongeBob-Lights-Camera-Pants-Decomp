// Jig on the Brig: The object type (0x81) that makes the manager's part (see unk_80253B00.cpp). The
// file name and the names in it are made up.
#include "game/minigames/sandstadium/jigonthebrig/unk_80253858.h"
#include "game/minigames/sandstadium/jigonthebrig/unk_80253B00.h"
#include "game/minigames/sandstadium/jigonthebrig/unk_802578C4.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/sound/unk_80047788.h"
#include "game/ui/unk_801F65A4.h"

// 0x80253858
Struct_80253858::Struct_80253858(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x802538A0
Struct_80253858::~Struct_80253858() {
}

// 0x80253908
// Sets the object up and gives it the manager's part
bool Struct_80253858::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_80253CE8(this, data);
    return true;
}

// 0x80253954
bool Struct_80253858::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x80253974
void Struct_80253858::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}

// 0x80253994
// The object's type
unsigned int Struct_80253858::fn_vt44() {
    return 0x81;
}
