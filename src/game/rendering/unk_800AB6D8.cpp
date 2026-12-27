// The file name is made up (the original's isn't known).
// The rest of the lights (clearing the lights an atomic is lit by, whether it's lit by a point
// light, what kind of lighting a set of lights makes) and the animated materials: a manager that
// keeps one entry for each material the world's atomics use that has animations, found by the
// material's address or its texture's name, shared between the atomics, played by the atomics'
// clump (starting, stopping, setting the time and speed by the materials' names) and stepped on each
// frame. The names are made up.
#include "game/rendering/unk_800AB6D8.h"
#include "game/rendering/unk_800AD704.h"
#include "game/rendering/unk_800AF0F4.h"
#include "engine/animation/unk_8001BDBC.h"
#include "engine/files/unk_80097604.h"
#include "engine/rendering/unk_803128D8.h"
#include "engine/rendering/unk_80355C78.h"
#include "engine/rendering/unk_803538F8.h"
#include "engine/objects/unk_803508D0.h"
#include <string.h>

// RenderWare (only the parts used)
struct RwTexture;
struct RpMesh {
    /* 0x00 */ int unk0[2];
    /* 0x08 */ RpMaterial* unk8;
};
struct RpMeshHeader;
struct RwMatrixTag;

// What a material's animations are kept in: the two matrices they move, and the interpolators
struct RpUVAnimMaterialExtension {
    /* 0x00 */ RwMatrixTag* unk0[2];
    /* 0x08 */ RtAnimInterpolator* unk8[8];
};

// The atomics of a clump that have animated materials
struct Struct_800ABE3C_Atomics {
    /* 0x00 */ RpAtomic* unk0[32];
    /* 0x80 */ unsigned int unk80;

    Struct_800ABE3C_Atomics() : unk80(0) {}
    // Where atomic is (-1 if it isn't in it)
    unsigned int fn_find(RpAtomic* atomic) const {
        if (unk80 == 0) {
            return -1;
        }
        unsigned int i = unk80 - 1;
        do {
            if (unk0[i] == atomic) {
                return i;
            }
        } while (i-- != 0);
        return -1;
    }
};

extern "C" {
RpClump* RpClumpForAllAtomics(RpClump* clump, RpAtomic* (*callback)(RpAtomic* atomic, void* data),
                              void* data);
RpGeometry* RpGeometryForAllMeshes(RpGeometry* geometry,
                                   RpMesh* (*callback)(RpMesh* mesh, RpMeshHeader* header, void* data),
                                   void* data);
int RpMatFXMaterialGetEffects(const RpMaterial* material);
float RpMatFXMaterialGetEnvMapCoefficient(const RpMaterial* material);
RpMaterial* RpMatFXMaterialSetEnvMapCoefficient(RpMaterial* material, float coefficient);
RpMaterial* RpMaterialClone(RpMaterial* material);
bool RpMaterialDestroy(RpMaterial* material);
// The animations of a material: its animation of the matrix i, whether it has any, and updating
RtAnimInterpolator* RpMaterialUVAnimGetInterpolator(RpMaterial* material, int i);
int RpMaterialUVAnimExists(RpMaterial* material);
void RpMaterialUVAnimApplyUpdate(RpMaterial* material);
RtAnimInterpolatorInfo* fn_8037C88C(int type);
RwMatrixTag* RwMatrixCreate();
void RwMatrixDestroy(RwMatrixTag* m);
}

// The matfx data of a material (RenderWare's matfx plugin)
extern int lbl_804E71A4;

// Where in an atomic and a material the game keeps its data (RenderWare's plugin offsets; set when
// the plugins are registered)
int lbl_804E6940;
int lbl_804E6944;
int lbl_804E6948;
int lbl_804E694C;

// The flags of a material's data: whether it's animated on its own, whether its animations loop,
// whether they play, and (two bits) what kind they are
enum {
    lbl_matLoop = 0x40000000,
    lbl_matPlaying = 0x20000000
};
inline unsigned int& fn_materialFlags(RpMaterial* material) {
    return *(unsigned int*)((char*)material + lbl_804E6948);
}

static RpAtomic* fn_800AC700(RpAtomic* atomic, void* data);

// Gives the interpolators of a material's animations their animation info
static void fn_800ABD6C(RpMaterial* material);

RpMesh* fn_800AC750(RpMesh* mesh, RpMeshHeader* header, void* data);

