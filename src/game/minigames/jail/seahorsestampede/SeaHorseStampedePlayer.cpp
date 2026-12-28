// Seahorse Stampede: The players' object (SeaHorseStampedePlayer), type
// GOT_SEA_HORSE_STAMPEDE_PLAYER, whose think part is IThink_SeaHorseStampede_Player
// (IThink_SeaHorseStampede_Player.cpp).
// The file name is made up (the original's isn't known), and so are the names in it.
#include "game/minigames/jail/seahorsestampede/SeaHorseStampedePlayer.h"
#include "game/minigames/jail/seahorsestampede/IThink_SeaHorseStampede_Player.h"
#include "engine/world/World.h"
#include "game/system/GameObjectType.h"

// 0x8029A67C
SeaHorseStampedePlayer::SeaHorseStampedePlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x8029A6C4
SeaHorseStampedePlayer::~SeaHorseStampedePlayer() {
}

// 0x8029A72C
// Also makes the think part from the data
bool SeaHorseStampedePlayer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_SeaHorseStampede_Player(this, reinterpret_cast<IThink_SeaHorseStampede_PlayerData*>(a_data));
    return true;
}

// 0x8029A778
bool SeaHorseStampedePlayer::Unload() {
    return GenericPlayer::Unload();
}

// 0x8029A798
void SeaHorseStampedePlayer::OnLoaded() {
    GenericPlayer::OnLoaded();
}

// 0x8029A7B8
unsigned int SeaHorseStampedePlayer::GetType() {
    return GOT_SEA_HORSE_STAMPEDE_PLAYER;
}
