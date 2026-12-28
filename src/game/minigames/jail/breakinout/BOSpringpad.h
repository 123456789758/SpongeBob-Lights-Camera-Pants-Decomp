#ifndef GAME_BOSPRINGPAD_H
#define GAME_BOSPRINGPAD_H

#include "engine/objects/ScriptedObject.h"
#include "engine/util/SharedString.h"

// Breakin' Out: the springpads' object (BOSpringpad.cpp). On screen the game calls them trampolines.
// The names are made up.

class IThink_BO_Springpad;

// What a springpad is made from
struct BOSpringpadData : public ScriptedObjectData {
    /* 0x78 */ const char* m_animSetName;
};

// A springpad (type 0x73)
class BOSpringpad : public ScriptedObject {
public:
    // Declared first, so the vtable goes with them
    virtual void OnLoaded();
    virtual void OnPostLoaded();
    virtual unsigned int GetType();

    BOSpringpad(const GameObjectHandle& a_handle);
    virtual ~BOSpringpad();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    // Loads the animation set
    void LoadAnimations();
    IThink_BO_Springpad* GetThink();

    /* 0x70 */ String m_animSetName;
};

#endif
