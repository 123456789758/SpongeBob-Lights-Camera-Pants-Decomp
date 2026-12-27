// Rubble Rabble: The object of type 0x3D: a player's object, which gets the characters' behaviour
// part (unk_80117940.cpp) from its data. The file name and the names in it are made up.
#include "game/minigames/jail/rubblerabble/unk_8011B588.h"
#include "game/minigames/jail/rubblerabble/unk_80117AE0.h"

// 0x8011B588
// The object of type 0x3D: it keeps the part
Struct_8011B588::Struct_8011B588(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x8011B5D0
Struct_8011B588::~Struct_8011B588() {}

// 0x8011B638
// Makes its part from its data
bool Struct_8011B588::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_80117B64(this, data);
    return true;
}

// 0x8011B684
// Passes on to the base
bool Struct_8011B588::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x8011B6A4
// Passes on to the base
void Struct_8011B588::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}

// 0x8011B6C4
// Its type
unsigned int Struct_8011B588::fn_vt44() {
    return 0x3D;
}
