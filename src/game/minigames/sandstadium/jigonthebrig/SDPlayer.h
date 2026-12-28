#ifndef GAME_SDPLAYER_H
#define GAME_SDPLAYER_H

#include "game/players/PlayerObject.h"

// Jig on the Brig: The object a dancer's think part runs on (SDPlayer.cpp; the part is in
// IThink_SD_Player.cpp).
// The file name is made up (the original's isn't known), and so are the names.

class SDPlayer : public GenericPlayer {
public:
    SDPlayer(const GameObjectHandle& a_handle);
    virtual ~SDPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
