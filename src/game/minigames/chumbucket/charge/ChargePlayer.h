#ifndef GAME_CHARGEPLAYER_H
#define GAME_CHARGEPLAYER_H

#include "game/players/PlayerObject.h"

// Charge!: the player's object, whose think part is in IThink_Charge_Player.cpp
// (ChargePlayer.cpp).
// The file name is made up (the original's isn't known), and so are the names.

class ChargePlayer : public GenericPlayer {
public:
    ChargePlayer(const GameObjectHandle& a_handle);
    virtual ~ChargePlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
