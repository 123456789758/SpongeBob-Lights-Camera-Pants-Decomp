#ifndef GAME_RBWINCHER_H
#define GAME_RBWINCHER_H

#include "game/players/PlayerObject.h"

// Rope Burn: the wincher's player object (type 0x58).
// The file name is made up (the original's isn't known). The names are made up.

class RBWincher : public GenericPlayer {
public:
    RBWincher(const GameObjectHandle& a_handle);
    virtual ~RBWincher();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
