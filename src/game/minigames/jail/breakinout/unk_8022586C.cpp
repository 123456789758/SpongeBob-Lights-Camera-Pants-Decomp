// Breakin' Out: The inmates: an object (type 0x74) that keeps a mode part made from its data (see
// unk_8022A220.cpp) and plays the animation its data names. The file name and the names in it are
// made up.
#include "game/minigames/jail/breakinout/unk_8022586C.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "game/minigames/jail/breakinout/unk_802267DC.h"
#include "game/minigames/jail/breakinout/unk_8022A220.h"

// 0x8022586C
// Makes the object
Struct_8022586C::Struct_8022586C(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x802258CC
// Frees it
Struct_8022586C::~Struct_8022586C() {
}

// 0x80225944
// Sets it up from its data: keeps the animation's name and makes its mode part
bool Struct_8022586C::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk70 = static_cast<Struct_8022586C_Data*>(data)->unk78;
    unk34 = fn_8022A58C(this, reinterpret_cast<Struct_8022A58C_Data*>(data));
    return true;
}

// 0x8022599C
// Rewinds its animation before it's unloaded
bool Struct_8022586C::fn_vt34() {
    if (unk30 != 0) {
        Struct_8001CAB8* anim = unk30->unkB0;
        if (anim != 0) {
            anim->fn_8001D09C(0.0f);
            anim->fn_8001CC84();
        }
    }
    return Struct_80021F3C::fn_vt34();
}

// 0x80225A00
// Plays its animation once it's loaded
void Struct_8022586C::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
    fn_80225A34();
}

// 0x80225A34
// Plays its animation
void Struct_8022586C::fn_80225A34() {
    if (unk30 != 0) {
        Struct_8001CAB8* anim = unk30->unkB0;
        if (anim != 0) {
            anim->fn_8001D32C(unk70.unk0);
        }
    }
}

// 0x80225A74
// Its mode part
Struct_8022A220* Struct_8022586C::fn_80225A74() {
    return static_cast<Struct_8022A220*>(unk34);
}
