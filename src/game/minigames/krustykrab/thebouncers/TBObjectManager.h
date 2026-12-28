#ifndef GAME_TBOBJECTMANAGER_H
#define GAME_TBOBJECTMANAGER_H

#include "engine/objects/ScriptedObject.h"
#include "engine/util/ObjectArray.h"
#include "game/system/GameObjectType.h"

// The Bouncers: The object manager's object (type 102), which spawns the thrown packages.
// TBObjectManager.cpp; its think part is in IThink_TB_ObjectManager.
// The names are made up.

struct TBObjectManagerData : public ScriptedObjectData {
    /* 0x78 */ const char* m_startName;   // where packages are thrown from
    /* 0x7C */ const char* m_finishName;  // where delivered ones fly to
    /* 0x80 */ const char* m_itemNames[3];  // barrel, sack, box
    /* 0x8C */ const char* m_failureTargetName;  // where missed ones fall
};

class TBObjectManager : public ScriptedObject {
public:
    TBObjectManager(const GameObjectHandle& a_handle);
    virtual ~TBObjectManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void OnLoaded();
    // 0x801D8210
    virtual unsigned int GetType() {
        return GOT_TB_OBJECT_MANAGER;
    }

    // Throws a new package of a kind (NULL if it's too soon or it can't be made)
    GameObject* SpawnObject(int a_kind);
    // Takes a package off the list of the flying ones
    void RemoveItem(const GameObjectHandle& a_item);
    // The next package to come down on the even squares (or the odd ones)
    GameObjectHandle FindNextItem(int a_isEven);
    int GetSpawnedObjectCount();

    /* 0x70 */ ObjectArray<GameObjectHandle> m_items;  // flying
    /* 0x80 */ String m_startName;
    /* 0x84 */ String m_finishName;
    /* 0x88 */ String m_itemNames[3];
    /* 0x94 */ String m_failureTargetName;
    // A hidden package of each kind, for working out its flight times
    /* 0x98 */ GameObjectHandle m_templates[3];
    // Per kind: how long since it was last thrown, and the least there has to be
    /* 0xA4 */ float m_spawnTimers[3];
    /* 0xB0 */ float m_spawnDelays[3];
};

#endif
