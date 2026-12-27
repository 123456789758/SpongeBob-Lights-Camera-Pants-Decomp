// Inflatable Pants: The part that gives an object's skins a second set of animation data and blends
// toward it, and the player part's list of animations. The file name and the names in it are made
// up.

#include "engine/objects/parts/unk_80042014.h"
#include "game/minigames/boatingschool/pedalofhonor/unk_801D2C88.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801D7720.h"
#include "engine/objects/unk_803508D0.h"

struct RpGeometry;

extern "C" {
void* RpDMorphGeometryGetNumDMorphTargets(RpGeometry* geometry);
float* RpDMorphAtomicGetDMorphValues(RpAtomic* atomic);
void RpDMorphAtomicSetAnimation(RpAtomic* atomic, void* h);
}

// 0x801D7720
Struct_801D7720::Struct_801D7720() {
    unk4 = 0;
    unk8 = 0;
    unkC = 0.0f;
}

// Gives a skin the data and counts it
// 0x801D7744
static RpAtomic* fn_801D7744(RpAtomic* atomic, void* data) {
    Struct_801D7720* self = static_cast<Struct_801D7720*>(data);
    if (self != 0 && RpDMorphGeometryGetNumDMorphTargets(atomic->geometry) != 0) {
        RpDMorphAtomicSetAnimation(atomic, self->unk4);
        self->unk8++;
    }
    return atomic;
}

// Sets a skin's blend amount
// 0x801D77A8
static RpAtomic* fn_801D77A8(RpAtomic* atomic, void* data) {
    Struct_801D7720* self = static_cast<Struct_801D7720*>(data);
    if (self != 0 && RpDMorphGeometryGetNumDMorphTargets(atomic->geometry) != 0) {
        float* p = RpDMorphAtomicGetDMorphValues(atomic);
        if (p != 0) {
            *p = self->unkC;
        }
    }
    return atomic;
}

// 0x801D780C
void Struct_801D7720::fn_801D780C(float t, Struct_80021F3C* o, Struct_801D780C_Anim* anim) {
    if (o->unk38 != 0) {
        RpClump* clump = o->unk38->fn_vt58();
        if (clump != 0) {
            if (anim != 0) {
                void* h = anim->unk0 != 0 ? anim->unk0->unk28 : 0;
                if (h != 0 && unk4 != h) {
                    fn_801D78F4(clump, h);
                }
                unkC = t;
                RpClumpForAllAtomics(clump, fn_801D77A8, this);
            } else if (unk4 != 0) {
                fn_801D78F4(clump, 0);
            }
        }
    }
}

// 0x801D78F4
void Struct_801D7720::fn_801D78F4(RpClump* clump, void* h) {
    unk4 = h;
    unk8 = 0;
    RpClumpForAllAtomics(clump, fn_801D7744, this);
    if (h == 0) {
        unkC = 0.0f;
        RpClumpForAllAtomics(clump, fn_801D77A8, this);
    }
}
