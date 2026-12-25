// Tethered & Weathered: The tumbleweed manager's object (type 0x3C), which gets the manager
// (unk_8011154C.cpp) as its part. The file name and the names in it are made up.
#include "game/minigames/bonus/tetheredandweathered/unk_8011780C.h"
#include "game/minigames/bonus/tetheredandweathered/unk_8011154C.h"

// The object of type 0x3C

// 0x8011780C
Struct_8011780C::Struct_8011780C(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x80117854
Struct_8011780C::~Struct_8011780C() {}

// 0x801178BC
// Makes its manager part from its data
bool Struct_8011780C::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_80111660(this, static_cast<Struct_80111660_Data*>(data));
    return true;
}

// 0x80117908
// Releases it
void Struct_8011780C::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}

// 0x80117928
// Its type
unsigned int Struct_8011780C::fn_vt44() {
    return 0x3C;
}
