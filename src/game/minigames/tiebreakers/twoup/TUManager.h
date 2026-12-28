#ifndef GAME_TUMANAGER_H
#define GAME_TUMANAGER_H

#include "engine/objects/ScriptedObject.h"
#include "game/system/GameObjectType.h"

// Two Up: The manager object (TUManager.cpp).
// The file name is made up (the original's isn't known), and so are the names.

struct ObjectData;
class World;

// The object the level places to run the game, type GOT_TU_MANAGER; its think part is IThinkTUManager
class TUManager : public ScriptedObject {
public:
    TUManager(const GameObjectHandle& a_handle);
    virtual ~TUManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void OnLoaded();
    // 0x8026DB40
    virtual unsigned int GetType() { return GOT_TU_MANAGER; }

    /* 0x70 */ float m_pickTimeLimit;   // seconds to press the button in
    /* 0x74 */ float m_buttonWaitTime;  // seconds a round's result waits for a button
};

#endif
