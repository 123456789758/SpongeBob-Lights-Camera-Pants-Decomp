// The file name is made up (the original's isn't known).
// IRender, an object's render part (the class is in engine/objects/IRender.h): shown or hidden,
// tinted, and lit by the lights of its room and near it. Then its script functions.
// The gmf functions' names are real (scripts); the other names are made up, and the functions whose
// purpose is unknown keep their address names.
#include "engine/objects/parts/IRenderPart.h"
#include "engine/objects/parts/RenderHelpers.h"
#include "engine/macros.h"
#include "engine/objects/Light.h"
#include "engine/memory/EngineHeap.h"
#include "engine/world/Zone.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <new>

// The most lights a part takes from its room; the rest are the ones nearest it
unsigned int s_maxRoomLights = 2;

// 0x80042014
IRender* CreateIRender(GameObject* a_object, void (*a_draw)(IRender*)) {
    IRender* part = (IRender*)MemAlloc(sizeof(IRender), 0);
    new (part) IRender(0, UPDATE_BY_OWNER);
    part->SetOwner(a_object);
    part->m_preDraw = a_draw;
    return part;
}

// 0x80042090
IRender::IRender(GameObject* a_object, unsigned int a_updateFlags) : IThink(a_object, a_updateFlags, 0) {
    m_lights.m_all = -1;
    m_preDraw = 0;
    m_drawnFrame = -1;
    m_enabled = true;
    m_wasEnabled = false;
    m_useLights = false;
    m_findLights = true;
    m_tinted = false;
}

// 0x8004212C
void IRender::Release() {
    this->~IRender();
    MemFree(this);
}

// 0x80042170
bool IRender::PrepareDraw() {
    if (m_enabled) {
        if (m_preDraw != 0) {
            m_preDraw(this);
        }
        if (m_findLights) {
            m_findLights = false;
            FindLights();
        }
        return true;
    }
    return false;
}

// 0x80042200
void IRender::SetTint(bool a_isTinted, unsigned char* a_rgba) {
    m_tinted = a_isTinted;
    if (m_tinted) {
        unsigned char* dst = m_tint;
        *dst++ = *a_rgba++;
        *dst++ = *a_rgba++;
        *dst++ = *a_rgba++;
        *dst++ = *a_rgba++;
    }
}

static inline Zone* GetZone(GameObject* a_object, int a_index) {
    return a_object->m_zones[a_index];
}

static inline unsigned int GetSmaller(unsigned int a_first, unsigned int a_second) {
    return a_first < a_second ? a_first : a_second;
}

// 0x80042248
void IRender::FindLights() {
    if (!m_useLights) {
        return;
    }
    GameObject* object;
    unsigned int lightCount = 0;
    m_lights.m_all = -1;
    object = IComponent::m_owner;
    if (object->m_zoneCount == 0) {
        return;
    }
    // The room's lights first
    Zone* room = GetZone(object, 0);
    unsigned int count = GetSmaller(s_maxRoomLights, room->m_directionalLights.m_size);
    unsigned int i;
    for (i = 0; i < count; i++) {
        Light* light = static_cast<Light*>(GetObject(room->m_directionalLights[i]));
        if (light != 0) {
            m_lights.m_slots[lightCount++] = light->m_lightSlot;
        }
    }
    // Then the ones nearest it
    GameObject* near[4];
    IRenderSphere sphere;
#if AVOID_UB
    // a part without a sphere leaves it unset
    if (!GetBoundingSphere(&sphere)) {
        return;
    }
#else
    GetBoundingSphere(&sphere);
#endif
    for (int j = 0; j < object->m_zoneCount; j++) {
        unsigned int found = GetZone(object, j)->GetPointLightsNear(sphere.m_radius, near,
                                                                    ARRAY_SIZE(near) - lightCount,
                                                                    ToVector(&sphere.m_center));
        for (i = 0; i < found; i++) {
            if (m_lights.FindSlot(static_cast<Light*>(near[i])->m_lightSlot) == -1) {
                m_lights.m_slots[lightCount++] = static_cast<Light*>(near[i])->m_lightSlot;
                if (lightCount == ARRAY_SIZE(m_lights.m_slots)) {
                    break;
                }
            }
        }
        if (lightCount == ARRAY_SIZE(m_lights.m_slots)) {
            return;
        }
    }
}

// Named after their script functions (real); the gmf prefix is made up

// 0x800423D0
// IRenderType(): the render part's type (0 if it has none)
int gmfIRenderType(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        IRender* render = GetRenderPart(object);
        if (render != 0) {
            a_thread->PushInt(render->GetType());
        } else {
            a_thread->PushInt(0);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800424A8
// IRenderEnable(on = 1): shows or hides the object
int gmfIRenderEnable(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        if (GetRenderPart(object) != 0) {
            GetRenderPart(object)->Enable(a_thread->ParamInt(0, 1) != 0);
            return GM_OK;
        } else {
            return GM_EXCEPTION;
        }
    } else {
        return GM_EXCEPTION;
    }
}

// 0x80042540
// IRenderObjectTint(on, red, green, blue, alpha): the color is only read when on isn't 0
int gmfIRenderObjectTint(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        if (GetRenderPart(object) != 0) {
            GM_CHECK_INT_PARAM(on, 0);
            unsigned char rgba[4];
            if (on != 0) {
                GM_CHECK_INT_PARAM(red, 1);
                GM_CHECK_INT_PARAM(green, 2);
                GM_CHECK_INT_PARAM(blue, 3);
                GM_CHECK_INT_PARAM(alpha, 4);
                rgba[0] = red;
                rgba[1] = green;
                rgba[2] = blue;
                rgba[3] = alpha;
            }
            // volatile: the bool is written to the stack and read back for the call
            volatile bool tint = on != 0;
            GetRenderPart(object)->SetTint(tint, rgba);
            return GM_OK;
        } else {
            return GM_EXCEPTION;
        }
    } else {
        return GM_EXCEPTION;
    }
}

gmFunctionEntry s_IRenderLib[] = {
    {"IRenderType", gmfIRenderType},
    {"IRenderEnable", gmfIRenderEnable},
    {"IRenderObjectTint", gmfIRenderObjectTint},
};

// 0x80042664
void BindIRenderLib(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, s_IRenderLib, ARRAY_SIZE(s_IRenderLib));
}
