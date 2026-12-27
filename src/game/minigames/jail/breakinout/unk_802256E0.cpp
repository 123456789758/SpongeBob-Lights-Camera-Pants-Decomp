// Breakin' Out: The police claw's object (type 0x76), which keeps a mode part made from its data
// (see unk_802267DC.cpp) and takes one of its resources while it's loaded. The file name and the
// names in it are made up.

#include "game/minigames/jail/breakinout/unk_802256E0.h"
#include "engine/objects/parts/unk_80042014.h"
#include "game/minigames/jail/breakinout/unk_802267DC.h"
#include "game/minigames/jail/breakinout/unk_8022A220.h"

// The callback that draws the beam (unk_802267DC.cpp)
extern "C" void fn_80226F34();

// 0x802256E0
// Makes the object
Struct_802256E0::Struct_802256E0(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
    unk70 = 0;
}

// 0x80225730
// Frees it
Struct_802256E0::~Struct_802256E0() {
}

// 0x80225798
// Sets it up from its data: finds its resource and makes its mode part
bool Struct_802256E0::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk70 = fn_80064600(static_cast<Struct_802256E0_Data*>(data)->unk78);
    unk34 = fn_80226988(this, reinterpret_cast<Struct_80226988_Data*>(data));
    if (unk38 != 0) {
        unk38->unk28 = fn_80226F34;
    }
    return true;
}

// 0x8022580C
// Takes its resource once it's loaded
void Struct_802256E0::fn_vt0C() {
    unk70 = (int)fn_800646AC(unk70);
    Struct_80021F3C::fn_vt0C();
}

// 0x8022584C
// Its mode part
Struct_802267DC* Struct_802256E0::fn_8022584C() {
    return static_cast<Struct_802267DC*>(unk34);
}
