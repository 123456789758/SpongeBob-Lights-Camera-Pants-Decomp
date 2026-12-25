// Tethered & Weathered: The kite (type 0x3B): it's set up from its data (the names of the walker's
// object, of the bones it's tied to and a number it pairs with the walker's by), makes its part,
// and when it starts finds the rope and the walker, ties the rope's handle to the walker and itself
// to the rope, and puts the camera on itself. The file name and the names in it are made up.
// NON-MATCHING: 1 function
#include "game/minigames/bonus/tetheredandweathered/unk_800F5B18.h"
#include "game/objects/unk_800B768C.h"
#include "game/system/unk_800CB2A0.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800F8B90.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800FCFA0.h"
#include "engine/world/unk_8006E550.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/camera/unk_80023FF8.h"

// 0x800F5B18
Struct_800F5B18::Struct_800F5B18(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x800F5BCC
Struct_800F5B18::~Struct_800F5B18() {
}

// 0x800F5C68
// Sets it up from its data: gives it its part, and takes its names and number
bool Struct_800F5B18::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800F5B18_Data* d = static_cast<Struct_800F5B18_Data*>(data);
    Struct_800B73C8::fn_vt24(world, data);
    unk34 = fn_800F8DBC(this, data);
    unk80 = d->unkC4;
    unk84 = d->unkC8;
    unk88 = d->unkCC;
    unk8C = d->unkD0;
    unk90 = d->unkD4 != 0;
    unk94 = d->unkD8;
    if (unk38 != 0) {
        // (the render part calls it with itself)
        unk38->unk28 = reinterpret_cast<void (*)()>(fn_800FBE2C);
    }
    return true;
}

// 0x800F5D18
bool Struct_800F5B18::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x800F5D38
// Finds the walker it's paired with, puts the rope's handle on the walker's tree, ties itself to
// the rope's handle (when it's meant to be carried), and points the camera at itself
void Struct_800F5B18::fn_vt0C() {
    // NON-MATCHING: first draft
    Struct_800CB2A0* w = static_cast<Struct_800CB2A0*>(unk50);
    unk98 = w->fn_8005E4E0(unk80.fn_80069074());
    for (unsigned int i = 0; i < w->unk18C.unk4; i++) {
        Struct_80021F3C* o = fn_getObjectCopy(w->unk18C.unk0[i]);
        if (o != 0 && o->fn_vt44() == 0x3Au && unk84 == static_cast<Struct_800FCFFC*>(o)->unk84) {
            unk9C = o;
            break;
        }
    }
    Struct_8002CF54* tree = fn_80022E30();
    if (tree != 0) {
        Struct_8009A2A8 name;
        name.fn_8009B4D8("OBJ_Rope%d", unk84);
        Struct_80021F3C* rope = w->fn_8005E4E0(name.fn_80069074());
        if (rope != 0) {
            static_cast<Struct_800B768C*>(rope->unk34)->unk94 = 1;
            Struct_80021F3C* handle = w->fn_vt48("TMP_RopeHandle", 0, unk60[0]->unk2C->unk8, false);
            static_cast<Struct_800B7D34*>(rope)->unk74 = handle;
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
        if (unk90) {
            Struct_80021F3C* sandy = w->fn_8005E4E0("OBJ_SandyKite");
            if (sandy != 0) {
                Struct_80104D88_Matrix m;
                m = fn_gameMatrix(sandy->fn_matrix());
                m.unk0.unk30.x = 0.0f;
                m.unk0.unk30.y = 0.0f;
                m.unk0.unk30.z = 0.0f;
                m.unk0.unkC &= ~0x20000;
                RwFrameTransform(sandy->unk6C, &m.unk0, 0);
                Struct_8002CF54* sandyTree = sandy->fn_80022E30();
                if (sandyTree != 0) {
                    tree->fn_8002D240(sandyTree, unk94.fn_80069074());
                    Struct_800F8B90* part = static_cast<Struct_800F8B90*>(unk34);
                    part->unk580 = sandy;
                    part->unk5B0 = m;
                }
            }
        }
    }
    Struct_8010BFDC* drawer = lbl_804E6A20->fn_first();
    Struct_80023FF8* camera = drawer != 0 ? drawer->fn_8010C1A0() : 0;
    camera->fn_800256D0(this, 1.0f);
    Struct_800B73C8::fn_vt0C();
}
