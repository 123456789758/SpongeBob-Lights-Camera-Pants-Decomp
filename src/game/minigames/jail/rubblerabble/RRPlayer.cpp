// Rubble Rabble: The players' object (RRPlayer), type GOT_RR_PLAYER: a player's object whose
// think part is IThink_RR_Player (IThink_RR_Player.cpp), made from its data.
// The file name is made up (the original's isn't known), and so are the names in it.
#include "game/minigames/jail/rubblerabble/RRPlayer.h"
#include "game/minigames/jail/rubblerabble/IThink_RR_Player.h"
#include "game/system/GameObjectType.h"

// 0x8011B588
RRPlayer::RRPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x8011B5D0
RRPlayer::~RRPlayer() {}

// 0x8011B638
// Also makes the think part from the data
bool RRPlayer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_RR_Player(this, a_data);
    return true;
}

// 0x8011B684
bool RRPlayer::Unload() {
    return GenericPlayer::Unload();
}

// 0x8011B6A4
void RRPlayer::OnLoaded() {
    GenericPlayer::OnLoaded();
}

// 0x8011B6C4
unsigned int RRPlayer::GetType() {
    return GOT_RR_PLAYER;
}
