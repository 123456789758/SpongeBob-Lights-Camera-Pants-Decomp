// Jellyfish Swish: The player object (type 0x7C). The file name and the names in it are made up.
#include "game/minigames/jellyfishfields/jellyfishswish/unk_802489C0.h"
#include "game/minigames/jellyfishfields/jellyfishswish/unk_8024A39C.h"

// 0x802489C0
Struct_802489C0::Struct_802489C0(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x80248A08
Struct_802489C0::~Struct_802489C0() {
}

// Sets up the player, makes its part and has its model draw the net's beam
// 0x80248A70
bool Struct_802489C0::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_8024A420(this, static_cast<Struct_8024A420_Data*>(static_cast<void*>(data)));
    if (unk38 != 0) {
        unk38->unk28 = (void (*)())fn_8024A828;
    }
    return true;
}

// Its type
// 0x80248AD4
unsigned int Struct_802489C0::fn_vt44() {
    return 0x7C;
}
