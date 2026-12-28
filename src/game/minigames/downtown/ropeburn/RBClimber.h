#ifndef GAME_RBCLIMBER_H
#define GAME_RBCLIMBER_H

#include "engine/objects/GameObject.h"
#include "game/players/PlayerObject.h"
#include "game/system/GameObjectType.h"

// Rope Burn: the climber's player object (type 0x57).
// The file name is made up (the original's isn't known). The names are made up.

class RBClimber : public GenericPlayer {
public:
    RBClimber(const GameObjectHandle& a_handle);
    virtual ~RBClimber();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x80190E5C
    virtual unsigned int GetType() { return GOT_RB_CLIMBER; }
};

#endif
