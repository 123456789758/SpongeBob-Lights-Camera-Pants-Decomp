// The file name is made up (the original's isn't known).
// The manager of the atomics' materials: one entry per material (found by pointer or texture name),
// shared between atomics, and the playing of their UV animations. The names are made up; unknown
// things keep their address names.
#include "game/rendering/MaterialManager.h"
#include "game/rendering/RenderWareUtil.h"
#include "game/rendering/PluginData.h"
#include "engine/animation/AnimClip.h"
#include "engine/files/CodeModule.h"
#include "engine/rendering/RwTexture.h"
#include "engine/rendering/RwMaterial.h"
#include "engine/rendering/RwGeometry.h"
#include "engine/objects/RpClump.h"
#include "engine/macros.h"
#include <string.h>

// RenderWare (only the parts used)
struct RwTexture;
struct RpMesh {
    /* 0x00 */ int unk0[2];  // part of RenderWare's struct, not used here
    /* 0x08 */ RpMaterial* m_material;
};
struct RpMeshHeader;
struct RwMatrixTag;

// RenderWare's UV animation data of a material: the two matrices and the interpolators
struct RpUVAnimMaterialExtension {
    /* 0x00 */ RwMatrixTag* m_matrices[2];
    /* 0x08 */ RtAnimInterpolator* m_interpolators[8];
};

// The atomics of a clump that have their own animated materials
struct AnimatedAtomics {
    /* 0x00 */ RpAtomic* m_atomics[32];
    /* 0x80 */ unsigned int m_count;

