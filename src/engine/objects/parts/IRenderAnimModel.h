#ifndef ENGINE_IRENDERANIMMODEL_H
#define ENGINE_IRENDERANIMMODEL_H

#include "engine/objects/parts/IRenderModel.h"

// The file name is made up (the original's isn't known).
// The render part drawing an object's model, with animation (IRenderAnimModel.cpp). The names are made
// up; unknown things keep their address names.

class gmMachine;
struct RpHAnimHierarchy;

// The model part (type 2)
class IRenderAnimModel : public IRenderModel {
public:
    IRenderAnimModel(GameObject* a_object);
    // 0x80043114
    virtual ~IRenderAnimModel() {}
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    // 0x8004317C
    virtual int GetType() { return 2; }
    virtual bool GetBoundingSphere(IRenderSphere* a_sphere);
    virtual bool SetModel(void* a_data);
    virtual void Unload();

    bool Setup(GameObject* a_object, PartData* a_data);
    void StartAnimation();

    /* 0x48:0 */ signed char m_randomStart : 1;  // the animation starts at a random point
    /* 0x48:1 */ signed char m_isReversed : 1;
    /* 0x48:2 */ signed char m_movesObject : 1;  // the animation's root motion moves the object
    /* 0x48:3 */ signed char m_playsHidden : 1;  // keeps animating while not shown
    /* 0x4C */ int m_animResource;               // -1 for none
    /* 0x50 */ float m_animSpeed;
    /* 0x54 */ RwV3d m_localCenter;  // bounding sphere, relative to the object
    /* 0x60 */ float m_localRadius;
    /* 0x64 */ IRenderSphere m_sphere;  // bounding sphere, in the world
    /* 0x74 */ RpHAnimHierarchy* m_animHierarchy;         // the clump's animation hierarchy
};

void BindGetClumpResourceNameLib(gmMachine* a_machine, int a_type);

#endif
