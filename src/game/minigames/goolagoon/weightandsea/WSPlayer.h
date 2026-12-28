#ifndef GAME_WSPLAYER_H
#define GAME_WSPLAYER_H

#include "game/players/PlayerObject.h"
#include "game/system/GameObjectType.h"

// Weight & Sea: The player's object (WSPlayer.cpp). The file name and the names in it are made up.

class WSPlayer : public GenericPlayer {
public:
    WSPlayer(const GameObjectHandle& a_handle);
    virtual ~WSPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x8019D8CC
    virtual unsigned int GetType() { return GOT_WS_PLAYER; }
};

#endif
