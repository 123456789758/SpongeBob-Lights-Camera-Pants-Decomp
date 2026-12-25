// Loot Scootin': The claw: the object (type 0x83) that the claw's mode part (see unk_8028BA9C.cpp)
// runs on. The file name and the names in it are made up.
#include "game/movies/unk_8028AE88.h"
#include "game/minigames/bonus/lootscootin/unk_8028B908.h"
#include "game/minigames/bonus/lootscootin/unk_8028FAF4.h"
#include "game/minigames/bonus/lootscootin/unk_80263950.h"
#include "game/system/unk_800DA9D0.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_801AB774.h"
#include "engine/input/unk_80029550.h"
#include "engine/world/unk_8005C3B0.h"

inline Struct_80007C74::Struct_80007C74() {}

// Vector maths on RenderWare's vectors
static inline Struct_80007C74 operator-(const RwV3d& a, const Struct_80007C74& b)
{
    return Struct_80007C74(a.x - b.x, a.y - b.y, a.z - b.z);
}

// 0x8028B908
Struct_8028B908::Struct_8028B908(const Struct_80026CAC& h) : Struct_80027A14(h, 0)
{
}

// 0x8028B950
Struct_8028B908::~Struct_8028B908()
{
}

// 0x8028B9B8
// Sets it up, with the manager part
bool Struct_8028B908::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_8028FBF0(this, static_cast<Struct_8028FBF0_Data*>(data));
    return true;
}

// 0x8028BA04
bool Struct_8028B908::fn_vt34()
{
    return Struct_80021F3C::fn_vt34();
}

// 0x8028BA24
void Struct_8028B908::fn_vt0C()
{
    Struct_80021F3C::fn_vt0C();
}

// 0x8028BA44
void Struct_8028B908::fn_vt28()
{
    Struct_80021F3C::fn_vt28();
    fn_8028BA7C()->fn_802909E0();
}

// 0x8028BA7C
// Its manager part
Struct_8028FAF4* Struct_8028B908::fn_8028BA7C() const
{
    return static_cast<Struct_8028FAF4*>(unk34);
}
