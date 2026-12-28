#ifndef GAME_TPPLAYER_H
#define GAME_TPPLAYER_H

#include "game/players/PlayerObject.h"

// The Tide Piper: The players' object (TPPlayer.cpp), which gets the think part
// IThink_TP_Player.
// The file name is made up (the original's isn't known). The names are made up.

class TPPlayer : public GenericPlayer {
public:
    TPPlayer(const GameObjectHandle& a_handle);
    virtual ~TPPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
