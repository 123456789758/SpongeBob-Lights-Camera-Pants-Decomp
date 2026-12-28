#ifndef GAME_TWKITEPLAYER_H
#define GAME_TWKITEPLAYER_H

#include "game/players/PlayerObject.h"
#include "game/players/IThinkPlayer.h"
#include "game/system/GameObjectType.h"

// Tethered & Weathered: The kite (type 0x3B, TWKitePlayer.cpp) and its object data.
// The file name is made up (the original's isn't known). The names are made up.

// The kite's object data
struct TWKitePlayerData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_managerName;
    /* 0xC8 */ int m_ropeNumber;
    /* 0xCC */ const char* m_ropeBoneName;
    /* 0xD0 */ const char* m_tailBoneName;
    /* 0xD4 */ int m_usesSandyKite;
    /* 0xD8 */ const char* m_sandyKiteBoneName;
};

// The kite's object: on a rope, paired with the runner of the same rope number
class TWKitePlayer : public GenericPlayer {
public:
    TWKitePlayer(const GameObjectHandle& a_handle);
    virtual ~TWKitePlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();  // finds the manager and its runner, and ties the rope on
    // 0x800F6138
    virtual unsigned int GetType() { return GOT_TW_KITE_PLAYER; }

    /* 0x80 */ String m_managerName;
    /* 0x84 */ int m_ropeNumber;        // of "OBJ_Rope0" or "OBJ_Rope1"
    /* 0x88 */ String m_ropeBoneName;   // where the rope's handle goes
    /* 0x8C */ String m_tailBoneName;
    /* 0x90 */ bool m_usesSandyKite;    // shows "OBJ_SandyKite" as the kite
    /* 0x94 */ String m_sandyKiteBoneName;
    /* 0x98 */ GameObjectHandle m_manager;
    /* 0x9C */ GameObjectHandle m_runner;
};

#endif