// 0x800AB6D8
Struct_800ABC78::Struct_800ABC78() : unk14(0x200), unk20(0x80) {
    unk0 = 1;
    unk4 = 0;
    unk8 = 0;
}

// 0x800AB74C
Struct_800ABC78::~Struct_800ABC78() {
    fn_800AB7CC();
}

// 0x800AB7CC
void Struct_800ABC78::fn_800AB7CC() {
    while (unkC.unk0 != &unkC) {
        Struct_800ABC78_Entry* entry = unkC.fn_pop();
        if (entry->unkC == 0) {
            RpMaterialDestroy(entry->unk8);
        }
        entry->~Struct_800ABC78_Entry();
        fn_80095A24(entry);
    }
    unk14.fn_800AD3FC();
    unk20.fn_800AD670();
    unk4 = 0;
    unk8 = 0;
}

// 0x800AB8AC
void Struct_800ABC78::fn_800AB8AC(RpClump* clump) {
    RpClumpForAllAtomics(clump, fn_800AC700, this);
}

// 0x800AB8E0
// Makes the matrices a material's animations move when it has animations that move them (and
// lets go of those they don't)
static RwMatrixTag** fn_800AB8E0(RwMatrixTag** matrices) {
    RpUVAnimMaterialExtension* anim = (RpUVAnimMaterialExtension*)matrices;
    for (unsigned int id = 0; id < 2; id++) {
        unsigned int i = 0;
        unsigned int k = 0;
        int used = 0;
        while (i < 8) {
            RtAnimInterpolator* interp = anim->unk8[i];
            if (interp != 0) {
                if (id == ((unsigned int*)interp->pCurrentAnim->customData)[8 + k]) {
                    used = 1;
                    break;
                }
                k++;
                if (k < (unsigned int)interp->numNodes) {
                    continue;
                }
                k = 0;
                i++;
            } else {
                i++;
            }
        }
        if (used && anim->unk0[id] == 0) {
            anim->unk0[id] = RwMatrixCreate();
            if (anim->unk0[id] == 0) {
                return 0;
            }
        } else if (!used && anim->unk0[id] != 0) {
            RwMatrixDestroy(anim->unk0[id]);
            anim->unk0[id] = 0;
        }
    }
    return matrices;
}

// 0x800AB9FC
Struct_800ABC78_Entry* Struct_800ABC78::fn_800AB9FC(RpAtomic* atomic, Struct_800ABC78_Entry* entry) {
    RpGeometry* geometry = atomic->geometry;
    Struct_800AF0F4* data = fn_atomicData(atomic);
    if (geometry->matList.numMaterials == 0) {
        return 0;
    }
    RpMaterial* material = *geometry->matList.materials;
    fn_800AE4F8(material);
    unsigned int& flags = fn_materialFlags(material);
    Struct_800ABC78_Entry* found = 0;
    if (flags >> 31) {
        data->unk10 |= 0x400;
        if (unk14.fn_800AD234((unsigned int*)&material) != 0) {
            // Another atomic uses the material: this one gets a copy of it
            RpMaterial* copy = RpMaterialClone(material);
            if (RpMaterialUVAnimExists(material) != 0) {
                for (int i = 0; i < 8; i++) {
                    RtAnimInterpolator* from = RpMaterialUVAnimGetInterpolator(material, i);
                    RtAnimInterpolator* to = RpMaterialUVAnimGetInterpolator(copy, i);
                    if (from != 0 && to != 0) {
                        fn_8037CF68(to, from->pCurrentAnim);
                    }
                }
                fn_800AB8E0((RwMatrixTag**)((char*)copy + lbl_804E71A4));
                fn_800ABD6C(copy);
            }
            material = copy;
        } else {
            material->refCount++;
        }
    } else if (entry != 0) {
        found = entry;
    } else {
        Struct_800ABC78_Entry** e = unk14.fn_800AD234((unsigned int*)&material);
        if (e != 0 && *e != 0) {
            found = *e;
        } else {
            if (RpMaterialUVAnimExists(material) != 0) {
                fn_800ABD6C(material);
            }
            found = fn_800AC7C4(material);
        }
    }
    if (found == 0) {
        if (RpMatFXMaterialGetEffects(material) == 2) {
            RpMatFXMaterialSetEnvMapCoefficient(material, 0.8f * RpMatFXMaterialGetEnvMapCoefficient(material));
        }
        found = fn_800AC978(material);
    }
    found->unkC++;
    if (!(flags >> 31)) {
        found->unk8->refCount++;
        *geometry->matList.materials = found->unk8;
        RpGeometryForAllMeshes(geometry, fn_800AC750, found->unk8);
    }
    RpMaterialDestroy(material);
    data->unk0 = found;
    data->unk4 = this;
    return found;
}

