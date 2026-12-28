#ifndef ENGINE_ICOMPONENT_H
#define ENGINE_ICOMPONENT_H

// The file name is made up (the original's isn't known).
// IComponent, the base of the parts of a game object. The names are made up (IComponent follows the
// scripts' I<Name> parts); unknown things keep their address names.

#include "engine/EngineTypes.h"

class GameObject;

// A part of an object: switched on and off, shown and hidden, and released
class IComponent {
public:
    IComponent() { m_owner = 0; }
    IComponent(GameObject* a_owner) { m_owner = a_owner; }
    // 0x8002EB28
    virtual ~IComponent() {}
    // Frees it
    virtual void Release() = 0;
    // 0x8002CE84
    virtual void SetOwner(GameObject* a_owner) { m_owner = a_owner; }
    // 0x80023F90
    virtual bool Activate() { return true; }
    // 0x80023F8C
    virtual void Deactivate() {}
    // 0x80023F98
    virtual void SetVisible(bool a_show) {}

    // 0x80023F9C
    // The object it's a part of
    GameObject* GetOwner() { return m_owner; }

    /* 0x04 */ GameObject* m_owner;
};

#endif
