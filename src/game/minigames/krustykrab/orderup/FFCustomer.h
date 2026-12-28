#ifndef GAME_FFCUSTOMER_H
#define GAME_FFCUSTOMER_H

// Order Up: The customer's object, type 0x50 (FFCustomer.cpp).
// The file name is made up (the original's isn't known). The names are made up.

#include "engine/objects/GameObject.h"
#include "game/players/PlayerObject.h"

// Its think part is IThink_FF_Customer
class FFCustomer : public GenericPlayer {
public:
    FFCustomer(const GameObjectHandle& a_handle);
    virtual ~FFCustomer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
