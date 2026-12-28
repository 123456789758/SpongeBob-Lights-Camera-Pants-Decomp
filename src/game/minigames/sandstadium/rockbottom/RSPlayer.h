#ifndef GAME_RSPLAYER_H
#define GAME_RSPLAYER_H

#include "engine/objects/GameObject.h"
#include "game/players/PlayerObject.h"
#include "game/system/GameObjectType.h"

// Rock Bottom: A player of the music game, type GOT_RS_PLAYER (RSPlayer.cpp).
// The file name is made up (the original's isn't known), and so are the names.

// A player object of the music game
class RSPlayer : public GenericPlayer {
public:
    RSPlayer(const GameObjectHandle& a_handle);
    virtual ~RSPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x80195A64
    virtual unsigned int GetType() { return GOT_RS_PLAYER; }
    // Gives it its player think part
    virtual void CreateThink(ObjectData* a_data);
};

#endif
