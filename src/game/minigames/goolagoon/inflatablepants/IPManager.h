#ifndef GAME_IPMANAGER_H
#define GAME_IPMANAGER_H

#include "engine/objects/ScriptedObject.h"
#include "game/system/GameObjectType.h"

class IThink_IP_Manager;

// Inflatable Pants: The manager object (type 0x60, IPManager.cpp).
// The file name is made up (the original's isn't known). The names are made up.

class IPManager : public ScriptedObject {
public:
    IPManager(const GameObjectHandle& a_handle);
    virtual ~IPManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x801B8A14
    virtual unsigned int GetType() {
        return GOT_IP_MANAGER;
    }
    IThink_IP_Manager* GetThink() const;
};

#endif
