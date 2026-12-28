#ifndef GAME_TWGROUNDPLAYER_H
#define GAME_TWGROUNDPLAYER_H

#include "engine/objects/GameObject.h"
#include "engine/world/World.h"
#include "game/players/PlayerObject.h"
#include "game/players/IThinkPlayer.h"
#include "game/minigames/bonus/tetheredandweathered/IThink_TW_GroundPlayer.h"
#include "game/system/GameObjectType.h"

// Tethered & Weathered: The runner (type 0x3A, TWGroundPlayer.cpp), and a helper that moves
// a number towards a target.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

class IThink_TW_GroundPlayer;

// Moves *a_value towards a_target by at most a_step (true once it's there)
bool MoveTowards(float* a_value, float a_target, float a_step);

// The runner's object data
struct TWGroundPlayerData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_managerName;
    /* 0xC8 */ int m_ropeNumber;
    /* 0xCC */ const char* m_ropeBoneName;
    /* 0xD0 */ const char* m_carryBoneName;  // the bone the kite is carried on
    /* 0xD4 */ float m_speedBoostFactor;
    /* 0xD8 */ float m_pickUpPhase;  // how far into PickUpKite it has the kite
    /* 0xDC */ float m_launchPhase;  // how far into Launch the kite is let go
    /* 0xE0 */ float m_aiLowKiteHeight;
    /* 0xE4 */ float unkE4;          // only copied to unk560
    /* 0xE8 */ float unkE8;          // only copied to unk564
    /* 0xEC */ float m_aiJumpClamMinHeight;
    /* 0xF0 */ float m_aiJumpClamMaxHeight;
    /* 0xF4 */ float m_aiJumpTumbleweedDistance;
    /* 0xF8 */ float m_aiClamMinX;
    /* 0xFC */ float m_aiClamMaxX;
};

// The runner's object: on a rope, paired with the kite of the same rope number
class TWGroundPlayer : public GenericPlayer {
public:
    TWGroundPlayer(const GameObjectHandle& a_handle);
    virtual ~TWGroundPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();  // finds the manager and its kite, and sets up the rope
    // 0x800FD4C4
    virtual unsigned int GetType() { return GOT_TW_GROUND_PLAYER; }

    /* 0x80 */ String m_managerName;
    /* 0x84 */ int m_ropeNumber;        // of "OBJ_Rope0" or "OBJ_Rope1"
    /* 0x88 */ String m_ropeBoneName;   // where the rope's handle goes
    /* 0x8C */ String m_carryBoneName;
    /* 0x90 */ GameObjectHandle m_manager;
    /* 0x94 */ GameObjectHandle m_kite;
};

#endif
