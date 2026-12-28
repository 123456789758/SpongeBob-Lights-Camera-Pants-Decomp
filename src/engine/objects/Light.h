#ifndef ENGINE_LIGHT_H
#define ENGINE_LIGHT_H

// The file name is made up (the original's isn't known).
// Light, an object of type 5. The names are made up; unknown things keep their address names.

#include "engine/objects/ModelObject.h"
#include "game/system/GameObjectType.h"

// What a light is made from
struct LightData : public ModelObjectData {
    /* 0x6C */ int m_lightKind;  // 0 directional, 1 ambient, 2 point
    /* 0x70 */ unsigned char m_red;
    /* 0x71 */ unsigned char m_green;
    /* 0x72 */ unsigned char m_blue;
    /* 0x73 */ unsigned char m_alpha;
    /* 0x74 */ float unk74;        // loaded from the level, never read
    /* 0x78 */ float m_radius;
};

// A RenderWare light on the object's frame
class Light : public ModelObject {
public:
    Light(const GameObjectHandle& a_handle, int a_typeFlags);
    virtual ~Light();
    virtual void Destroy();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void OnLoaded();
    // 0x800277F4
    virtual unsigned int GetType() { return GOT_LIGHT; }
    virtual void RefreshLights();
    // Set its radius and its color
    void SetRadius(float a_radius);
    void SetColor(const RwRGBAReal* a_color);

    /* 0x70 */ float m_radius;          // its radius
    /* 0x74 */ RpLight* m_light;
    /* 0x78 */ unsigned char m_lightSlot;  // its slot in the world's lights (0xFF for none)
    /* 0x7C */ Array<void*> unk7C;         // never used
};

#endif
