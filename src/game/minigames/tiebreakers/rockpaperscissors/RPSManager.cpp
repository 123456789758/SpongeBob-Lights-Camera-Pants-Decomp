// Rock, Paper, Scissors: The manager object: it keeps the game's settings and gives itself the
// manager's think part (IThinkRPSManager.cpp).
// The file name is made up (the original's isn't known), and so are the names in it.

#include "game/minigames/tiebreakers/rockpaperscissors/RPSManager.h"
#include "game/minigames/tiebreakers/rockpaperscissors/IThinkRPSManager.h"
#include "engine/objects/ScriptedObject.h"
#include "game/minigames/tiebreakers/rockpaperscissors/IThinkRPSPlayer.h"
#include "game/system/SBGameGroup.h"
#include "engine/world/World.h"

// 0x8021AC88
RPSManager::RPSManager(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x8021ACD0
RPSManager::~RPSManager() {
}

// 0x8021AD38
bool RPSManager::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    RPSManagerData* managerData = static_cast<RPSManagerData*>(a_data);
    m_beatLength = managerData->m_beatLength;
    m_strikeStartBeat = managerData->m_strikeStartBeat;
    m_strikeEndBeat = managerData->m_strikeEndBeat;
    memcpy(m_roundCounts, managerData->m_roundCounts, sizeof(m_roundCounts));
    m_think = CreateIThinkRPSManager(this, a_data);
    return true;
}

// 0x8021ADAC
void RPSManager::OnLoaded() {
    GameObject::OnLoaded();
}
