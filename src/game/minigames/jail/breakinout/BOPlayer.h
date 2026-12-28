#ifndef GAME_BOPLAYER_H
#define GAME_BOPLAYER_H

#include "game/players/PlayerObject.h"
#include "game/system/GameObjectType.h"

// Breakin' Out: the players' object (BOPlayer.cpp).
// The names are made up.

class IThink_BO_Player;

// A player of the minigame (type 0x71)
class BOPlayer : public GenericPlayer {
public:
    BOPlayer(const GameObjectHandle& a_handle);
    virtual ~BOPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual void AddToUpdateLists();
    IThink_BO_Player* GetThink();
    // 0x8022655C
    virtual unsigned int GetType() { return GOT_BO_PLAYER; }
};

#endif
