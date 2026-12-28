#ifndef GAME_MMPLAYER_H
#define GAME_MMPLAYER_H

#include "game/players/PlayerObject.h"
#include "game/system/GameObjectType.h"

// Machine Meltdown: the player object (MMPlayer.cpp).
// The file and class names are made up (the originals aren't known).

class MMPlayer : public GenericPlayer {
public:
    MMPlayer(const GameObjectHandle& a_handle);
    virtual ~MMPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x801257A0
    virtual unsigned int GetType() { return GOT_MM_PLAYER; }
};

#endif
