// The file name is made up (the original's isn't known).
// The world's lights: adding and removing them (a point light gets a directional stand-in), and
// switching on the up to four that light an atomic. The names are made up; unknown things keep
// their address names.
#include "game/rendering/LightManager.h"
#include "game/rendering/PluginData.h"
#include "game/rendering/RenderWareUtil.h"
#include "game/rendering/WorldRenderer.h"
#include "game/effects/FxMesh.h"
#include "engine/objects/GameObject.h"
#include "engine/world/RpLight.h"
#include "engine/objects/RpClump.h"
#include "engine/macros.h"

// RenderWare (only the parts used)
struct RwFrame;
struct RpWorld;
extern "C" {
RpLight* RpLightCreate(int type);
bool RpLightDestroy(RpLight* light);
RpLight* RpLightSetColor(RpLight* light, const RwRGBAReal* color);
RpLight* _rwObjectHasFrameSetFrame(RpLight* light, RwFrame* frame);
RpWorld* RpWorldAddLight(RpWorld* world, RpLight* light);
RpWorld* RpWorldRemoveLight(RpWorld* world, RpLight* light);
RwFrame* RwFrameCreate();
bool RwFrameDestroy(RwFrame* frame);
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
float RwV3dLength(const RwV3d* v);
const RwSphere* RpAtomicGetWorldBoundingSphere(RpAtomic* atomic);
RpWorld* RpLightGetWorld(RpLight* light);
}

// 0x800AAD20
int LightSet::FindSlot(unsigned char a_slot) const {
    for (int i = 0; i < ARRAY_SIZE(m_slots); i++) {
        if (a_slot == m_slots[i]) {
            return i;
        }
    }
    return -1;
}

// 0x800AAD7C
LightManager::LightManager() {
    m_lightCount = 0;
    m_ambientSlot = 0xFF;
    for (unsigned int i = 0; i < 255; i++) {
        m_slots[i].m_light = 0;
        m_slots[i].m_standIn = 0;
        m_slots[i].m_isLighting = false;
    }
    m_blackLight = RpLightCreate(1);
    _rwObjectHasFrameSetFrame(m_blackLight, RwFrameCreate());
    m_blackLight->object.object.flags = 0;
    RwRGBAReal color = { 0.0f, 0.0f, 0.0f, 0.0f };
    RpLightSetColor(m_blackLight, &color);
}

// 0x800AAEC0
LightManager::~LightManager() {
    RwFrame* frame = static_cast<RwFrame*>(m_blackLight->object.object.parent);
    _rwObjectHasFrameSetFrame(m_blackLight, 0);
    RwFrameDestroy(frame);
    RpLightDestroy(m_blackLight);
}

// 0x800AAF34
unsigned char LightManager::AddLight(RpLight* a_light, int a_slotOut) {
    LightSlot** slotOut = (LightSlot**)a_slotOut;
    if (m_lightCount == 0xFF) {
        if (slotOut != 0) {
            *slotOut = 0;
        }
        return 0xFF;
    }
    LightSlot* spare;
    if (slotOut == 0) {
        slotOut = &spare;
    }
    RpWorld* world;
    LightSlot* slot;
    int i = 0;
    for (slot = m_slots;; slot++, i++) {
        if (slot->m_light == 0) {
            if (slotOut != 0) {
                *slotOut = slot;
            }
            m_lightCount++;
            (*slotOut)->m_light = a_light;
            world = GetWorldRenderer()->m_world;
            RpWorldAddLight(world, a_light);
            a_light->object.object.flags = 0;
            if (RpLightGetType(a_light) == 0x80) {
                slot->m_standIn = RpLightCreate(1);
                _rwObjectHasFrameSetFrame(slot->m_standIn, static_cast<RwFrame*>(a_light->object.object.parent));
                RpWorldAddLight(world, slot->m_standIn);
                slot->m_standIn->object.object.flags = 0;
            }
            return i;
        }
    }
}

// 0x800AB044
bool LightManager::RemoveLight(unsigned char a_slot) {
    if (a_slot != 0xFF) {
        LightSlot* entry = &m_slots[a_slot];
        RpWorld* world = RpLightGetWorld(entry->m_light);
        if (world != 0) {
            RpWorldRemoveLight(world, entry->m_light);
        }
        if (entry->m_standIn != 0) {
            if (world != 0) {
                RpWorldRemoveLight(world, entry->m_standIn);
            }
            _rwObjectHasFrameSetFrame(entry->m_standIn, 0);
            RpLightDestroy(entry->m_standIn);
            entry->m_standIn = 0;
        }
        entry->m_light = 0;
        m_lightCount--;
        if (a_slot == m_ambientSlot) {
            m_ambientSlot = 0xFF;
        }
        return true;
    }
    return false;
}

