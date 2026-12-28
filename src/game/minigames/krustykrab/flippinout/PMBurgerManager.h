#ifndef GAME_PMBURGERMANAGER_H
#define GAME_PMBURGERMANAGER_H

#include "engine/objects/GameObject.h"
#include "game/system/GameObjectType.h"

// Flippin' Out: The burger manager's object (type 0x39). PMBurgerManager.cpp; its think part is in
// IThink_PM_BurgerManager.
// The names are made up.

class PMBurgerManager : public GameObject {
public:
    PMBurgerManager(const GameObjectHandle& a_handle);
    virtual ~PMBurgerManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x80104C1C
    virtual unsigned int GetType() { return GOT_PM_BURGER_MANAGER; }
};

#endif
