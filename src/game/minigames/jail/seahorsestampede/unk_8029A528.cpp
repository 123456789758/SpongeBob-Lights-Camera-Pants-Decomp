// Seahorse Stampede: The ball object (type 0x89), which makes its mode part, the game (see
// unk_8029A7D0.cpp). The file name and the names in it are made up.

#include "game/minigames/jail/seahorsestampede/unk_8029A528.h"
#include "game/minigames/jail/seahorsestampede/unk_8029A7D0.h"

#include "engine/world/unk_8005C3B0.h"

inline Struct_80007C74::Struct_80007C74() {}

// Vector maths on RenderWare's vectors
static inline Struct_80007C74 operator-(const RwV3d& a, const Struct_80007C74& b) {
    return Struct_80007C74(a.x - b.x, a.y - b.y, a.z - b.z);
}

static inline Struct_80007C74 operator-(const RwV3d& a, const RwV3d& b) {
    return Struct_80007C74(a.x - b.x, a.y - b.y, a.z - b.z);
}

// 0x8029A528
Struct_8029A528::Struct_8029A528(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x8029A570
Struct_8029A528::~Struct_8029A528() {
}

// 0x8029A5D8
// Sets it up, and makes its game
bool Struct_8029A528::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_8029A838(this, static_cast<Struct_8029A838_Data*>(data));
    return true;
}

// 0x8029A624
bool Struct_8029A528::fn_vt34() {
    return Struct_80021F3C::fn_vt34();
}

// 0x8029A644
void Struct_8029A528::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}

// 0x8029A664
unsigned int Struct_8029A528::fn_vt44() {
    return 0x89;
}
