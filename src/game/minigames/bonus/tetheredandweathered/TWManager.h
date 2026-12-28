#ifndef GAME_TWMANAGER_H
#define GAME_TWMANAGER_H

#include "engine/objects/ScriptedObject.h"

// Tethered & Weathered: The manager's object (type 0x3C, TWManager.cpp). Its think part is
// IThink_TW_Manager.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

class TWManager : public ScriptedObject {
public:
    TWManager(const GameObjectHandle& a_handle);
    virtual ~TWManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
