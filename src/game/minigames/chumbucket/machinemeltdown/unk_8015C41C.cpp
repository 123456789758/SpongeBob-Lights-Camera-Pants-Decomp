// Machine Meltdown: The machine object (type 0x47): the machine part of unk_8015B4D4.cpp is made
// when it's set up from its data. The file name and the names in it are made up.
#include "game/minigames/chumbucket/machinemeltdown/unk_8015C41C.h"
#include "game/minigames/chumbucket/machinemeltdown/unk_8015B4D4.h"

// 0x8015C41C
Struct_8015C41C::Struct_8015C41C(const Struct_80026CAC& h, int type) : Struct_80127590(h, type) {
}

// 0x8015C460
Struct_8015C41C::~Struct_8015C41C() {
}

// 0x8015C4C8
// Sets it up from its data (the base object's, then the machine part)
bool Struct_8015C41C::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_8015B53C(this, static_cast<Struct_8015B53C_Data*>(data));
    return true;
}

// 0x8015C514
unsigned int Struct_8015C41C::fn_vt44() {
    return 0x47;
}
