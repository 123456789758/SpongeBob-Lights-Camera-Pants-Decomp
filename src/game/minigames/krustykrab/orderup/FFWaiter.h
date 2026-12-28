#ifndef GAME_FFWAITER_H
#define GAME_FFWAITER_H

// Order Up: The waiter's object, type 0x4C (FFWaiter.cpp).
// The file name is made up (the original's isn't known). The names are made up.

#include "engine/objects/GameObject.h"
#include "game/players/PlayerObject.h"

// Its think part is IThink_FF_Waiter
class FFWaiter : public GenericPlayer {
public:
    FFWaiter(const GameObjectHandle& a_handle);
    virtual ~FFWaiter();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
