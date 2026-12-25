// Charge!: The object of type 0x37, which holds the lightning (its part is in unk_800F5004.cpp): it
// keeps the name of the animation the lightning's blender plays and starts it when it starts. The
// file name and the names in it are made up.
#include "game/minigames/chumbucket/charge/unk_800F5918.h"
#include "game/minigames/chumbucket/charge/unk_800F5004.h"
#include "game/objects/unk_800B768C.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800F8B90.h"
#include "engine/animation/unk_8001C9D4.h"
#include <string.h>

// 0x800F5918
Struct_800F5918::Struct_800F5918(const Struct_80026CAC& h, int type) : Struct_8002780C(h, type) {
}

// 0x800F595C
Struct_800F5918::~Struct_800F5918() {
}

// 0x800F59C4
// Sets it up from its data: takes the name of the animation, and gives it the lightning's part
bool Struct_800F5918::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800F5094_Data* d = static_cast<Struct_800F5094_Data*>(data);
    Struct_8002780C::fn_vt24(world, data);
    memcpy(&unk70, &d->unk6C, 4);
    unk34 = fn_800F5094(this, d);
    if (unk38 != 0) {
        // (the render part calls it with itself)
        unk38->unk28 = reinterpret_cast<void (*)()>(fn_800F5558);
    }
    return true;
}

// 0x800F5A38
// Stops the blender (it plays nothing) before it unloads
bool Struct_800F5918::fn_vt34() {
    if (unk30 != 0) {
        Struct_8001CAB8* blender = unk30->unkB0;
        blender->fn_8001D09C(0.0f);
        blender->fn_8001CC84();
    }
    return Struct_80021F3C::fn_vt34();
}

// 0x800F5A94
// Starts the animation when it's loaded
void Struct_800F5918::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
    fn_800F5AC8();
}

// 0x800F5AC8
// Starts the animation it keeps the name of
void Struct_800F5918::fn_800F5AC8() {
    if (unk30 != 0) {
        unk30->unkB0->fn_8001D32C(unk70);
    }
}
