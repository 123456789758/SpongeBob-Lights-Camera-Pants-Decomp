// The Bouncers: The tray object (type 101): it reads how the food bounces on its tray and plays its
// animation. The file name and the names in it are made up.

#include "engine/objects/parts/unk_8002A6E8.h"
#include "game/minigames/krustykrab/thebouncers/unk_801D7978.h"
#include "game/minigames/krustykrab/thebouncers/unk_801D8428.h"
#include "engine/objects/unk_80027A14.h"
#include "engine/world/unk_8006E550.h"
#include "game/minigames/krustykrab/thebouncers/unk_801D8218.h"

// 0x801D7978
Struct_801D7978::Struct_801D7978(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x801D79D8
Struct_801D7978::~Struct_801D7978() {
}

// 0x801D7A50
bool Struct_801D7978::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    Struct_801D7978_Data* d = static_cast<Struct_801D7978_Data*>(data);
    unk70 = d->unk78;
    for (int i = 0; i < 4; i++) {
        unk74[i].unk0 = d->unk7C[i].unk0;
        unk74[i].unk4 = d->unk7C[i].unk4;
        unk74[i].unk8.x = d->unk7C[i].unk8.x;
        unk74[i].unk8.y = d->unk7C[i].unk8.y;
        unk74[i].unk8.z = d->unk7C[i].unk8.z;
        unk74[i].unk14 = d->unk7C[i].unk14;
    }
    unk34 = fn_801D8E64(this, data);
    return true;
}

// 0x801D7B68
void Struct_801D7978::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
    if (unk30 != 0) {
        unk30->unkB0->fn_8001D32C(unk70.fn_80069074());
    }
}
