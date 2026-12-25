// Jig on the Brig: The object type (0x80) that makes a dancer's part (see unk_802578C4.cpp). The
// file name and the names in it are made up.
#include "game/minigames/sandstadium/jigonthebrig/unk_802539AC.h"
#include "game/minigames/sandstadium/jigonthebrig/unk_802578C4.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/sound/unk_80047788.h"
#include "game/ui/unk_801F65A4.h"

// unk_802578C4.cpp (its header doesn't declare it)

// 0x802539AC
Struct_802539AC::Struct_802539AC(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x802539F4
Struct_802539AC::~Struct_802539AC() {
}

// 0x80253A5C
// Sets the object up and gives it the dancer's part
bool Struct_802539AC::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_80257968(this, data);
    return true;
}

// 0x80253AA8
bool Struct_802539AC::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x80253AC8
void Struct_802539AC::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}

// 0x80253AE8
// The object's type
unsigned int Struct_802539AC::fn_vt44() {
    return 0x80;
}
