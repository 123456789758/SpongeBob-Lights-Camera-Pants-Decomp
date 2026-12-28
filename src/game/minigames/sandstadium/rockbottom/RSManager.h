#ifndef GAME_RSMANAGER_H
#define GAME_RSMANAGER_H

#include "engine/objects/GameObject.h"
#include "engine/util/SharedString.h"
#include "game/system/GameObjectType.h"

// Rock Bottom: The manager object, type GOT_RS_MANAGER (RSManager.cpp).
// The file name is made up (the original's isn't known). The names are made up; unknown members keep
// their offset names.

// The object the level places to run the music game
class RSManager : public GameObject {
public:
    RSManager(const GameObjectHandle& a_handle);
    virtual ~RSManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void OnLoaded();
    // 0x801958E0
    virtual unsigned int GetType() { return GOT_RS_MANAGER; }

    /* 0x70 */ String unk70;  // never used
};

#endif