// 0x800ABC20
void Struct_800ABC78::fn_800ABC20(RpAtomic* atomic) {
    Struct_800AF0F4* data = fn_atomicData(atomic);
    Struct_800ABC78_Entry* entry = data->unk0;
    entry->unkC--;
    if (entry->unkC == 0) {
        fn_800ACC6C(entry);
    }
    data->unk0 = 0;
    data->unk4 = 0;
}

// 0x800ABC78
void Struct_800ABC78::fn_800ABC78(float dt) {
    if (dt == -1.0f) {
        dt = lbl_804E678C;
    }
    for (unsigned int i = 0; i < unk2C.unk4; i++) {
        RpMaterial* material = unk2C.unk0[i]->unk8;
        if ((fn_materialFlags(material) >> 29) & 1) {
            for (unsigned int j = 0; j < 8; j++) {
                RtAnimInterpolator* interp = RpMaterialUVAnimGetInterpolator(material, j);
                if (interp != 0) {
                    float step = dt * unk2C.unk0[i]->unk14;
                    if (step >= 0.0f) {
                        RtAnimInterpolatorAddAnimTime(interp, step);
                    } else {
                        RtAnimInterpolatorSubAnimTime(interp, -step);
                    }
                }
            }
            RpMaterialUVAnimApplyUpdate(material);
        }
    }
}

// 0x800ABD6C
static void fn_800ABD6C(RpMaterial* material) {
    if (RpMaterialUVAnimExists(material) != 0) {
        switch ((fn_materialFlags(material) >> 24) & 3) {
        case 1:
            break;
        case 2:
            RtAnimAnimation* anim;
            for (int i = 0; i < 8; i++) {
                RtAnimInterpolator* interp = RpMaterialUVAnimGetInterpolator(material, i);
                if (interp != 0) {
                    anim = interp->pCurrentAnim;
                    anim->interpInfo = fn_8037C88C(0xCAFE71);
                    interp->keyFrameApplyCB = anim->interpInfo->keyFrameApplyCB;
                    interp->keyFrameBlendCB = anim->interpInfo->keyFrameBlendCB;
                    interp->keyFrameInterpolateCB = anim->interpInfo->keyFrameInterpolateCB;
                    interp->keyFrameAddCB = anim->interpInfo->keyFrameAddCB;
                }
            }
            break;
        }
    }
}

// 0x800ABE3C
// Collects an atomic if its material has animations that play (into data)
static RpAtomic* fn_800ABE3C(RpAtomic* atomic, void* data) {
    Struct_800ABE3C_Atomics* list = (Struct_800ABE3C_Atomics*)data;
    RpMaterial* material = fn_atomicData(atomic)->unk0->unk8;
    if (fn_materialFlags(material) >> 31 != 0 && RpMaterialUVAnimExists(material)) {
        if (list->unk80 < 32 && list->fn_find(atomic) == -1) {
            list->unk0[list->unk80++] = atomic;
        }
    }
    return atomic;
}

// 0x800ABF08
void fn_800ABF08(void* clump, const char* name) {
    Struct_800ABE3C_Atomics list;
    RpClumpForAllAtomics((RpClump*)clump, fn_800ABE3C, &list);
    for (unsigned int i = 0; i < list.unk80; i++) {
        RpMaterial* material = fn_atomicData(list.unk0[i])->unk0->unk8;
        if (name == 0 || strcmp(fn_800AE4F8(material), name) == 0) {
            fn_materialFlags(material) &= ~lbl_matPlaying;
        }
    }
}

// 0x800ABFC4
void fn_800ABFC4(void* clump, const char* name) {
    Struct_800ABE3C_Atomics list;
    RpClumpForAllAtomics((RpClump*)clump, fn_800ABE3C, &list);
    for (unsigned int i = 0; i < list.unk80; i++) {
        RpMaterial* material = fn_atomicData(list.unk0[i])->unk0->unk8;
        if (name == 0 || strcmp(fn_800AE4F8(material), name) == 0) {
            fn_materialFlags(material) = (fn_materialFlags(material) & ~lbl_matPlaying) | lbl_matPlaying;
        }
    }
}

