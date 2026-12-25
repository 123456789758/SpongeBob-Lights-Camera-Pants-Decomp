// The file name is made up (the original's isn't known).
// A player object type (type 1) that plays an animation of its own: it gets its mode part and the
// animation's name from its data, plays it when it's loaded and stops it when it's unloaded. The
// names are made up.
#include "game/players/unk_800B71D4.h"
#include "game/players/unk_800BCC78.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/animation/unk_8001C9D4.h"

// 0x800B71D4
// The second object type: made as an object of type 2 too (flag 0x800)
Struct_800B71D4::Struct_800B71D4(const Struct_80026CAC& h) : Struct_80027A14(h, 0x800) {
}

// 0x800B721C
Struct_800B71D4::~Struct_800B71D4() {
}

// 0x800B7284
// Sets it up from its data: its mode part, and the animation it plays
bool Struct_800B71D4::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_800BCD0C(this, data);
    unk70 = static_cast<Struct_800B71D4_Data*>(data)->unk78;
    return true;
}

// 0x800B72D8
// Stops its animation, then unloads it
bool Struct_800B71D4::fn_vt34() {
    if (unk30 != 0) {
        Struct_8001CAB8* a = unk30->unkB0;
        if (a != 0) {
            a->fn_8001D09C(0.0f);
            a->fn_8001CC84();
        }
    }
    return Struct_80021F3C::fn_vt34();
}

// 0x800B733C
// Unloads it: its animation is played from the start
void Struct_800B71D4::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
    fn_800B7370();
}

// 0x800B7370
// Plays its animation from the start
void Struct_800B71D4::fn_800B7370() {
    if (unk30 != 0) {
        Struct_8001CAB8* a = unk30->unkB0;
        if (a != 0) {
            a->fn_8001D32C(unk70);
        }
    }
}

// 0x800B73B0
unsigned int Struct_800B71D4::fn_vt44() {
    return 0x23;
}
