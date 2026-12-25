// Tethered & Weathered: The tightrope walker's object (type 0x3A). It's set up from its data (the
// names of its rope and of what the rope's handle is attached to, and a number it pairs with the
// other walker by), makes its part, and when it starts finds its rope and the other walker, shows
// the rope, sets it up and puts a handle on it. Its part's movement is in unk_800F6150.cpp. The
// file name and the names in it are made up.
// NON-MATCHING: 1 function
#include "game/minigames/bonus/tetheredandweathered/unk_800FCFA0.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800F6150.h"
#include "game/objects/unk_800B768C.h"
#include "game/system/unk_800CB2A0.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800F5B18.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/objects/parts/unk_80042014.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/world/unk_8006E550.h"
#include <math.h>
#include <new>

extern "C" {
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrix* m, int combine);
}

// 0x800FCFA0
// Moves *value towards target by at most step (true once it's there)
bool fn_800FCFA0(float* value, float target, float step) {
    float delta = fn_clamp(target - *value, -step, step);
    if (fabsf(delta) < step) {
        *value = target;
        return true;
    }
    *value += delta;
    return false;
}

static Struct_80021F3C* fn_800FD44C(const Struct_800FCFFC* o);

// 0x800FCFFC
Struct_800FCFFC::Struct_800FCFFC(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x800FD098
// Lets the rope's model be hidden again
Struct_800FCFFC::~Struct_800FCFFC() {
    Struct_80021F3C* rope = fn_800FD44C(this);
    if (rope != 0) {
        rope->unk38->fn_80023FD4(false);
    }
}

// 0x800FD148
// Sets it up from its data: gives it its part, and takes its names and number
bool Struct_800FCFFC::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800FD148_Data* d = static_cast<Struct_800FD148_Data*>(data);
    Struct_800B73C8::fn_vt24(world, data);
    unk34 = fn_800F61D4(this, d);
    unk80 = d->unkC4;
    unk84 = d->unkC8;
    unk88 = d->unkCC;
    unk8C = d->unkD0;
    return true;
}

// 0x800FD1C0
bool Struct_800FCFFC::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x800FD1E0
// Finds the rope and the other walker, shows the rope, sets it up, puts a handle on it, and
// points the camera at the walker
void Struct_800FCFFC::fn_vt0C() {
    // NON-MATCHING: first draft
    Struct_800CB2A0* w = static_cast<Struct_800CB2A0*>(unk50);
    unk90 = w->fn_8005E4E0(unk80.fn_80069074());
    for (unsigned int i = 0; i < w->unk18C.unk4; i++) {
        Struct_80021F3C* o = fn_getObjectCopy(w->unk18C.unk0[i]);
        if (o != 0 && o->fn_vt44() == 0x3Bu && unk84 == static_cast<Struct_800F5B18*>(o)->unk84) {
            unk94 = o;
            break;
        }
    }
    Struct_80021F3C* rope = fn_800FD44C(this);
    Struct_8002CF54* tree = fn_80022E30();
    if (rope != 0 && tree != 0) {
        rope->unk38->fn_80023FD4(true);
        Struct_800B768C* ropePart = static_cast<Struct_800B768C*>(rope->unk34);
        ropePart->fn_800B79C0(1, 1, 0, 0.1f);
        ropePart->unk94 = 1;
        Struct_80021F3C* handle = w->fn_vt48("TMP_RopeHandle", 0, unk60[0]->unk2C->unk8, false);
        static_cast<Struct_800B7D34*>(rope)->unk70 = handle;
        if (handle != 0) {
            Struct_80104D88_Matrix m;
            m.fn_identity();
            m.unk0.unkC &= ~0x20000;
            RwFrameTransform(handle->unk6C, &m.unk0, 0);
            Struct_8002CF54* handleTree = handle->fn_80022E30();
            if (handleTree != 0) {
                tree->fn_8002D240(handleTree, unk88.fn_80069074());
            }
        }
    }
    Struct_8010BFDC* drawer = lbl_804E6A20->fn_first();
    Struct_80023FF8* camera = drawer != 0 ? drawer->fn_8010C1A0() : 0;
    camera->fn_800256D0(this, 1.0f);
    Struct_800B73C8::fn_vt0C();
}

// 0x800FD44C
// The rope object the walker hangs from: the one named after its number
static Struct_80021F3C* fn_800FD44C(const Struct_800FCFFC* o) {
    Struct_8009A2A8 name;
    name.fn_8009B4D8("OBJ_Rope%d", o->unk84);
    Struct_80021F3C* rope = lbl_804E67C8->fn_8005E4E0(name.fn_80069074());
    return rope;
}
