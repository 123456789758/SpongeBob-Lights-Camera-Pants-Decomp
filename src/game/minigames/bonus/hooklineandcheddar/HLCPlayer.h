#ifndef GAME_HLCPLAYER_H
#define GAME_HLCPLAYER_H

#include "engine/util/SharedString.h"
#include "game/players/PlayerObject.h"
#include "game/players/IThinkPlayer.h"
#include "game/minigames/bonus/hooklineandcheddar/HLCLine.h"
#include "game/system/GameObjectType.h"

// Hook, Line & Cheddar: The player object (type 0x86, HLCPlayer.cpp) and its settings. Its think
// part is IThinkHLCPlayer.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

// What the line game's player is made from
struct HLCPlayerData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_managerName;
    /* 0xC8 */ float m_treadTime;
    /* 0xCC */ float m_entryTreadTime;
    /* 0xD0 */ float m_waterDrag;
    /* 0xD4 */ float m_treadSinkSpeed;
    /* 0xD8 */ float m_treadFallDrag;
    /* 0xDC */ float m_swimAccel;
    /* 0xE0 */ float m_swimMaxSpeed;
    /* 0xE4 */ float m_maxFallSpeed;
    /* 0xE8 */ float m_fallAccel;
    /* 0xEC */ float m_fallSteerAccel;
    /* 0xF0 */ float m_fallSteerMaxSpeed;
    /* 0xF4 */ float unkF4;  // only copied to unkB0
    /* 0xF8 */ float m_loadDelay;
    /* 0xFC */ float m_chargeDelay;
    /* 0x100 */ const char* m_armBone;
    /* 0x104 */ const char* m_hitBone;
    /* 0x108 */ const char* m_pantsName;
    /* 0x10C */ float m_hookedPauseTime;
    /* 0x110 */ HLCLineRange m_wanderTime;
    /* 0x118 */ HLCLineRange m_cheeseTime;
    /* 0x120 */ HLCLineRange m_attackTime;
    /* 0x128 */ HLCLineRange m_reactionTime;
};

// The bones the minigame uses on a player
struct HLCPlayerBones {
    /* 0x00 */ String m_armBone;  // the stretching pants go on it
    /* 0x04 */ String m_hitBone;  // what sea mines have to touch
};

// The line game's player (type 0x86)
class HLCPlayer : public GenericPlayer {
public:
    HLCPlayer(const GameObjectHandle& a_handle);
    virtual ~HLCPlayer();
    virtual bool Init(World* world, ObjectData* data);
    virtual void OnLoaded();
    // 0x80276FA8
    virtual unsigned int GetType() {
        return GOT_HLC_PLAYER;
    }

    /* 0x80 */ String m_managerName;
    /* 0x84 */ float m_treadTime;       // how long one press treads water
    /* 0x88 */ float m_entryTreadTime;  // and how long on falling in
    /* 0x8C */ float m_waterDrag;        // sideways
    /* 0x90 */ float m_treadSinkSpeed;  // the least it sinks while treading water
    /* 0x94 */ float m_treadFallDrag;
    /* 0x98 */ float m_swimAccel;
    /* 0x9C */ float m_swimMaxSpeed;
    /* 0xA0 */ float m_maxFallSpeed;
    /* 0xA4 */ float m_fallAccel;
    // Steering while falling
    /* 0xA8 */ float m_fallSteerAccel;
    /* 0xAC */ float m_fallSteerMaxSpeed;
    /* 0xB0 */ float unkB0;          // loaded from the level, never read
    /* 0xB4 */ float m_loadDelay;    // from getting on a line until it can be loaded
    /* 0xB8 */ float m_chargeDelay;  // how long the button's held before it charges
    /* 0xBC */ HLCPlayerBones m_bones;
    /* 0xC4 */ String unkC4;        // never used
    /* 0xC8 */ String m_pantsName;  // the object that pulls it up when hooked
    /* 0xCC */ float m_hookedPauseTime;
    // How long the computer keeps to each choice (wandering, cheese, attacking)
    /* 0xD0 */ HLCLineRange m_aiModeTimes[3];
    /* 0xE8 */ HLCLineRange m_reactionTime;  // before the computer goes for cheese
};

#endif
