#ifndef GAME_FFMANAGER_H
#define GAME_FFMANAGER_H

// Order Up: A team's manager object, type 0x4D (FFManager.cpp).
// The file name is made up (the original's isn't known). The names are made up.

#include "engine/objects/GameObject.h"

// Its think part is IThink_FF_Manager
class FFManager : public GameObject {
public:
    FFManager(const GameObjectHandle& a_handle);
    virtual ~FFManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
