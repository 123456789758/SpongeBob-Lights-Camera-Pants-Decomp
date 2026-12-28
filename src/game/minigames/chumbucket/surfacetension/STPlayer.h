#ifndef GAME_STPLAYER_H
#define GAME_STPLAYER_H

#include "game/players/PlayerObject.h"
#include "game/system/GameObjectType.h"

// Surface Tension: The player object (STPlayer.cpp).
// The file name is made up (the original's isn't known). The names are made up.

class STPlayer : public GenericPlayer {
public:
    STPlayer(const GameObjectHandle& a_handle);
    virtual ~STPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x80127878
    virtual unsigned int GetType() { return GOT_ST_PLAYER; }
};

#endif
