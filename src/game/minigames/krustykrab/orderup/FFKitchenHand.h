#ifndef GAME_FFKITCHENHAND_H
#define GAME_FFKITCHENHAND_H

// Order Up: The cook's object (the scripts' kitchen hand), type 0x46 (FFKitchenHand.cpp).
// The file name is made up (the original's isn't known). The names are made up.

#include "engine/objects/GameObject.h"
#include "game/players/PlayerObject.h"

// Its think part is IThink_FF_KitchenHand
class FFKitchenHand : public GenericPlayer {
public:
    FFKitchenHand(const GameObjectHandle& a_handle);
    virtual ~FFKitchenHand();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
