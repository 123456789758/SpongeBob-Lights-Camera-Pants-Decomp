// The file name is made up (the original's isn't known).
// The pass that draws atomics back to front, sorted into slices by distance from the camera. The
// names are made up.
#include "game/rendering/SortedPass.h"
#include "game/rendering/WorldRenderer.h"
#include "game/rendering/MaterialManager.h"
#include "engine/objects/GameObject.h"
#include "engine/camera/RwCameraView.h"
#include "engine/rendering/RwGeometry.h"
#include "engine/objects/RpClump.h"
#include <math.h>
#include <string.h>

struct RpMesh;
struct RpMeshHeader;

extern "C" {
bool RpMaterialDestroy(RpMaterial* material);
RpGeometry* RpGeometryForAllMeshes(RpGeometry* geometry,
                                   RpMesh* (*callback)(RpMesh* mesh, RpMeshHeader* header, void* data),
                                   void* data);
void _rpAtomicResyncInterpolatedSphere(RpAtomic* atomic);
RwV3d* RwV3dTransformPoint(RwV3d* out, const RwV3d* in, const RwMatrixTag* m);
}
// MaterialManager.cpp
RpMesh* SetMeshMaterial(RpMesh* a_mesh, RpMeshHeader* a_header, void* a_data);

// The nearest slice an atomic goes in (the pragma keeps it in .sdata)
#pragma explicit_zero_data on
int s_nearestSlice = 0;
#pragma explicit_zero_data off

// 0x80177E44
SortedPass::SortedPass(WorldRenderer* a_renderer, int a_type, int a_flags)
    : RenderPass(a_renderer, a_type, a_flags), m_nodePool(8, 0x80) {
    m_sliceCount = 0x400;
    m_slices.Resize(m_sliceCount);
    m_usedBits.Resize(m_sliceCount >> 5);
    memset(m_slices.m_data, 0, m_slices.m_size * sizeof(SortedNode*));
    memset(m_usedBits.m_data, 0, m_usedBits.m_size * sizeof(unsigned long));
}

// 0x80177F38
SortedPass::~SortedPass() {
}

// 0x80177FD8
int SortedPass::BeginFrame() {
    m_firstWord = m_usedBits.m_size;
    m_lastWord = 0;
    m_atomicCount = 0;
    m_nodePool.Reset();
    m_farPlane = m_renderer->m_camera->farPlane;
    m_invFarPlane = 1.0f / m_farPlane;
    return 0;
}

// Whether the second atomic can be drawn with the first's setup
inline bool HasSameState(AtomicData* a_first, AtomicData* a_second) {
    if (a_first->m_material != a_second->m_material) {
        return false;
    }
    const unsigned int mask = ATOMIC_TINTED | ATOMIC_FADED | ATOMIC_FOGGED | ATOMIC_ALPHA_SCALED
                              | ATOMIC_POINT_LIT | ATOMIC_EMITTER;
    if ((a_first->m_flags & mask) != (a_second->m_flags & mask)) {
        return false;
    }
    if ((a_first->m_flags & ATOMIC_TINTED) && a_first->m_tintAll != a_second->m_tintAll) {
        return false;
    }
    if ((a_first->m_flags & ATOMIC_FADED)
        && a_first->m_fadeMaterialData != a_second->m_fadeMaterialData) {
        return false;
    }
    if (a_first->unk12 != a_second->unk12) {
        return false;
    }
    if (a_first->m_allLights != a_second->m_allLights) {
        return false;
    }
    return true;
}

