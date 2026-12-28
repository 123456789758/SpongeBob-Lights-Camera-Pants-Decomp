#ifndef GAME_PHMANAGER_H
#define GAME_PHMANAGER_H

#include "engine/objects/GameObject.h"
#include "game/system/GameObjectType.h"

// Pedal of Honor: The ramp manager object (type 99).
// The file name is made up (the original's isn't known), as are the names.

class PHManager : public GameObject {
public:
    PHManager(const GameObjectHandle& a_handle);
    virtual ~PHManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x801D1CDC
    virtual unsigned int GetType() {
        return GOT_PH_MANAGER;
    }
};

#endif