    AnimatedAtomics() : m_count(0) {}
    // The atomic's index (-1 if it isn't there)
    unsigned int Find(RpAtomic* a_atomic) const {
        if (m_count == 0) {
            return -1;
        }
        unsigned int index = m_count - 1;
        do {
            if (m_atomics[index] == a_atomic) {
                return index;
            }
        } while (index-- != 0);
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
RtAnimInterpolator* RpMaterialUVAnimGetInterpolator(RpMaterial* material, int i);
int RpMaterialUVAnimExists(RpMaterial* material);
void RpMaterialUVAnimApplyUpdate(RpMaterial* material);
RtAnimInterpolatorInfo* fn_8037C88C(int type);
RwMatrixTag* RwMatrixCreate();
void RwMatrixDestroy(RwMatrixTag* m);
}

// The offset of the material effects data in a material (RenderWare's)
extern int lbl_804E71A4;

// Offsets of the game's data in an atomic, clump and material, set when the plugins are registered
int g_atomicDataOffset;
int g_clumpDataOffset;
int g_materialDataOffset;
int lbl_804E694C;

enum {
    UV_ANIM_COUNT = 8 // interpolators a material can have
};

static RpAtomic* AddClumpAtomic(RpAtomic* a_atomic, void* a_data);

static void ApplyUVAnimScheme(RpMaterial* a_material);

RpMesh* SetMeshMaterial(RpMesh* a_mesh, RpMeshHeader* a_header, void* a_data);

// 0x800AB6D8
MaterialManager::MaterialManager() : m_byMaterial(0x200), m_byName(0x80) {
    m_canRenumber = 1;
    m_deletedCount = 0;
    m_indexCount = 0;
}

// 0x800AB74C
MaterialManager::~MaterialManager() {
    Clear();
}

// 0x800AB7CC
void MaterialManager::Clear() {
    while (m_entries.m_next != &m_entries) {
        MaterialEntry* entry = m_entries.PopFront();
        if (entry->m_useCount == 0) {
            RpMaterialDestroy(entry->m_material);
        }
        entry->~MaterialEntry();
        MemFree(entry);
    }
    m_byMaterial.Clear();
    m_byName.Clear();
    m_deletedCount = 0;
    m_indexCount = 0;
}

// 0x800AB8AC
void MaterialManager::AddClump(RpClump* a_clump) {
    RpClumpForAllAtomics(a_clump, AddClumpAtomic, this);
}

// 0x800AB8E0
// Creates each of the two UV matrices that some animation moves, and destroys the unused ones
static RwMatrixTag** CreateUVMatrices(RwMatrixTag** a_matrices) {
    RpUVAnimMaterialExtension* extension = (RpUVAnimMaterialExtension*)a_matrices;
    for (unsigned int id = 0; id < ARRAY_SIZEU(extension->m_matrices); id++) {
        unsigned int slot = 0;
        unsigned int node = 0;
        int isUsed = 0;
        while (slot < ARRAY_SIZEU(extension->m_interpolators)) {
            RtAnimInterpolator* interp = extension->m_interpolators[slot];
            if (interp != 0) {
                if (id == ((unsigned int*)interp->pCurrentAnim->customData)[8 + node]) {
                    isUsed = 1;
                    break;
                }
                node++;
                if (node < (unsigned int)interp->numNodes) {
                    continue;
                }
                node = 0;
                slot++;
            } else {
                slot++;
            }
        }
        if (isUsed && extension->m_matrices[id] == 0) {
            extension->m_matrices[id] = RwMatrixCreate();
            if (extension->m_matrices[id] == 0) {
                return 0;
            }
        } else if (!isUsed && extension->m_matrices[id] != 0) {
            RwMatrixDestroy(extension->m_matrices[id]);
            extension->m_matrices[id] = 0;
        }
    }
    return a_matrices;
}

// 0x800AB9FC
MaterialEntry* MaterialManager::AddAtomic(RpAtomic* a_atomic, MaterialEntry* a_entry) {
    RpGeometry* geometry = a_atomic->geometry;
    AtomicData* data = GetAtomicData(a_atomic);
    if (geometry->matList.numMaterials == 0) {
        return 0;
    }
    RpMaterial* material = *geometry->matList.materials;
    GetMaterialName(material);
    unsigned int& flags = GetMaterialFlags(material);
    MaterialEntry* found = 0;
    if (flags >> MATERIAL_PER_ATOMIC_SHIFT) {
        data->m_flags |= ATOMIC_OWN_MATERIAL;
        if (m_byMaterial.Find((unsigned int*)&material) != 0) {
            // Another atomic uses the material: this one gets a copy
            RpMaterial* copy = RpMaterialClone(material);
            if (RpMaterialUVAnimExists(material) != 0) {
                for (int i = 0; i < UV_ANIM_COUNT; i++) {
                    RtAnimInterpolator* from = RpMaterialUVAnimGetInterpolator(material, i);
                    RtAnimInterpolator* to = RpMaterialUVAnimGetInterpolator(copy, i);
                    if (from != 0 && to != 0) {
                        fn_8037CF68(to, from->pCurrentAnim);
                    }
                }
                CreateUVMatrices((RwMatrixTag**)((char*)copy + lbl_804E71A4));
                ApplyUVAnimScheme(copy);
            }
            material = copy;
        } else {
            material->refCount++;
        }
    } else if (a_entry != 0) {
        found = a_entry;
    } else {
        MaterialEntry** stored = m_byMaterial.Find((unsigned int*)&material);
        if (stored != 0 && *stored != 0) {
            found = *stored;
        } else {
            if (RpMaterialUVAnimExists(material) != 0) {
                ApplyUVAnimScheme(material);
            }
            found = FindMatching(material);
        }
    }
    if (found == 0) {
        if (RpMatFXMaterialGetEffects(material) == 2) {
            RpMatFXMaterialSetEnvMapCoefficient(material, 0.8f * RpMatFXMaterialGetEnvMapCoefficient(material));
        }
        found = AddEntry(material);
    }
    found->m_useCount++;
    if (!(flags >> MATERIAL_PER_ATOMIC_SHIFT)) {
        found->m_material->refCount++;
        *geometry->matList.materials = found->m_material;
        RpGeometryForAllMeshes(geometry, SetMeshMaterial, found->m_material);
    }
    RpMaterialDestroy(material);
    data->m_material = found;
    data->m_manager = this;
    return found;
}

// 0x800ABC20
void MaterialManager::RemoveAtomic(RpAtomic* a_atomic) {
    AtomicData* data = GetAtomicData(a_atomic);
    MaterialEntry* entry = data->m_material;
    entry->m_useCount--;
    if (entry->m_useCount == 0) {
        DeleteEntry(entry);
    }
    data->m_material = 0;
    data->m_manager = 0;
}

// 0x800ABC78
void MaterialManager::Update(float a_dt) {
    if (a_dt == -1.0f) {
        a_dt = g_frameTime;
    }
    for (unsigned int i = 0; i < m_animated.m_size; i++) {
        RpMaterial* material = m_animated.m_data[i]->m_material;
        if ((GetMaterialFlags(material) >> MATERIAL_PLAYING_SHIFT) & 1) {
            for (unsigned int j = 0; j < UV_ANIM_COUNT; j++) {
                RtAnimInterpolator* interp = RpMaterialUVAnimGetInterpolator(material, j);
                if (interp != 0) {
                    float step = a_dt * m_animated.m_data[i]->m_speed;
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
// Gives a material with a stepped animation (type 2) the game's key frame scheme
static void ApplyUVAnimScheme(RpMaterial* a_material) {
    if (RpMaterialUVAnimExists(a_material) != 0) {
        switch ((GetMaterialFlags(a_material) >> MATERIAL_ANIM_TYPE_SHIFT) & 3) {
        case 1:
            break;
        case 2:
            RtAnimAnimation* anim;
            for (int i = 0; i < UV_ANIM_COUNT; i++) {
                RtAnimInterpolator* interp = RpMaterialUVAnimGetInterpolator(a_material, i);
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
static RpAtomic* CollectAnimatedAtomic(RpAtomic* a_atomic, void* a_data) {
    AnimatedAtomics* list = (AnimatedAtomics*)a_data;
    RpMaterial* material = GetAtomicData(a_atomic)->m_material->m_material;
    if (GetMaterialFlags(material) >> MATERIAL_PER_ATOMIC_SHIFT != 0 && RpMaterialUVAnimExists(material)) {
        if (list->m_count < 32 && list->Find(a_atomic) == -1) {
            list->m_atomics[list->m_count++] = a_atomic;
        }
    }
    return a_atomic;
}

// 0x800ABF08
void PauseUVAnim(void* a_clump, const char* a_name) {
    AnimatedAtomics list;
    RpClumpForAllAtomics((RpClump*)a_clump, CollectAnimatedAtomic, &list);
    for (unsigned int i = 0; i < list.m_count; i++) {
        RpMaterial* material = GetAtomicData(list.m_atomics[i])->m_material->m_material;
        if (a_name == 0 || strcmp(GetMaterialName(material), a_name) == 0) {
            GetMaterialFlags(material) &= ~MATERIAL_PLAYING;
        }
    }
}

// 0x800ABFC4
void ResumeUVAnim(void* a_clump, const char* a_name) {
    AnimatedAtomics list;
    RpClumpForAllAtomics((RpClump*)a_clump, CollectAnimatedAtomic, &list);
    for (unsigned int i = 0; i < list.m_count; i++) {
        RpMaterial* material = GetAtomicData(list.m_atomics[i])->m_material->m_material;
        if (a_name == 0 || strcmp(GetMaterialName(material), a_name) == 0) {
            GetMaterialFlags(material) = (GetMaterialFlags(material) & ~MATERIAL_PLAYING) | MATERIAL_PLAYING;
        }
    }
}

// 0x800AC084
void PlayUVAnim(void* a_clump, const char* a_name, bool a_isLooped) {
    AnimatedAtomics list;
    RpClumpForAllAtomics((RpClump*)a_clump, CollectAnimatedAtomic, &list);
    for (unsigned int i = 0; i < list.m_count; i++) {
        RpMaterial* material = GetAtomicData(list.m_atomics[i])->m_material->m_material;
        if (a_name == 0 || strcmp(GetMaterialName(material), a_name) == 0) {
            unsigned int& flags = GetMaterialFlags(material);
            flags = (flags & ~MATERIAL_PLAYING) | MATERIAL_PLAYING;
            flags = (flags & ~MATERIAL_LOOPS) | ((a_isLooped ? 1 : 0) << MATERIAL_LOOPED_SHIFT);
            for (unsigned int j = 0; j < UV_ANIM_COUNT; j++) {
                RtAnimInterpolator* interp = RpMaterialUVAnimGetInterpolator(material, j);
                if (interp != 0) {
                    fn_8037CF68(interp, interp->pCurrentAnim);
                }
            }
        }
    }
}

// 0x800AC174
void StopUVAnim(void* a_clump, const char* a_name) {
    AnimatedAtomics list;
    RpClumpForAllAtomics((RpClump*)a_clump, CollectAnimatedAtomic, &list);
    for (unsigned int i = 0; i < list.m_count; i++) {
        RpMaterial* material = GetAtomicData(list.m_atomics[i])->m_material->m_material;
        if (a_name == 0 || strcmp(GetMaterialName(material), a_name) == 0) {
            GetMaterialFlags(material) &= ~MATERIAL_PLAYING;
            for (unsigned int j = 0; j < UV_ANIM_COUNT; j++) {
                RtAnimInterpolator* interp = RpMaterialUVAnimGetInterpolator(material, j);
                if (interp != 0) {
                    fn_8037CF68(interp, interp->pCurrentAnim);
                }
            }
        }
    }
}

// 0x800AC244
void SetUVAnimTime(void* a_clump, const char* a_name, float a_time) {
    AnimatedAtomics list;
    RpClumpForAllAtomics((RpClump*)a_clump, CollectAnimatedAtomic, &list);
    for (unsigned int i = 0; i < list.m_count; i++) {
        RpMaterial* material = GetAtomicData(list.m_atomics[i])->m_material->m_material;
        const char* materialName = GetMaterialName(material);
        if (a_name == 0 || strcmp(materialName, a_name) == 0) {
            for (unsigned int j = 0; j < UV_ANIM_COUNT; j++) {
                RtAnimInterpolator* interp = RpMaterialUVAnimGetInterpolator(material, j);
                if (interp != 0) {
                    RtAnimInterpolatorSetCurrentTime(interp, a_time);
                }
            }
            RpMaterialUVAnimApplyUpdate(material);
        }
    }
}

// 0x800AC318
float GetUVAnimTime(void* a_clump, const char* a_name) {
    AnimatedAtomics list;
    RpClumpForAllAtomics((RpClump*)a_clump, CollectAnimatedAtomic, &list);
    for (unsigned int i = 0; i < list.m_count; i++) {
        RpMaterial* material = GetAtomicData(list.m_atomics[i])->m_material->m_material;
        const char* materialName = GetMaterialName(material);
        if (a_name == 0 || strcmp(materialName, a_name) == 0) {
            RtAnimInterpolator* interp = RpMaterialUVAnimGetInterpolator(material, 0);
            if (interp != 0) {
                return interp->currentTime;
            }
        }
    }
    return -1.0f;
}

// 0x800AC3E4
float GetUVAnimDuration(void* a_clump, const char* a_name) {
    AnimatedAtomics list;
    RpClumpForAllAtomics((RpClump*)a_clump, CollectAnimatedAtomic, &list);
    for (unsigned int i = 0; i < list.m_count; i++) {
        RpMaterial* material = GetAtomicData(list.m_atomics[i])->m_material->m_material;
        if (a_name == 0 || strcmp(GetMaterialName(material), a_name) == 0) {
            RtAnimInterpolator* interp = RpMaterialUVAnimGetInterpolator(material, 0);
            if (interp != 0 && interp->pCurrentAnim != 0) {
                return interp->pCurrentAnim->duration;
            }
        }
    }
    return 0.0f;
}

// 0x800AC4BC
void SetUVAnimSpeed(float a_speed, void* a_clump, const char* a_name) {
    AnimatedAtomics list;
    RpClumpForAllAtomics((RpClump*)a_clump, CollectAnimatedAtomic, &list);
    for (unsigned int i = 0; i < list.m_count; i++) {
        AtomicData* data = GetAtomicData(list.m_atomics[i]);
        RpMaterial* material = data->m_material->m_material;
        if (a_name == 0 || strcmp(GetMaterialName(material), a_name) == 0) {
            data->m_material->m_speed = a_speed;
        }
    }
}

// 0x800AC560
void MaterialManager::SetAnimSpeed(const char* a_name, float a_speed) {
    if (a_name == 0 || *a_name == 0) {
        return;
    }
    for (unsigned int i = 0; i < m_animated.m_size; i++) {
        if (strcmp(GetMaterialName(m_animated.m_data[i]->m_material), a_name) == 0) {
            m_animated.m_data[i]->m_speed = a_speed;
        }
    }
}

// 0x800AC610
void MaterialManager::SetAnimTime(const char* a_name, float a_time) {
    MaterialEntry* entry = FindByName(a_name);
    if (entry != 0) {
        RpMaterial* material = entry->m_material;
        if ((GetMaterialFlags(material) >> MATERIAL_PLAYING_SHIFT) & 1) {
            for (unsigned int i = 0; i < UV_ANIM_COUNT; i++) {
                RtAnimInterpolator* interp = RpMaterialUVAnimGetInterpolator(material, i);
                if (interp != 0) {
                    RtAnimInterpolatorSetCurrentTime(interp, a_time);
                }
            }
            RpMaterialUVAnimApplyUpdate(material);
        }
    }
}

// 0x800AC69C
float MaterialManager::GetAnimDuration(const char* a_name) {
    MaterialEntry* entry = FindByName(a_name);
    if (entry != 0 && ((GetMaterialFlags(entry->m_material) >> MATERIAL_PLAYING_SHIFT) & 1)) {
        RtAnimInterpolator* interp = RpMaterialUVAnimGetInterpolator(entry->m_material, 0);
        if (interp != 0 && interp->pCurrentAnim != 0) {
            return interp->pCurrentAnim->duration;
        }
    }
    return 0.0f;
}

// 0x800AC700
static RpAtomic* AddClumpAtomic(RpAtomic* a_atomic, void* a_data) {
    MaterialManager* manager = (MaterialManager*)a_data;
    if (GetAtomicData(a_atomic)->m_manager == 0) {
        manager->AddAtomic(a_atomic, 0);
    }
    return a_atomic;
}

// 0x800AC750
RpMesh* SetMeshMaterial(RpMesh* a_mesh, RpMeshHeader* a_header, void* a_data) {
    a_mesh->m_material = (RpMaterial*)a_data;
    return a_mesh;
}

// 0x800AC758
String MaterialManager::GetName(RpMaterial* a_material) {
    String name;
    if (a_material->texture != 0) {
        name = a_material->texture->name;
    }
    return name;
}

// 0x800AC7C4
MaterialEntry* MaterialManager::FindMatching(RpMaterial* a_material) {
    String name = GetName(a_material);
    MaterialEntry** found = m_byName.Find(&name);
    if (found != 0) {
        for (ListLink* link = &(*found)->m_link; link != &m_entries; link = link->m_next) {
            int order = CompareMaterials(((MaterialEntry*)link)->m_material, a_material, 0);
            if (order == 0) {
                return (MaterialEntry*)link;
            }
            if (order > 0) {
                break;
            }
        }
    }
    return 0;
}

// 0x800AC894
MaterialEntry* MaterialManager::FindByName(const char* a_name) {
    if (a_name == 0 || *a_name == 0) {
        return 0;
    }
    for (unsigned int i = 0; i < m_animated.m_size; i++) {
        RpMaterial* material = m_animated.m_data[i]->m_material;
        GetMaterialName(material);
        if (strcmp(GetMaterialName(material), a_name) == 0) {
            return m_animated.m_data[i];
        }
    }
    return 0;
}

// 0x800AC938
// The loop callback of an animation that doesn't loop: stops it
static RtAnimInterpolator* StopAtEnd(RtAnimInterpolator* a_interpolator, unsigned int* a_flags) {
    *a_flags &= ~MATERIAL_PLAYING;
    fn_8037CF68(a_interpolator, a_interpolator->pCurrentAnim);
    return a_interpolator;
}

// 0x800AC978
MaterialEntry* MaterialManager::AddEntry(RpMaterial* a_material) {
    MaterialEntry* memory = (MaterialEntry*)MemAlloc(sizeof(MaterialEntry), 0);
    MaterialEntry* entry = new (memory) MaterialEntry;
    entry->m_useCount = 0;
    entry->m_index = 0;
    entry->m_material = a_material;
    entry->m_speed = 1.0f;
    a_material->refCount++;
    m_indexCount++;
    m_byMaterial.Insert((unsigned int*)&a_material, &entry);
    String name = GetName(a_material);
    // The list stays ordered, with the materials of one name together
    MaterialEntry** same = m_byName.Find(&name);
    ListLink* at;
    bool first = true;
    if (same == 0) {
        m_byName.Insert(&name, &entry);
        at = m_entries.m_next;
        first = false;
    } else {
        at = &(*same)->m_link;
    }
    while (at != &m_entries) {
        if (CompareMaterials(((MaterialEntry*)at)->m_material, a_material, 0) > 0) {
            break;
        }
        first = false;
        at = at->m_next;
    }
    entry->m_link.InsertBefore(at);
    if (entry->m_link.m_prev != &m_entries) {
        entry->m_index = ((MaterialEntry*)entry->m_link.m_prev)->m_index + 1;
    }
    for (; at != &m_entries; at = at->m_next) {
        ((MaterialEntry*)at)->m_index++;
    }
    if (first) {
        m_byName.Remove(&name);
        m_byName.Insert(&name, &entry);
    }
    if (RpMaterialUVAnimExists(a_material) != 0) {
        unsigned int effects = RpMatFXMaterialGetEffects(a_material);
        if (effects == 5 || effects == 6) { // the material effects that use the UV matrices
            if (m_animated.Find(entry) == -1) {
                m_animated.Add(entry);
            }
        } else {
            GetMaterialName(a_material);
        }
        unsigned int* flags = (unsigned int*)((char*)a_material + g_materialDataOffset);
        if (!((*flags >> MATERIAL_LOOPED_SHIFT) & 1)) {
            for (int i = 0; i < UV_ANIM_COUNT; i++) {
                RtAnimInterpolator* interp = RpMaterialUVAnimGetInterpolator(a_material, i);
                if (interp != 0) {
                    interp->pAnimLoopCallBack = (RtAnimInterpolator* (*)(RtAnimInterpolator*, void*))StopAtEnd;
                    interp->pAnimLoopCallBackData = flags;
                }
            }
        }
    }
    return entry;
}

// 0x800ACC6C
void MaterialManager::DeleteEntry(MaterialEntry* a_entry) {
    String name = GetName(a_entry->m_material);
    m_byMaterial.Remove((unsigned int*)&a_entry->m_material);
    MaterialEntry** found = m_byName.Find(&name);
    MaterialEntry* head = found != 0 ? *found : 0;
    if (head != 0 && head == a_entry) {
        m_byName.Remove(&name);
        // The next entry with the same name takes its place in the table
        MaterialEntry* next = (MaterialEntry*)a_entry->m_link.m_next;
        if (static_cast<ListLink*>(&next->m_link) != &m_entries) {
            String nextName = GetName(next->m_material);
            if (strcmp(nextName.CStr(), name.CStr()) != 0) {
                next = 0;
            }
        } else {
            next = 0;
        }
        if (next != 0) {
            m_byName.Insert(&name, &next);
        }
    }
    if (RpMaterialUVAnimExists(a_entry->m_material) != 0) {
        unsigned int effects = RpMatFXMaterialGetEffects(a_entry->m_material);
        if (effects == 5 || effects == 6) {
            unsigned int index = m_animated.Find(a_entry);
            if (index < m_animated.m_size) {
                m_animated.Erase(index);
            }
        }
    }
    RpMaterialDestroy(a_entry->m_material);
    a_entry->~MaterialEntry();
    MemFree(a_entry);
    if (++m_deletedCount == 0x10) {
        // Number the entries again, deleting unused ones
        if (m_canRenumber > 0) {
            m_canRenumber--;
            int index = 0;
            for (ListLink* link = m_entries.m_next; link != &m_entries;) {
                ListLink* following = link->m_next;
                MaterialEntry* other = (MaterialEntry*)link;
                if (other->m_useCount == 0) {
                    DeleteEntry(other);
                } else {
                    other->m_index = index++;
                }
                link = following;
            }
            m_indexCount = index;
            m_deletedCount = 0;
            m_canRenumber++;
        }
    }
}
