#ifndef GAME_RBMANAGER_H
#define GAME_RBMANAGER_H

#include "engine/objects/ScriptedObject.h"

// Rope Burn: the manager's object (type 0x5A), OBJ_RB_Manager in the level.
// The file name is made up (the original's isn't known). The names are made up.

class RBManager : public ScriptedObject {
public:
    RBManager(const GameObjectHandle& a_handle);
    virtual ~RBManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
