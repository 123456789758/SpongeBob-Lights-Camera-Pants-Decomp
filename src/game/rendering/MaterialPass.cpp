// The file name is made up (the original's isn't known).
// The pass that draws atomics material by material; neighbours lit and tinted alike share the
// setup. The names are made up.
#include "game/rendering/MaterialPass.h"
#include "game/rendering/WorldRenderer.h"
#include "game/rendering/MaterialManager.h"
#include "engine/objects/GameObject.h"
#include "engine/camera/RwCameraView.h"
#include "engine/rendering/RwGeometry.h"
#include "engine/objects/RpClump.h"
#include <string.h>

struct RpMesh;
struct RpMeshHeader;

extern "C" {
bool RpMaterialDestroy(RpMaterial* material);
RpGeometry* RpGeometryForAllMeshes(RpGeometry* geometry,
                                   RpMesh* (*callback)(RpMesh* mesh, RpMeshHeader* header, void* data),
                                   void* data);
}
// MaterialManager.cpp
RpMesh* SetMeshMaterial(RpMesh* a_mesh, RpMeshHeader* a_header, void* a_data);

typedef RpAtomic* (*AtomicRenderCallback)(RpAtomic* atomic);

// AtomicData::m_renderCallBack, read this way to match
static inline AtomicRenderCallback GetAtomicRender(const RpAtomic* a_atomic) {
    return *reinterpret_cast<const AtomicRenderCallback*>(reinterpret_cast<const char*>(a_atomic)
                                                          + g_atomicDataOffset + 0x28);
}

// The atomic's material, swapping in its entry's copy first if it has its own
inline RpMaterial* GetSharedMaterial(RpAtomic* const& a_atomic, AtomicData* a_data) {
    MaterialEntry* entry;
    RpMaterial* material = a_atomic->geometry->matList.materials[0];
    if (a_data->m_flags & ATOMIC_OWN_MATERIAL) {
        entry = a_data->m_material;
        if (material != entry->m_material) {
            entry->m_material->refCount++;
            RpMaterialDestroy(material);
            material = entry->m_material;
            RpGeometry* geometry = a_atomic->geometry;
            geometry->matList.materials[0] = material;
            RpGeometryForAllMeshes(geometry, SetMeshMaterial, material);
        }
    }
    return material;
}

// 0x80177750
MaterialPass::MaterialPass(WorldRenderer* a_renderer, int a_type, int a_flags)
    : RenderPass(a_renderer, a_type, a_flags), m_nodePool(8, 0x80) {
    Reset();
}

// 0x801777D4
MaterialPass::~MaterialPass() {
    Reset();
}

// 0x80177884
void MaterialPass::Reset() {
    m_atomicCount = 0;
    m_nodePool.Reset();
    m_lists.Resize(0);
    m_usedBits.Resize(0);
}

// 0x80177904
// Makes room for every material
int MaterialPass::BeginFrame() {
    m_atomicCount = 0;
    m_nodePool.Reset();
    unsigned int count = m_renderer->m_materials.m_indexCount;
    unsigned int oldCount = m_lists.m_size;
    if (count > oldCount) {
        m_lists.Resize(count);
        unsigned int words = (count + 31) >> 5;
        m_usedBits.Resize(words);
        memset(m_lists.m_data + oldCount, 0, (count - oldCount) * sizeof(PassNode*));
        memset(m_usedBits.m_data, 0, m_usedBits.m_size * sizeof(unsigned long));
    }
    m_firstWord = m_usedBits.m_size;
    m_lastWord = 0;
    return 0;
}

// 0x801779F4
RpAtomic* MaterialPass::AddAtomic(RpAtomic* a_atomic) {
    AtomicData* data = GetAtomicData(a_atomic);
    if (data->m_material == 0) {
        return 0;
    }
    {
        unsigned int key = data->m_material->m_index;
        PassNode* node = static_cast<PassNode*>(m_nodePool.Alloc());
        node->m_atomic = a_atomic;
        node->m_next = m_lists.m_data[key];
        if (m_lists.m_data[key] == 0) {
            unsigned int word = key >> 5;
            m_usedBits.m_data[word] |= 1 << (key & 31);
            if (word > m_lastWord) {
                m_lastWord = word;
            }
            if (word < m_firstWord) {
                m_firstWord = word;
            }
        }
        m_lists.m_data[key] = node;
        m_atomicCount++;
        return a_atomic;
    }
}

// 0x80177AD4
int MaterialPass::Draw() {
    if (m_atomicCount == 0) {
        return 0;
    }
    BeginDraw();
    for (unsigned int word = m_firstWord; word <= m_lastWord; word++) {
        if (m_usedBits.m_data[word] == 0) {
            continue;
        }
        unsigned long bits = m_usedBits.m_data[word];
        m_usedBits.m_data[word] = 0;
        int index = word << 5;
        do {
            if (bits & 1) {
                PassNode* node = m_lists.m_data[index];
                m_lists.m_data[index] = 0;
                RpAtomic* atomic = node->m_atomic;
                AtomicData* data = GetAtomicData(atomic);
                RpMaterial* material = GetSharedMaterial(node->m_atomic, data);
                SetMaterialStates(material, node->m_atomic);
                while (node != 0) {
                    RpAtomic* first = node->m_atomic;
                    AtomicData* const firstData = GetAtomicData(first);
                    const unsigned char* lights = firstData->m_lights;
                    PassNode* end;
                    for (end = node->m_next; end != 0; end = end->m_next) {
                        RpAtomic* other = end->m_atomic;
                        AtomicData* const otherData = GetAtomicData(other);
                        const unsigned int mask = ATOMIC_TINTED | ATOMIC_FADED | ATOMIC_FOGGED
                                                  | ATOMIC_ALPHA_SCALED | ATOMIC_POINT_LIT;
                        if ((otherData->m_flags & mask) != (firstData->m_flags & mask)) {
                            break;
                        }
                        if ((otherData->m_flags & ATOMIC_TINTED)
                            && firstData->m_tintAll != otherData->m_tintAll) {
                            break;
                        }
                        if ((otherData->m_flags & ATOMIC_FADED)
                            && firstData->m_fadeMaterialData != otherData->m_fadeMaterialData) {
                            break;
                        }
                        if (*reinterpret_cast<const unsigned int*>(lights) != otherData->m_allLights) {
                            break;
                        }
                        if (m_renderer->m_lights.UsesStandIn(other)) {
                            break;
                        }
                    }
                    m_renderer->m_lights.LightAtomic(first);
                    MaterialChange state;
                    if (firstData->m_flags & ATOMIC_CHANGES_MATERIAL) {
                        state.m_atomic = first;
                        state.m_isApplying = 1;
                        ChangeMaterial(&state);
                    }
                    m_renderer->m_lights.SetUpAmbient(lights, (firstData->m_flags & ATOMIC_POINT_LIT) != 0);
                    while (node != end) {
                        GetAtomicRender(node->m_atomic)(node->m_atomic);
                        node = node->m_next;
                    }
                    if (firstData->m_flags & ATOMIC_CHANGES_MATERIAL) {
                        state.m_isApplying = 0;
                        ChangeMaterial(&state);
                    }
                    m_renderer->m_lights.UnlightAtomic(first);
                }
            }
            bits >>= 1;
            index++;
        } while (bits != 0);
    }
    EndDraw();
    return m_atomicCount;
}