// 0x800AC084
void fn_800AC084(void* clump, const char* name, bool loop) {
    Struct_800ABE3C_Atomics list;
    RpClumpForAllAtomics((RpClump*)clump, fn_800ABE3C, &list);
    for (unsigned int i = 0; i < list.unk80; i++) {
        RpMaterial* material = fn_atomicData(list.unk0[i])->unk0->unk8;
        if (name == 0 || strcmp(fn_800AE4F8(material), name) == 0) {
            unsigned int& flags = fn_materialFlags(material);
            flags = (flags & ~lbl_matPlaying) | lbl_matPlaying;
            flags = (flags & ~lbl_matLoop) | ((loop ? 1 : 0) << 30);
            for (unsigned int j = 0; j < 8; j++) {
                RtAnimInterpolator* interp = RpMaterialUVAnimGetInterpolator(material, j);
                if (interp != 0) {
                    fn_8037CF68(interp, interp->pCurrentAnim);
                }
            }
        }
    }
}

// 0x800AC174
void fn_800AC174(void* clump, const char* name) {
    Struct_800ABE3C_Atomics list;
    RpClumpForAllAtomics((RpClump*)clump, fn_800ABE3C, &list);
    for (unsigned int i = 0; i < list.unk80; i++) {
        RpMaterial* material = fn_atomicData(list.unk0[i])->unk0->unk8;
        if (name == 0 || strcmp(fn_800AE4F8(material), name) == 0) {
            fn_materialFlags(material) &= ~lbl_matPlaying;
            for (unsigned int j = 0; j < 8; j++) {
                RtAnimInterpolator* interp = RpMaterialUVAnimGetInterpolator(material, j);
                if (interp != 0) {
                    fn_8037CF68(interp, interp->pCurrentAnim);
                }
            }
        }
    }
}

// 0x800AC244
void fn_800AC244(void* clump, const char* name, float time) {
    Struct_800ABE3C_Atomics list;
    RpClumpForAllAtomics((RpClump*)clump, fn_800ABE3C, &list);
    for (unsigned int i = 0; i < list.unk80; i++) {
        RpMaterial* material = fn_atomicData(list.unk0[i])->unk0->unk8;
        const char* materialName = fn_800AE4F8(material);
        if (name == 0 || strcmp(materialName, name) == 0) {
            for (unsigned int j = 0; j < 8; j++) {
                RtAnimInterpolator* interp = RpMaterialUVAnimGetInterpolator(material, j);
                if (interp != 0) {
                    RtAnimInterpolatorSetCurrentTime(interp, time);
                }
            }
            RpMaterialUVAnimApplyUpdate(material);
        }
    }
}

// 0x800AC318
float fn_800AC318(void* clump, const char* name) {
    Struct_800ABE3C_Atomics list;
    RpClumpForAllAtomics((RpClump*)clump, fn_800ABE3C, &list);
    for (unsigned int i = 0; i < list.unk80; i++) {
        RpMaterial* material = fn_atomicData(list.unk0[i])->unk0->unk8;
        const char* materialName = fn_800AE4F8(material);
        if (name == 0 || strcmp(materialName, name) == 0) {
            RtAnimInterpolator* interp = RpMaterialUVAnimGetInterpolator(material, 0);
            if (interp != 0) {
                return interp->currentTime;
            }
        }
    }
    return -1.0f;
}

// 0x800AC3E4
float fn_800AC3E4(void* clump, const char* name) {
    Struct_800ABE3C_Atomics list;
    RpClumpForAllAtomics((RpClump*)clump, fn_800ABE3C, &list);
    for (unsigned int i = 0; i < list.unk80; i++) {
        RpMaterial* material = fn_atomicData(list.unk0[i])->unk0->unk8;
        if (name == 0 || strcmp(fn_800AE4F8(material), name) == 0) {
            RtAnimInterpolator* interp = RpMaterialUVAnimGetInterpolator(material, 0);
            if (interp != 0 && interp->pCurrentAnim != 0) {
                return interp->pCurrentAnim->duration;
            }
        }
    }
    return 0.0f;
}

// 0x800AC4BC
void fn_800AC4BC(float speed, void* clump, const char* name) {
    Struct_800ABE3C_Atomics list;
    RpClumpForAllAtomics((RpClump*)clump, fn_800ABE3C, &list);
    for (unsigned int i = 0; i < list.unk80; i++) {
        Struct_800AF0F4* data = fn_atomicData(list.unk0[i]);
        RpMaterial* material = data->unk0->unk8;
        if (name == 0 || strcmp(fn_800AE4F8(material), name) == 0) {
            data->unk0->unk14 = speed;
        }
    }
}

