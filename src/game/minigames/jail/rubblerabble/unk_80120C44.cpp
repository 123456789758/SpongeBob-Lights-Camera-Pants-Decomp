// Rubble Rabble: The rock conveyer's object (type 0x3E), which gets the conveyer (unk_8011BED4.cpp)
// as its part. The file name and the names in it are made up.
#include "game/minigames/jail/rubblerabble/unk_80120C44.h"
#include "game/minigames/jail/rubblerabble/unk_8011BED4.h"

// 0x80120C44
// The object of type 0x3E
Struct_80120C44::Struct_80120C44(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x80120C8C
Struct_80120C44::~Struct_80120C44() {
}

// 0x80120CF4
// Sets it up in world from data, and makes its mode part
bool Struct_80120C44::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_8011C0A4(this, (Struct_8011C0A4_Data*)data);
    return true;
}

// 0x80120D40
bool Struct_80120C44::fn_vt34() {
    return Struct_80021F3C::fn_vt34();
}

// 0x80120D60
void Struct_80120C44::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}