// 0x80178040
// From the farthest slice to the nearest
int SortedPass::Draw() {
    if (m_atomicCount != 0) {
        BeginDraw();
        MaterialChange state;
        state.m_isApplying = 0;
        SortedNode* node;
        RpAtomic* atomic;
        RpAtomic* last = 0;
        AtomicData* data;
        AtomicData* lastData = 0;
        for (unsigned int word = m_lastWord + 1; word > m_firstWord;) {
            unsigned long bits = m_usedBits.m_data[--word];
            m_usedBits.m_data[word] = 0;
            if (bits == 0) {
                continue;
            }
            int slice = word * 32 + 31;
            do {
                if (bits & 1) {
                    node = m_slices.m_data[slice];
                    m_slices.m_data[slice] = 0;
                    do {
                        atomic = node->m_atomic;
                        data = GetAtomicPluginData(atomic);
                        if (lastData == 0 || !HasSameState(lastData, data)) {
                            if (lastData != 0) {
                                if (state.m_isApplying != 0) {
                                    state.m_isApplying = 0;
                                    ChangeMaterial(&state);
                                }
                                m_renderer->m_lights.UnlightAtomic(last);
                            }
                            last = atomic;
                            lastData = data;
                            if (data->m_flags & ATOMIC_CHANGES_MATERIAL) {
                                state.m_isApplying = 1;
                                state.m_atomic = atomic;
                                ChangeMaterial(&state);
                            }
                            m_renderer->m_lights.LightAtomic(atomic);
                            if (data->m_flags & ATOMIC_EMITTER) {
                                SetMaterialStates(0, atomic);
                            } else {
                                RpMaterial* material = atomic->geometry->matList.materials[0];
                                if (data->m_flags & ATOMIC_OWN_MATERIAL) {
                                    MaterialEntry* entry = data->m_material;
                                    if (material != entry->m_material) {
                                        entry->m_material->refCount++;
                                        RpMaterialDestroy(material);
                                        material = entry->m_material;
                                        RpGeometry* geometry = atomic->geometry;
                                        geometry->matList.materials[0] = material;
                                        RpGeometryForAllMeshes(geometry, SetMeshMaterial, material);
                                    }
                                }
                                SetMaterialStates(material, atomic);
                            }
                            m_renderer->m_lights.SetUpAmbient(data->m_lights, (data->m_flags & ATOMIC_POINT_LIT) != 0);
                        }
                        data->m_renderCallBack(atomic);
                        node = node->m_next;
                    } while (node != 0);
                }
                bits >>= 1;
                slice--;
            } while (bits != 0);
        }
        if (lastData != 0) {
            if (state.m_isApplying != 0) {
                state.m_isApplying = 0;
                ChangeMaterial(&state);
            }
            m_renderer->m_lights.UnlightAtomic(last);
        }
        EndDraw();
    }
    return m_atomicCount;
}

// 0x80178354
RpAtomic* SortedPass::AddAtomic(RpAtomic* a_atomic) {
    float distance = GetAtomicDistance(a_atomic);
    if (distance < m_farPlane) {
        int slice = Clamp((int)(m_invFarPlane * ((float)m_sliceCount * distance)), s_nearestSlice,
                          m_sliceCount - 1);
        SortedNode* node = static_cast<SortedNode*>(m_nodePool.Alloc());
        node->m_atomic = a_atomic;
        node->m_next = m_slices.m_data[slice];
        if (m_slices.m_data[slice] == 0) {
            unsigned int word = slice >> 5;
            m_usedBits.m_data[word] |= 0x80000000 >> (slice & 31);
            if (word > m_lastWord) {
                m_lastWord = word;
            }
            if (word < m_firstWord) {
                m_firstWord = word;
            }
        }
        m_slices.m_data[slice] = node;
        m_atomicCount++;
    }
    return a_atomic;
}

// 0x80178488
float GetAtomicDistance(RpAtomic* a_atomic) {
    // RenderWare's flag for an out-of-date bounding sphere
    if (a_atomic->interpolator.flags & 2) {
        _rpAtomicResyncInterpolatedSphere(a_atomic);
    }
    RwV3d center;
    RwV3dTransformPoint(&center, &a_atomic->boundingSphere.center,
                        RwFrameGetLTM(static_cast<RwFrame*>(a_atomic->object.object.parent)));
    RwMatrixTag* cameraMatrix =
        RwFrameGetLTM(static_cast<RwFrame*>(GetWorldRenderer()->m_camera->object.object.parent));
    float dx = center.x - cameraMatrix->pos.x;
    float dy = center.y - cameraMatrix->pos.y;
    float dz = center.z - cameraMatrix->pos.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}
