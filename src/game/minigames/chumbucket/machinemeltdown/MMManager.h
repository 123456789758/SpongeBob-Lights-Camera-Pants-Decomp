#ifndef GAME_MMMANAGER_H
#define GAME_MMMANAGER_H

#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"

// Machine Meltdown: the manager object (MMManager.cpp).
// The file and class names are made up (the originals aren't known).

class MMManager : public ScriptedObject {
public:
    MMManager(const GameObjectHandle& a_handle);
    virtual ~MMManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
