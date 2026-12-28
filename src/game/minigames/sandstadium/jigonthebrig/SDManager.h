#ifndef GAME_SDMANAGER_H
#define GAME_SDMANAGER_H

#include "game/players/PlayerObject.h"

// Jig on the Brig: The object the manager's think part runs on, Squilliam (SDManager.cpp).
// The file name is made up (the original's isn't known), and so are the names.

class SDManager : public GenericPlayer {
public:
    SDManager(const GameObjectHandle& a_handle);
    virtual ~SDManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
