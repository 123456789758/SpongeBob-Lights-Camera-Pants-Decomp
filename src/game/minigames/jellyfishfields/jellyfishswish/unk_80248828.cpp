// Jellyfish Swish: The jellyfish manager: the object of type 0x7D, which makes the manager's part
// (see unk_80248AE4.cpp). The file name and the names in it are made up.

#include "game/minigames/jellyfishfields/jellyfishswish/unk_80248828.h"
#include "game/minigames/jellyfishfields/jellyfishswish/unk_80248AE4.h"
#include "game/minigames/jellyfishfields/jellyfishswish/unk_8024A39C.h"

// 0x80248828
Struct_80248828::Struct_80248828(const Struct_80026CAC& h) : Struct_80021F3C(h, 0) {
}

// 0x80248870
Struct_80248828::~Struct_80248828() {
}

// Sets up the manager: its script part and its mode part
// 0x802488D8
bool Struct_80248828::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80021F3C::fn_vt24(world, data);
    Struct_80248B68_Data* d = static_cast<Struct_80248B68_Data*>(data);
    if (d->unk60 != 0) {
        unk24 = fn_80046EA8(this, static_cast<Struct_80024768*>(d->unk60),
                            d->fn_findChunk(0xA0006));
    }
    unk34 = fn_80248B68(this, d);
    return true;
}

// 0x80248968
bool Struct_80248828::fn_vt34() {
    return Struct_80021F3C::fn_vt34();
}

// 0x80248988
void Struct_80248828::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}

// Its type
// 0x802489A8
unsigned int Struct_80248828::fn_vt44() {
    return 0x7D;
}
