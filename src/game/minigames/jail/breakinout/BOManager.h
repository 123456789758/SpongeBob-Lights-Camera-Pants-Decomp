#ifndef GAME_BOMANAGER_H
#define GAME_BOMANAGER_H

#include "engine/objects/ScriptedObject.h"
#include "game/system/GameObjectType.h"

// Breakin' Out: the manager's object (BOManager.cpp).
// The names are made up.

class IThink_BO_Manager;

// The manager (type 0x72)
class BOManager : public ScriptedObject {
public:
    BOManager(const GameObjectHandle& a_handle);
    virtual ~BOManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    IThink_BO_Manager* GetThink();
    // Each adds the object to its list, or takes it out
    void RegisterWatchlight(const GameObjectHandle& a_handle, bool a_add);
    void RegisterSpringpad(const GameObjectHandle& a_handle, bool a_add);
    void RegisterInmate(const GameObjectHandle& a_handle, bool a_add);
    void RegisterRope(const GameObjectHandle& a_handle, bool a_add);
    // 0x802263D8
    virtual unsigned int GetType() { return GOT_BO_MANAGER; }

    /* 0x70 */ Array<GameObjectHandle> m_watchlights;
    /* 0x80 */ Array<GameObjectHandle> m_springpads;
    /* 0x90 */ Array<GameObjectHandle> m_inmates;
    /* 0xA0 */ Array<GameObjectHandle> m_ropes;  // the sheet ropes (OBJ_rope01...)
};

#endif
