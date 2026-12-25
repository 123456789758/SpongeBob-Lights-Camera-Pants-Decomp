// Flingin' & Swingin': The tiny part the players' connection object has (it only has to exist). The
// file name and the names in it are made up.
#include "game/minigames/downtown/flinginandswingin/unk_8013B6E4.h"
#include <new>

// 0x8013B6E4
// Takes it off its list
Struct_8013B6E4::~Struct_8013B6E4() {
}

// 0x8013B74C
// Makes the connection object's part
Struct_8002CE84* fn_8013B74C(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_8013B6E4* part = (Struct_8013B6E4*)fn_800959F4(sizeof(Struct_8013B6E4), 0);
    new (part) Struct_8013B6E4(0);
    part->fn_vt10(o);
    return part;
}

// 0x8013B7D0
// Releases it
void Struct_8013B6E4::fn_vt0C() {
    this->~Struct_8013B6E4();
    fn_80095A24(this);
}

// 0x8013B814
void Struct_8013B6E4::fn_vt2C(float dt) {
}

// 0x8013B818
bool Struct_8013B6E4::fn_vt14() {
    return true;
}

// 0x8013B820
void Struct_8013B6E4::fn_vt18() {
}
