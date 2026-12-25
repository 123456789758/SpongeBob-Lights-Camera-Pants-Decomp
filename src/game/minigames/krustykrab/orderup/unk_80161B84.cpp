// Order Up: The object of type 0x4D: it gives itself the food manager's part (unk_80161FC4.cpp),
// and a script part if its data has one. The file name and the names in it are made up.
#include "game/minigames/krustykrab/orderup/unk_80161B84.h"
#include "game/minigames/krustykrab/orderup/unk_80161FC4.h"
#include "engine/system/unk_80020014.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/world/unk_8006E550.h"

// 0x80161B84
Struct_80161B84::Struct_80161B84(const Struct_80026CAC& h) : Struct_80021F3C(h, 0) {
}

// 0x80161BCC
Struct_80161B84::~Struct_80161B84() {
}

// 0x80161C34
// Sets it up from its data: the script part if it has one, then the food manager's part
bool Struct_80161B84::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80021F3C::fn_vt24(world, data);
    Struct_8016275C_Data* d = static_cast<Struct_8016275C_Data*>(data);
    if (d->unk60 != 0) {
        unk24 = fn_80046EA8(this, d->unk60, d->fn_findChunk(0xA0006));
    }
    unk34 = fn_80162800(this, d);
    return true;
}

// 0x80161CC4
bool Struct_80161B84::fn_vt34() {
    return Struct_80021F3C::fn_vt34();
}

// 0x80161CE4
void Struct_80161B84::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}

// 0x80161D04
unsigned int Struct_80161B84::fn_vt44() {
    return 0x4D;
}
