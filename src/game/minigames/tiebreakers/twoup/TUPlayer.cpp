// Two Up: The player object: it keeps the manager's name and gives itself the player's think part
// (IThinkTUPlayer.cpp).
// The file name is made up (the original's isn't known), and so are the names in it.

#include "game/minigames/tiebreakers/twoup/TUPlayer.h"
#include "game/minigames/tiebreakers/twoup/IThinkTUPlayer.h"
#include "game/system/SBGameGroup.h"
#include "engine/input/Gamepad.h"
#include "engine/world/World.h"
#include "game/system/GameObjectType.h"

// 0x80269F9C
TUPlayer::TUPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x80269FFC
TUPlayer::~TUPlayer() {
}

// 0x8026A074
bool TUPlayer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    TUPlayerData* playerData = reinterpret_cast<TUPlayerData*>(a_data);
    m_managerName = playerData->m_managerName;
    m_think = CreateIThinkTUPlayer(this, playerData);
    return true;
}

// 0x8026A0CC
void TUPlayer::OnLoaded() {
    GenericPlayer::OnLoaded();
}

// 0x8026A0EC
unsigned int TUPlayer::GetType() {
    return GOT_TU_PLAYER;
}
