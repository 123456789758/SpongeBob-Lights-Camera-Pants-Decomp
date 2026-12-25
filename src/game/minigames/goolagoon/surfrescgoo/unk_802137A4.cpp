// Surf Resc-Goo: The fisher object, which is given the fisher's part. The file name and the names
// in it are made up.

#include "game/minigames/goolagoon/surfrescgoo/unk_802137A4.h"
#include "game/minigames/goolagoon/surfrescgoo/unk_802138F8.h"
#include "game/players/unk_800B608C.h"
#include "game/system/unk_800DA9D0.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"

// 0x802137A4
// Makes a fisher's object
Struct_802137A4::Struct_802137A4(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x802137EC
// Destroys it
Struct_802137A4::~Struct_802137A4() {
}

// 0x80213854
// Sets it up and gives it its fisher part
bool Struct_802137A4::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_8021397C(this, reinterpret_cast<Struct_8021397C_Data*>(data));
    return true;
}

// 0x802138A0
// Passes on to the base
bool Struct_802137A4::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x802138C0
// Releases it
void Struct_802137A4::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}

// 0x802138E0
// Its type
unsigned int Struct_802137A4::fn_vt44() {
    return 0x6C;
}
