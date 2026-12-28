#ifndef ENGINE_IRENDER_H
#define ENGINE_IRENDER_H

// The file name is made up (the original's isn't known).
// IRender, an object's render part (its code is in parts/). The names are made up (IRender follows
// the scripts' IRender<Name> functions); unknown things keep their address names.

#include "engine/objects/IThink.h"
#include "game/rendering/LightManager.h"
#include "engine/rendering/RwColor.h"

struct RpClump;

// A bounding sphere
struct IRenderSphere {
    /* 0x00 */ RwV3d m_center;
    /* 0x0C */ float m_radius;
};

// An object's render part (IRenderPart.cpp): drawn while it's enabled, calling a function first,
// lit by the (at most 4) lights near it, and it can be tinted
class IRender : public IThink {
public:
    IRender(GameObject* a_object, unsigned int a_updateFlags);
    // 0x80042690
    virtual ~IRender() {}
    virtual void Release();
    // 0x80023FE8
    virtual int GetType() { return 0; }  // its type (the scripts' IRenderType)
    // Gets it ready to draw (false if it isn't enabled)
    virtual bool PrepareDraw();
    // 0x800426F8
    // Its bounding sphere (false if it has none)
    virtual bool GetBoundingSphere(IRenderSphere* a_sphere) { return false; }
    virtual void SetTint(bool a_on, unsigned char* a_rgba);  // tints it or stops
    // 0x80042700
    virtual bool IsTinted() { return m_tinted; }  // whether it's tinted
    // 0x80042720
    // Sets its model from a clump's data (false if it can't have one)
    virtual bool SetModel(void* a_data) { return false; }
    // 0x8002CE8C
    virtual RpClump* GetClump() { return 0; }  // its model (NULL if none)
    // Finds the lights near it
    virtual void FindLights();
    // 0x80042728
    virtual void Update(float a_dt) {}

    // 0x80023FD4
    void Enable(bool a_enabled) { m_enabled = a_enabled; }
    // 0x800615A0
    // Enables or disables it, keeping what it was before
    void SetEnabledSaveOld(bool a_enabled) {
        m_wasEnabled = m_enabled;
        m_enabled = a_enabled;
    }

    /* 0x28 */ void (*m_preDraw)(IRender*);  // called before it's drawn
    /* 0x2C:0 */ int m_enabled : 1;    // enabled
    /* 0x2C:1 */ int m_wasEnabled : 1;    // what m_enabled was before SetEnabledSaveOld
    /* 0x2C:2 */ int m_useLights : 1;    // lit by the lights near it
    /* 0x2C:3 */ int m_findLights : 1;    // has to find them again
    /* 0x2C:4 */ int m_tinted : 1;    // tinted
    /* 0x30 */ int m_drawnFrame;             // the last frame it was drawn (-1 if never)
    /* 0x34 */ unsigned char m_tint[4];  // the tint
    /* 0x38 */ LightSet m_lights;  // the lights lighting it
};

#endif
