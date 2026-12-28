#ifndef GAME_RPSMANAGER_H
#define GAME_RPSMANAGER_H

#include "engine/objects/ScriptedObject.h"
#include "game/system/GameObjectType.h"

// Rock, Paper, Scissors: The manager object (RPSManager.cpp).
// The file name is made up (the original's isn't known), and so are the names.

// What the manager object is made from
struct RPSManagerData : public ScriptedObjectData {
    /* 0x78 */ int m_roundCounts[2];
    /* 0x80 */ float m_beatLength;
    /* 0x84 */ float m_strikeStartBeat;
    /* 0x88 */ float m_strikeEndBeat;
};

// The object the level places to run the game, type GOT_RPS_MANAGER
class RPSManager : public ScriptedObject {
public:
    RPSManager(const GameObjectHandle& a_handle);
    virtual ~RPSManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void OnLoaded();
    // 0x8021ADCC
    virtual unsigned int GetType() { return GOT_RPS_MANAGER; }

    // A stage is the best of this many rounds: [1] for the profile's last group of games, else [0]
    /* 0x70 */ int m_roundCounts[2];
    /* 0x78 */ float m_beatLength;       // seconds a countdown beat lasts
    // When a hand may be struck, in beats
    /* 0x7C */ float m_strikeStartBeat;
    /* 0x80 */ float m_strikeEndBeat;
};

#endif
