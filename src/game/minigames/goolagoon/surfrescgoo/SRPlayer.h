#ifndef GAME_SRPLAYER_H
#define GAME_SRPLAYER_H

#include "game/players/PlayerObject.h"

// Surf Resc-Goo: The player's object (SRPlayer.cpp). The file name and the names in it are made up.

// The player's object (GOT_SR_PLAYER)
class SRPlayer : public GenericPlayer {
public:
    SRPlayer(const GameObjectHandle& a_handle);
    virtual ~SRPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
