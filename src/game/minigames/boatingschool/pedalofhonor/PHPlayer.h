#ifndef GAME_PHPLAYER_H
#define GAME_PHPLAYER_H

#include "game/players/PlayerObject.h"
#include "game/system/GameObjectType.h"

// Pedal of Honor: The player object (type 98).
// The file name is made up (the original's isn't known), as are the names.

class PHPlayer : public GenericPlayer {
public:
    PHPlayer(const GameObjectHandle& a_handle);
    virtual ~PHPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x801D1E30
    virtual unsigned int GetType() {
        return GOT_PH_PLAYER;
    }
};

#endif
