#ifndef GAME_PROGRESSMAPMANAGER_H
#define GAME_PROGRESSMAPMANAGER_H

#include "engine/objects/GameObject.h"

// The file name is made up (the original's isn't known).
// The progress map's object, whose mode part is in IThink_ProgressMapManager.cpp. The names are
// made up.

// The object with a progress map
class ProgressMapManager : public GameObject {
public:
    ProgressMapManager(const GameObjectHandle& a_handle);
    virtual ~ProgressMapManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