// 0x800AB124
void LightManager::LightAtomic(RpAtomic* a_atomic) {
    AtomicData* data = GetAtomicData(a_atomic);
    if (data->m_allLights == 0xFFFFFFFF) {
        return;
    }
    const unsigned char* slots = data->m_lights;
    for (unsigned int i = 0; i < ARRAY_SIZEU(data->m_lights); i++) {
        if (slots[i] == 0xFF) {
            continue;
        }
        LightSlot* slot = &m_slots[slots[i]];
        RpLight* light = slot->m_light;
        if (light != 0) {
            // (RenderWare's light flags: 1 lights the atomics drawn, 0 doesn't)
            if (RpLightGetType(light) == 0x80) {
                if (data->m_flags & ATOMIC_POINT_LIT) {
                    light->object.object.flags = 1;
                } else {
                    // The stand-in shines from the light's place at the atomic
                    slot->m_standIn->object.object.flags = 1;
                    RwMatrixTag* matrix = RwFrameGetLTM(static_cast<RwFrame*>(slot->m_standIn->object.object.parent));
                    AimMatrix(matrix, &matrix->pos,
                              &RwFrameGetLTM(static_cast<RwFrame*>(a_atomic->object.object.parent))->pos, 0);
                    TransformFrame(static_cast<RwFrame*>(slot->m_standIn->object.object.parent), matrix, 0);
                    RwRGBAReal color = slot->m_light->color;
                    const RwSphere* sphere = RpAtomicGetWorldBoundingSphere(a_atomic);
                    RwV3d toSphere;
                    toSphere.x = sphere->center.x -
                                 RwFrameGetLTM(static_cast<RwFrame*>(slot->m_light->object.object.parent))->pos.x;
                    toSphere.y = sphere->center.y -
                                 RwFrameGetLTM(static_cast<RwFrame*>(slot->m_light->object.object.parent))->pos.y;
                    toSphere.z = sphere->center.z -
                                 RwFrameGetLTM(static_cast<RwFrame*>(slot->m_light->object.object.parent))->pos.z;
                    float distance = RwV3dLength(&toSphere) - sphere->radius;
                    float scale = distance > slot->m_light->radius ? 0.0f : 1.0f - distance / slot->m_light->radius;
                    color.red *= scale;
                    color.green *= scale;
                    color.blue *= scale;
                    RpLightSetColor(slot->m_standIn, &color);
                }
            } else {
                light->object.object.flags = 1;
            }
        }
        slot->m_isLighting = true;
    }
}

// 0x800AB314
void LightManager::UnlightAtomic(RpAtomic* a_atomic) {
    const unsigned char* slots = GetAtomicData(a_atomic)->m_lights;
    if (*reinterpret_cast<const unsigned int*>(slots) == 0xFFFFFFFF) {
        return;
    }
    for (int i = 0; i < 4; i++) {
        if (slots[i] != 0xFF) {
            LightSlot* slot = &m_slots[slots[i]];
            if (slot->m_light != 0) {
                slot->m_light->object.object.flags = 0;
                if (slot->m_standIn != 0) {
                    slot->m_standIn->object.object.flags = 0;
                }
            }
            slot->m_isLighting = false;
        }
    }
}

// 0x800AB418
bool LightManager::UsesStandIn(RpAtomic* a_atomic) {
    AtomicData* data = GetAtomicData(a_atomic);
    if (!(data->m_flags & ATOMIC_POINT_LIT)) {
        for (int i = 0; i < ARRAY_SIZE(data->m_lights); i++) {
            unsigned char index = data->m_lights[i];
            if (index != 0xFF && m_slots[index].m_standIn != 0) {
                return true;
            }
        }
    }
    return false;
}

// 0x800AB4D4
int LightManager::SetUpAmbient(const unsigned char* a_slots, unsigned char a_isPointLit) {
    int ambientCount = 0;
    int pointCount = 0;
    int directionalCount = 0;
    if (m_ambientSlot != 0xFF) {
        if (a_isPointLit != 0) {
            m_slots[m_ambientSlot].m_light->object.object.flags = 0;
        } else {
            ambientCount = 1;
            m_slots[m_ambientSlot].m_light->object.object.flags = 1;
        }
    }
    if (*reinterpret_cast<const unsigned int*>(a_slots) == 0xFFFFFFFF) {
        return 0;
    }
    for (int i = 0; i < 4; i++) {
        if (a_slots[i] == 0xFF) {
            continue;
        }
        LightSlot* slot = &m_slots[a_slots[i]];
        if (a_isPointLit == 0 && slot->m_standIn != 0) {
            directionalCount++;
        } else {
            switch (slot->m_light->object.object.subType) {
            case 2:
                break;
            case 1:
                directionalCount++;
                break;
            case 0x80:
                pointCount++;
                break;
            }
        }
    }
    if (ambientCount == 1 && pointCount == 1 && directionalCount == 0) {
        return 3;
    }
    if (ambientCount == 1 && pointCount == 0 && directionalCount == 1) {
        return 1;
    }
    if (ambientCount == 1 && pointCount == 0 && directionalCount > 1) {
        // Empty loop, left to match: whatever it did with the free places is gone
        for (int i = directionalCount; i < 4; i++) {
        }
        return 2;
    }
    return 0;
}

// 0x800AB698
void LightManager::SetAmbientLight(unsigned char a_slot) {
    if (m_ambientSlot != 0xFF) {
        m_slots[m_ambientSlot].m_light->object.object.flags = 0;
    }
    m_ambientSlot = a_slot;
    if (m_ambientSlot != 0xFF) {
        m_slots[m_ambientSlot].m_light->object.object.flags = 0;
    }
}
