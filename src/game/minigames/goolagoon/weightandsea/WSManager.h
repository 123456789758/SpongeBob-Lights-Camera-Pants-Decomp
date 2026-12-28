#ifndef GAME_WSMANAGER_H
#define GAME_WSMANAGER_H

#include "engine/objects/GameObject.h"
#include "game/system/GameObjectType.h"

// Weight & Sea: The manager's object (WSManager.cpp). The file name and the names in it are made up.

class WSManager : public GameObject {
public:
    WSManager(const GameObjectHandle& a_handle);
    virtual ~WSManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x8019D778
    virtual unsigned int GetType() { return GOT_WS_MANAGER; }
};

#endif
