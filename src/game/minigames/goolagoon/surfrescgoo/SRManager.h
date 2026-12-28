#ifndef GAME_SRMANAGER_H
#define GAME_SRMANAGER_H

#include "engine/objects/GameObject.h"

// Surf Resc-Goo: The object of the manager, which floats the items out to sea (SRManager.cpp). The
// file name and the names in it are made up.

// The manager's object (GOT_SR_MANAGER)
class SRManager : public GameObject {
public:
    SRManager(const GameObjectHandle& a_handle);
    virtual ~SRManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
