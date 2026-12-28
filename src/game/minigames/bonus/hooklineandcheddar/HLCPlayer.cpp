// Hook, Line & Cheddar: The player object (type 0x86), which makes the player's think part (see
// IThinkHLCPlayer.cpp).
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/bonus/hooklineandcheddar/IThinkHLCPlayer.h"
#include "game/minigames/bonus/hooklineandcheddar/HLCPlayer.h"
#include "game/effects/FxP2P.h"

// 0x80276CE4
HLCPlayer::HLCPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x80276DA4
HLCPlayer::~HLCPlayer() {
}

// 0x80276E54
bool HLCPlayer::Init(World* world, ObjectData* data) {
    HLCPlayerData* playerData = static_cast<HLCPlayerData*>(data);
    PlayerObject::Init(world, data);
    m_managerName = playerData->m_managerName;
    m_treadTime = playerData->m_treadTime;
    m_entryTreadTime = playerData->m_entryTreadTime;
    m_waterDrag = playerData->m_waterDrag;
    m_treadSinkSpeed = playerData->m_treadSinkSpeed;
    m_treadFallDrag = playerData->m_treadFallDrag;
    m_swimAccel = playerData->m_swimAccel;
    m_swimMaxSpeed = playerData->m_swimMaxSpeed;
    m_maxFallSpeed = playerData->m_maxFallSpeed;
    m_fallAccel = playerData->m_fallAccel;
    m_fallSteerAccel = playerData->m_fallSteerAccel;
    m_fallSteerMaxSpeed = playerData->m_fallSteerMaxSpeed;
    unkB0 = playerData->unkF4;
    m_loadDelay = playerData->m_loadDelay;
    m_chargeDelay = playerData->m_chargeDelay;
    m_bones.m_armBone = playerData->m_armBone;
    m_bones.m_hitBone = playerData->m_hitBone;
    m_pantsName = playerData->m_pantsName;
    m_hookedPauseTime = playerData->m_hookedPauseTime;
    m_aiModeTimes[0] = playerData->m_wanderTime;
    m_aiModeTimes[1] = playerData->m_cheeseTime;
    m_aiModeTimes[2] = playerData->m_attackTime;
    m_reactionTime = playerData->m_reactionTime;
    m_think = CreateIThinkHLCPlayer(this, data);
    return true;
}

// 0x80276F88
void HLCPlayer::OnLoaded() {
    GenericPlayer::OnLoaded();
}
