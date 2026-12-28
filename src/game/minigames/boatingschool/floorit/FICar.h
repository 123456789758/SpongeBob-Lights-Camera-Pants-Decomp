#ifndef GAME_FICAR_H
#define GAME_FICAR_H

#include "game/players/PlayerObject.h"
#include "game/system/GameObjectType.h"

// Floor It: The player object of a boatcar (type 0x69).
// The file name is made up (the original's isn't known), as are the names.

class FICar : public GenericPlayer {
public:
    FICar(const GameObjectHandle& a_handle);
    virtual ~FICar();
    virtual bool Init(World* a_world, ObjectData* a_data);
    // 0x80201604
    virtual unsigned int GetType() { return GOT_FI_CAR; }
};

#endif
