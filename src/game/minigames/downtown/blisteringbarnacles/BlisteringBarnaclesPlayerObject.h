#ifndef GAME_BLISTERINGBARNACLESPLAYEROBJECT_H
#define GAME_BLISTERINGBARNACLESPLAYEROBJECT_H

#include "game/players/PlayerObject.h"
#include "game/system/GameObjectType.h"

// Blistering Barnacles: the player object (type 0x35).
// The file name is made up (the original's isn't known). The names are made up.

class BlisteringBarnaclesPlayerObject : public GenericPlayer {
public:
    BlisteringBarnaclesPlayerObject(const GameObjectHandle& a_handle);
    virtual ~BlisteringBarnaclesPlayerObject();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x800F4FEC
    virtual unsigned int GetType() { return GOT_BLISTERING_BARNACLES_PLAYER_OBJECT; }
};

#endif
