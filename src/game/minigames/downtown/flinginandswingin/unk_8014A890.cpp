// Flingin' & Swingin': An anchor (type 0x42), which the players swing from: it puts itself on the
// list of anchors its data names (unk_80138D50.cpp), and plays its animation. Its part is in
// unk_8013A62C.cpp. The file name and the names in it are made up.
#include "game/minigames/downtown/flinginandswingin/unk_8014A890.h"
#include "game/minigames/downtown/flinginandswingin/unk_80138D50.h"
#include "game/minigames/downtown/flinginandswingin/unk_8013A62C.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/world/unk_8005C3B0.h"

// 0x8014A890
// An anchor
Struct_8014A890::Struct_8014A890(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x8014A928
Struct_8014A890::~Struct_8014A890() {
}

// 0x8014A9B8
// Sets it up in world from data, and gives it its part
bool Struct_8014A890::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    const Struct_8014A890_Data* d = static_cast<const Struct_8014A890_Data*>(data);
    unk70 = d->unk78;
    unk74 = d->unk7C > 0;
    unk78 = d->unk80;
    unk7C = d->unk84;
    unk34 = fn_8013ACB0(this, data);
    return true;
}

// 0x8014AA3C
// Finds its list of anchors and puts itself on it, and starts its animation
void Struct_8014A890::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
    Struct_80021F3C* o = unk50->fn_8005E4E0(unk70.fn_80069074());
    unk80 = o;
    static_cast<Struct_80138D74*>(o)->fn_80138EB8(Struct_80026CAC(this));
    if (unk30 != 0) {
        unk30->unkB0->fn_8001D32C(unk7C.fn_80069074());
    }
}
