// Mother of Pearl: The Clamu's object (type 0x7F), which makes the Clamu part (see
// unk_8024E434.cpp). The file name and the names in it are made up.

#include "game/minigames/bonus/motherofpearl/unk_8024E2E4.h"
#include "game/minigames/bonus/motherofpearl/unk_8024E434.h"
#include "game/minigames/jellyfishfields/jellyfishswish/unk_8024A39C.h"
#include "engine/objects/unk_80027A14.h"
#include "engine/camera/unk_8004FA34.h"
#include "engine/world/unk_8006E550.h"

// 0x8024E2E4
Struct_8024E2E4::Struct_8024E2E4(const Struct_80026CAC& h, int type)
    : Struct_80127590(h, type) {
}

// 0x8024E328
Struct_8024E2E4::~Struct_8024E2E4() {
}

// 0x8024E390
// Sets it up, and makes its Clamu part
bool Struct_8024E2E4::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_8024E77C(this, static_cast<Struct_8024E77C_Data*>(data));
    return true;
}

// 0x8024E3DC
bool Struct_8024E2E4::fn_vt34() {
    return Struct_80127590::fn_vt34();
}

// 0x8024E3FC
void Struct_8024E2E4::fn_vt0C() {
    Struct_80127590::fn_vt0C();
}

// 0x8024E41C
// Its type
unsigned int Struct_8024E2E4::fn_vt44() {
    return 0x7F;
}
