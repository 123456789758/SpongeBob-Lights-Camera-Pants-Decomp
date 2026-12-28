#ifndef GAME_LSDUTCHMAN_H
#define GAME_LSDUTCHMAN_H

// Loot Scootin': The Dutchman's object (type 0x84, LSDutchman.cpp). The file name is made up (the
// original's isn't known). The names are made up; unknown things keep their address names.

#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"

class IThink_LS_Dutchman;

class LSDutchman : public ScriptedObject {
public:
    LSDutchman(const GameObjectHandle& a_handle);
    virtual ~LSDutchman();
    virtual bool Init(World* a_world, ObjectData* a_data);
    // Loads the think part's animations
    virtual void OnLoaded();
    // Defined at the start of IThink_LS_Manager.cpp
    virtual unsigned int GetType();
};

IThink_LS_Dutchman* LS_GetDutchmanThink(GameObject* a_object);

#endif
