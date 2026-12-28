// Rock, Paper, Scissors: The player object: it keeps the manager's name and gives itself the player's
// think part (IThinkRPSPlayer.cpp).
// The file name is made up (the original's isn't known), and so are the names in it.

#include "game/minigames/tiebreakers/rockpaperscissors/RPSPlayer.h"
#include "game/players/PlayerObject.h"
#include "game/minigames/tiebreakers/rockpaperscissors/IThinkRPSPlayer.h"
#include "game/system/SBGameGroup.h"
#include "engine/world/World.h"

// 0x8021ADE4
RPSPlayer::RPSPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x8021AE44
RPSPlayer::~RPSPlayer() {
}

// 0x8021AEBC
bool RPSPlayer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    RPSPlayerData* playerData = static_cast<RPSPlayerData*>(a_data);
    m_managerName = playerData->m_managerName;
    m_botStrikeBeat = playerData->m_botStrikeBeat;
    m_think = CreateIThinkRPSPlayer(this, a_data);
    return true;
}

// 0x8021AF1C
void RPSPlayer::OnLoaded() {
    GenericPlayer::OnLoaded();
}
