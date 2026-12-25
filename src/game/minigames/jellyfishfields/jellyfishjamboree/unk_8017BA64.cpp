// Jellyfish Jamboree: The jellyfish manager's object (type 0x55): it gives itself the manager's
// part (unk_8018507C.cpp). The file name and the names in it are made up.
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017BA64.h"
#include "game/menus/unk_80179FA4.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017F308.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8018507C.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_80187194.h"
#include "engine/world/unk_8005C3B0.h"

// 0x8017BA64
Struct_8017BA64::Struct_8017BA64(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x8017BAAC
Struct_8017BA64::~Struct_8017BA64() {
}

// 0x8017BB14
bool Struct_8017BA64::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_8018514C(this, data);
    return true;
}

// 0x8017BB60
bool Struct_8017BA64::fn_vt34() {
    return Struct_80021F3C::fn_vt34();
}

// 0x8017BB80
void Struct_8017BA64::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}

// 0x8017BBA0
// The manager's part
Struct_8018507C* fn_8017BBA0(Struct_80021F3C* o) {
    return static_cast<Struct_8018507C*>(o->unk34);
}

// 0x8017BBA8
unsigned int Struct_8017BA64::fn_vt44() {
    return 0x55;
}
