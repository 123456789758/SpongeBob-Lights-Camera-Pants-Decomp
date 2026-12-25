// Floor It: The race director's object, which reads its data and is given the director's part. The
// file name and the names in it are made up.

#include "game/minigames/boatingschool/floorit/unk_802101E0.h"
#include "game/minigames/boatingschool/floorit/unk_80210378.h"
#include "engine/objects/unk_80021BB0.h"
#include "game/camera/unk_80200FD0.h"
#include "game/minigames/sandstadium/beatsme/unk_8020DAE8.h"

// 0x802101E0
// Makes a race director's object
Struct_802101E0::Struct_802101E0(const Struct_80026CAC& h) : Struct_80021F3C(h, 0) {
}

// 0x80210228
// Destroys it
Struct_802101E0::~Struct_802101E0() {
}

// 0x80210290
// Gets its script and its race director
bool Struct_802101E0::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80021F3C::fn_vt24(world, data);
    Struct_802103FC_Data* d = static_cast<Struct_802103FC_Data*>(data);
    if (d->unk60 != 0) {
        unk24 = fn_80046EA8(this, d->unk60, d->fn_findChunk(0xA0006));
    }
    unk34 = fn_802103FC(this, d);
    return true;
}

// 0x80210320
// Passes on to the base
bool Struct_802101E0::fn_vt34() {
    return Struct_80021F3C::fn_vt34();
}

// 0x80210340
// Releases it
void Struct_802101E0::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}

// 0x80210360
// Its type
unsigned int Struct_802101E0::fn_vt44() {
    return 0x6D;
}