// 0x800AC560
void Struct_800ABC78::fn_800AC560(const char* name, float speed) {
    if (name == 0 || *name == 0) {
        return;
    }
    for (unsigned int i = 0; i < unk2C.unk4; i++) {
        if (strcmp(fn_800AE4F8(unk2C.unk0[i]->unk8), name) == 0) {
            unk2C.unk0[i]->unk14 = speed;
        }
    }
}

// 0x800AC610
void Struct_800ABC78::fn_800AC610(const char* name, float time) {
    Struct_800ABC78_Entry* entry = fn_800AC894(name);
    if (entry != 0) {
        RpMaterial* material = entry->unk8;
        if ((fn_materialFlags(material) >> 29) & 1) {
            for (unsigned int i = 0; i < 8; i++) {
                RtAnimInterpolator* interp = RpMaterialUVAnimGetInterpolator(material, i);
                if (interp != 0) {
                    RtAnimInterpolatorSetCurrentTime(interp, time);
                }
            }
            RpMaterialUVAnimApplyUpdate(material);
        }
    }
}

// 0x800AC69C
float Struct_800ABC78::fn_800AC69C(const char* name) {
    Struct_800ABC78_Entry* entry = fn_800AC894(name);
    if (entry != 0 && ((fn_materialFlags(entry->unk8) >> 29) & 1)) {
        RtAnimInterpolator* interp = RpMaterialUVAnimGetInterpolator(entry->unk8, 0);
        if (interp != 0 && interp->pCurrentAnim != 0) {
            return interp->pCurrentAnim->duration;
        }
    }
    return 0.0f;
}

// 0x800AC700
// Gives an atomic the entry of its material, if it has none
static RpAtomic* fn_800AC700(RpAtomic* atomic, void* data) {
    Struct_800ABC78* manager = (Struct_800ABC78*)data;
    if (fn_atomicData(atomic)->unk4 == 0) {
        manager->fn_800AB9FC(atomic, 0);
    }
    return atomic;
}

// 0x800AC750
// Sets the material of a mesh
RpMesh* fn_800AC750(RpMesh* mesh, RpMeshHeader* header, void* data) {
    mesh->unk8 = (RpMaterial*)data;
    return mesh;
}

// 0x800AC758
Struct_8009A2A8 Struct_800ABC78::fn_800AC758(RpMaterial* material) {
    Struct_8009A2A8 name;
    if (material->texture != 0) {
        name = material->texture->name;
    }
    return name;
}

// 0x800AC7C4
Struct_800ABC78_Entry* Struct_800ABC78::fn_800AC7C4(RpMaterial* material) {
    Struct_8009A2A8 name = fn_800AC758(material);
    Struct_800ABC78_Entry** found = unk20.fn_800AD0B4(&name);
    if (found != 0) {
        for (Struct_80008A8C* e = &(*found)->unk0; e != &unkC; e = e->unk0) {
            int d = fn_800AE9F4(((Struct_800ABC78_Entry*)e)->unk8, material, 0);
            if (d == 0) {
                return (Struct_800ABC78_Entry*)e;
            }
            if (d > 0) {
                break;
            }
        }
    }
    return 0;
}

// 0x800AC894
Struct_800ABC78_Entry* Struct_800ABC78::fn_800AC894(const char* name) {
    if (name == 0 || *name == 0) {
        return 0;
    }
    for (unsigned int i = 0; i < unk2C.unk4; i++) {
        RpMaterial* material = unk2C.unk0[i]->unk8;
        fn_800AE4F8(material);
        if (strcmp(fn_800AE4F8(material), name) == 0) {
            return unk2C.unk0[i];
        }
    }
    return 0;
}

// 0x800AC938
// Stops an animation that ended
static RtAnimInterpolator* fn_800AC938(RtAnimInterpolator* interp, unsigned int* flags) {
    *flags &= ~0x20000000;
    fn_8037CF68(interp, interp->pCurrentAnim);
    return interp;
}

