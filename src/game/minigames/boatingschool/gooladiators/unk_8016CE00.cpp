// Goo-ladiators: The object of type 0x4E: it sets up the goo launcher (unk_8016B468.cpp) from its
// data as its mode part, and puts its frame back at the origin when it's released. The file name
// and the names in it are made up.
#include "game/minigames/boatingschool/gooladiators/unk_8016CE00.h"
#include "game/minigames/boatingschool/gooladiators/unk_8016B468.h"
#include "game/minigames/boatingschool/gooladiators/unk_8016D018.h"

// 0x8016CE00
// The object of type 0x4E: with no name yet
Struct_8016CE00::Struct_8016CE00(const Struct_80026CAC& h, int type) : Struct_80127590(h, type) {
    unk70 = "";
}

// 0x8016CE50
Struct_8016CE00::~Struct_8016CE00() {
}

// 0x8016CEB8
// Sets it up in world from data, and makes the launcher
bool Struct_8016CE00::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk70 = static_cast<Struct_8016B604_Data*>(data)->unk7C;
    unk34 = fn_8016B604(this, static_cast<Struct_8016B604_Data*>(data));
    return true;
}

// 0x8016CF0C
// Puts its frame back at the origin (keeping how it's turned), then releases it
void Struct_8016CE00::fn_vt0C() {
    Struct_80031DC8_Matrix m = fn_matrix();
    m.pos.x = 0.0f;
    m.pos.y = 0.0f;
    m.pos.z = 0.0f;
    m.flags &= ~0x20000;
    RwFrameTransform(unk6C, &m, 0);
    Struct_80127590::fn_vt0C();
}

// 0x8016CFF8
// Gets the launcher of o (the object's mode part)
Struct_8016B468* fn_8016CFF8(Struct_80021F3C* o) {
    return static_cast<Struct_8016B468*>(o->unk34);
}
