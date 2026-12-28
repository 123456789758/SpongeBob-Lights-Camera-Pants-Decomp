#ifndef GAME_PMPLAYER_H
#define GAME_PMPLAYER_H

#include "game/players/PlayerObject.h"
#include "game/system/GameObjectType.h"

// Flippin' Out: A player's object (type 0x38), a character working one of the benches. PMPlayer.cpp;
// its think part is in IThink_PM_Player.
// The names are made up.

class PMPlayer : public GenericPlayer {
public:
    PMPlayer(const GameObjectHandle& a_handle);
    virtual ~PMPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x80104D70
    virtual unsigned int GetType() { return GOT_PM_PLAYER; }
};

#endif
