#ifndef GAME_RRPLAYER_H
#define GAME_RRPLAYER_H

#include "game/players/PlayerObject.h"

// Rubble Rabble: The players' object (RRPlayer.cpp).
// The file name is made up (the original's isn't known), and so are the names in it.

// A player's object, type GOT_RR_PLAYER, whose think part is IThink_RR_Player
class RRPlayer : public GenericPlayer {
public:
    RRPlayer(const GameObjectHandle& a_handle);
    virtual ~RRPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
