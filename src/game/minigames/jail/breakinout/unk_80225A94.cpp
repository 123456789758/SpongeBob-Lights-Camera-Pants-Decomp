// Breakin' Out: The watch lights: an object (type 0x75) that keeps a mode part made from its data.
// The file name and the names in it are made up.

#include "game/minigames/jail/breakinout/unk_80225A94.h"
#include "game/minigames/jail/breakinout/unk_80225C48.h"
#include "game/minigames/jail/breakinout/unk_8022FDDC.h"
#include "game/minigames/jail/breakinout/unk_802350B4.h"
#include "engine/animation/unk_8001C9D4.h"

// 0x80225A94
// Makes the light
Struct_80225A94::Struct_80225A94(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x80225ADC
// Frees it
Struct_80225A94::~Struct_80225A94() {
}

// 0x80225B44
// Sets it up from its data: makes its mode part
bool Struct_80225A94::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_8023009C(this, reinterpret_cast<Struct_80230120_Data*>(data));
    return true;
}

// 0x80225B90
// Unloads it
bool Struct_80225A94::fn_vt34() {
    return Struct_80021F3C::fn_vt34();
}

// 0x80225BB0
// Its resources have loaded
void Struct_80225A94::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}

// 0x80225BD0
// Puts its parts on the world's lists, and starts it if the arena is already loaded
void Struct_80225A94::fn_vt28() {
    Struct_80021F3C::fn_vt28();
    if (fn_80225C28()->fn_80232FDC()->fn_80225E2C()->Struct_80023F8C::unk4->unk10) {
        fn_80225C28()->fn_80233850();
    }
}

// 0x80225C28
// Its mode part
Struct_8023009C* Struct_80225A94::fn_80225C28() const {
    return static_cast<Struct_8023009C*>(unk34);
}
