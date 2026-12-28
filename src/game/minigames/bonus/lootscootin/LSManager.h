#ifndef GAME_LSMANAGER_H
#define GAME_LSMANAGER_H

// Loot Scootin': The manager's object (type 0x83, LSManager.cpp), which the manager's think part
// (IThink_LS_Manager.cpp) runs on. The file name is made up (the original's isn't known). The names
// are made up; unknown things keep their address names.

#include "engine/objects/ScriptedObject.h"
#include "game/system/GameObjectType.h"

class IThink_LS_Manager;

class LSManager : public ScriptedObject {
public:
    LSManager(const GameObjectHandle& a_handle);
    virtual ~LSManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual void AddToUpdateLists();
    // 0x8028BA84
    virtual unsigned int GetType() { return GOT_LS_MANAGER; }

    IThink_LS_Manager* GetThink() const;
};

#endif
