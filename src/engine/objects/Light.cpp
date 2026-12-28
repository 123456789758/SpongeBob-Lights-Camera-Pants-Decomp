// The file name is made up (the original's isn't known).
// Light, an object of type 5: a RenderWare light on the object's frame, of the kind, color and
// radius its data gives, added to the world's lights. The names are made up; unknown things keep
// their address names.
#include "engine/objects/GameObject.h"
#include "game/rendering/WorldRenderer.h"
#include "engine/world/World.h"
#include "engine/objects/ModelObject.h"
#include "engine/objects/Light.h"

// RenderWare (only the parts used)
extern "C" {
RpLight* RpLightCreate(int type);
bool RpLightDestroy(RpLight* light);
RpLight* RpLightSetColor(RpLight* light, const RwRGBAReal* color);
RpLight* RpLightSetRadius(RpLight* light, float radius);
void* _rwObjectHasFrameSetFrame(void* object, RwFrame* frame);
}

// 0x80027490
Light::Light(const GameObjectHandle& a_handle, int a_typeFlags)
    : ModelObject(a_handle, a_typeFlags | TYPE_FLAG_LIGHT) {
    m_light = 0;
    m_radius = 0.0f;
    m_lightSlot = 0xFF;
}

// 0x80027500
Light::~Light() {}

// 0x80027584
void Light::Destroy() {
    GetWorldRenderer()->m_lights.RemoveLight(m_lightSlot);
    m_lightSlot = 0xFF;
    if (m_light != 0) {
        _rwObjectHasFrameSetFrame(m_light, 0);
        RpLightDestroy(m_light);
        m_light = 0;
    }
    GameObject::Destroy();
}

// 0x800275F0
bool Light::Init(World* a_world, ObjectData* a_data) {
    LightData* data = static_cast<LightData*>(a_data);
    if (!ModelObject::Init(a_world, a_data)) {
        return false;
    }
    // The world's lights, and RenderWare's light type (ambient, directional or point)
    LightManager* lights;
    unsigned int type;
    switch (data->m_lightKind) {
    case 0:
        type = 2;
        break;
    case 1:
        type = 1;
        break;
    case 2:
        type = 0x80;
        break;
    default:
        return false;
    }
    m_light = RpLightCreate(type);
    _rwObjectHasFrameSetFrame(m_light, m_frame);
    lights = &GetWorldRenderer()->m_lights;
    if (lights != 0) {
        m_lightSlot = lights->AddLight(m_light, 0);
    }
    RwRGBAReal color;
    color.red = data->m_red / 255.0f;
    color.green = data->m_green / 255.0f;
    color.blue = data->m_blue / 255.0f;
    color.alpha = data->m_alpha / 255.0f;
    RpLightSetColor(m_light, &color);
    m_radius = data->m_radius;
    RpLightSetRadius(m_light, m_radius);
    if (type == 2) {
        lights->SetAmbientLight(m_lightSlot);
    }
    return true;
}

// 0x8002777C
void Light::OnLoaded() {}

// 0x80027780
void Light::SetRadius(float a_radius) {
    m_radius = a_radius;
    RpLightSetRadius(m_light, m_radius);
}

// 0x800277B0
void Light::SetColor(const RwRGBAReal* a_color) {
    RpLightSetColor(m_light, a_color);
}

// 0x800277D4
void Light::RefreshLights() {
    GameObject::RefreshLights();
}
