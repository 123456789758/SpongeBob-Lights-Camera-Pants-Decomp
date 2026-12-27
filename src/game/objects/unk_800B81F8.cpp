// The file name is made up (the original's isn't known).
// The rest of the rope between two objects (it hangs its mesh on the rope, and lets go of it),
// and an object that has a rope part hanging from another object (it has the names of the mesh
// and of the objects, and the part made from its data). The names are made up.
#include "game/objects/unk_800B81F8.h"
#include "game/objects/unk_800B768C.h"
#include "game/objects/unk_800C2C64.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/util/unk_8009C08C.h"
#include <new>

// The stick the climber's given when no pad moves it (unk_8009D394.cpp)

// 0x800B81F8
// Made as an object with a rope part, with no names yet
Struct_800B81F8::Struct_800B81F8(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
    unk70 = "";
    unk74 = "";
    unk78 = "";
    unk7C = "";
    unk80 = -1;
    unk84 = false;
    unk88 = lbl_804E68F0.unk0;
    unk8C = lbl_804E68F0.unk4;
}

// 0x800B8304
Struct_800B81F8::~Struct_800B81F8() {
}

// 0x800B83A0
// Sets it up from its data: the names, and the rope part
bool Struct_800B81F8::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B81F8_Data* d = static_cast<Struct_800B81F8_Data*>(data);
    Struct_80027A14::fn_vt24(world, data);
    if (unk38 != 0) {
        unk38->unk28 = (void (*)())&fn_800C3D80;
    }
    unk70 = d->unk78;
    unk74 = d->unk80;
    unk78 = d->unk84;
    unk7C = d->unk88;
    unk80 = d->unk7C;
    unk34 = fn_800C2D28(this, reinterpret_cast<Struct_800C2D28_Data*>(data));
    return true;
}

// 0x800B843C
// Stops its animation, then unloads it
bool Struct_800B81F8::fn_vt34() {
    if (unk30 != 0) {
        Struct_8001CAB8* a = unk30->unkB0;
        if (a != 0) {
            a->fn_8001D09C(0.0f);
            a->fn_8001CC84();
        }
    }
    return Struct_80021F3C::fn_vt34();
}

// 0x800B84A0
// Loads it, and plays the animation it was given
void Struct_800B81F8::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
    fn_800B84D4();
}

// 0x800B84D4
// Plays the animation it was given the name of
void Struct_800B81F8::fn_800B84D4() {
    if (unk30 != 0) {
        Struct_8001CAB8* a = unk30->unkB0;
        if (a != 0) {
            a->fn_8001D32C(unk70.fn_80069074());
        }
    }
}

// 0x800B8514
unsigned int Struct_800B81F8::fn_vt44() {
    return 0x26;
}