// 0x800AC978
Struct_800ABC78_Entry* Struct_800ABC78::fn_800AC978(RpMaterial* material) {
    Struct_800ABC78_Entry* memory = (Struct_800ABC78_Entry*)fn_800959F4(sizeof(Struct_800ABC78_Entry), 0);
    Struct_800ABC78_Entry* entry = new (memory) Struct_800ABC78_Entry;
    entry->unkC = 0;
    entry->unk10 = 0;
    entry->unk8 = material;
    entry->unk14 = 1.0f;
    material->refCount++;
    unk8++;
    unk14.fn_800AD328((unsigned int*)&material, &entry);
    Struct_8009A2A8 name = fn_800AC758(material);
    // The entry goes in the list in front of the first one that isn't before it
    Struct_800ABC78_Entry** same = unk20.fn_800AD0B4(&name);
    Struct_80008A8C* at;
    bool first = true;
    if (same == 0) {
        unk20.fn_800AD56C(&name, &entry);
        at = unkC.unk0;
        first = false;
    } else {
        at = &(*same)->unk0;
    }
    while (at != &unkC) {
        if (fn_800AE9F4(((Struct_800ABC78_Entry*)at)->unk8, material, 0) > 0) {
            break;
        }
        first = false;
        at = at->unk0;
    }
    entry->unk0.fn_insert(at);
    if (entry->unk0.unk4 != &unkC) {
        entry->unk10 = ((Struct_800ABC78_Entry*)entry->unk0.unk4)->unk10 + 1;
    }
    for (; at != &unkC; at = at->unk0) {
        ((Struct_800ABC78_Entry*)at)->unk10++;
    }
    if (first) {
        unk20.fn_800AD478(&name);
        unk20.fn_800AD56C(&name, &entry);
    }
    if (RpMaterialUVAnimExists(material) != 0) {
        unsigned int effects = RpMatFXMaterialGetEffects(material);
        if (effects == 5 || effects == 6) {
            if (unk2C.fn_find(entry) == -1) {
                unk2C.fn_80009A94(entry);
            }
        } else {
            fn_800AE4F8(material);
        }
        unsigned int* flags = (unsigned int*)((char*)material + lbl_804E6948);
        if (!((*flags >> 30) & 1)) {
            for (int i = 0; i < 8; i++) {
                RtAnimInterpolator* interp = RpMaterialUVAnimGetInterpolator(material, i);
                if (interp != 0) {
                    interp->pAnimLoopCallBack = (RtAnimInterpolator* (*)(RtAnimInterpolator*, void*))fn_800AC938;
                    interp->pAnimLoopCallBackData = flags;
                }
            }
        }
    }
    return entry;
}

// 0x800ACC6C
void Struct_800ABC78::fn_800ACC6C(Struct_800ABC78_Entry* entry) {
    Struct_8009A2A8 name = fn_800AC758(entry->unk8);
    unk14.fn_800AD294((unsigned int*)&entry->unk8);
    Struct_800ABC78_Entry** found = unk20.fn_800AD0B4(&name);
    Struct_800ABC78_Entry* first = found != 0 ? *found : 0;
    if (first != 0 && first == entry) {
        unk20.fn_800AD478(&name);
        // The next entry with the same name takes its place in the table
        Struct_800ABC78_Entry* next = (Struct_800ABC78_Entry*)entry->unk0.unk0;
        if (static_cast<Struct_80008A8C*>(&next->unk0) != &unkC) {
            Struct_8009A2A8 nextName = fn_800AC758(next->unk8);
            if (strcmp(nextName.fn_80069074(), name.fn_80069074()) != 0) {
                next = 0;
            }
        } else {
            next = 0;
        }
        if (next != 0) {
            unk20.fn_800AD56C(&name, &next);
        }
    }
    if (RpMaterialUVAnimExists(entry->unk8) != 0) {
        unsigned int effects = RpMatFXMaterialGetEffects(entry->unk8);
        if (effects == 5 || effects == 6) {
            unsigned int i = unk2C.fn_find(entry);
            if (i < unk2C.unk4) {
                unk2C.fn_erase(i);
            }
        }
    }
    RpMaterialDestroy(entry->unk8);
    entry->~Struct_800ABC78_Entry();
    fn_80095A24(entry);
    if (++unk4 == 0x10) {
        // Numbers the entries again once enough have gone
        if (unk0 > 0) {
            unk0--;
            int index = 0;
            for (Struct_80008A8C* e = unkC.unk0; e != &unkC;) {
                Struct_80008A8C* following = e->unk0;
                Struct_800ABC78_Entry* x = (Struct_800ABC78_Entry*)e;
                if (x->unkC == 0) {
                    fn_800ACC6C(x);
                } else {
                    x->unk10 = index++;
                }
                e = following;
            }
            unk8 = index;
            unk4 = 0;
            unk0++;
        }
    }
}
