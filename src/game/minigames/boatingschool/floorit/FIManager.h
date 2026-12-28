#ifndef GAME_FIMANAGER_H
#define GAME_FIMANAGER_H

#include "engine/objects/GameObject.h"

// Floor It: The race's manager object (type 0x6D).
// The file name is made up (the original's isn't known), as are the names.

class FIManager : public GameObject {
public:
    FIManager(const GameObjectHandle& a_handle);
    virtual ~FIManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
