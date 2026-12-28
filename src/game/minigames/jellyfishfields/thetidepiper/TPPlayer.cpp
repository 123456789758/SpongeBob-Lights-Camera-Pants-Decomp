// The Tide Piper: The players' object, which gets the think part (IThink_TP_Player.cpp).
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/jellyfishfields/thetidepiper/TPPlayer.h"
#include "game/minigames/jellyfishfields/thetidepiper/IThink_TP_Player.h"
#include "engine/world/World.h"
#include "engine/objects/GameObject.h"
#include "game/system/GameObjectType.h"

// 0x800E39AC
TPPlayer::TPPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x800E39F4
TPPlayer::~TPPlayer() {
}

// 0x800E3A5C
bool TPPlayer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_TP_Player(this, reinterpret_cast<IThink_TP_PlayerData*>(a_data));
    return true;
}

// 0x800E3AA8
bool TPPlayer::Unload() {
    return GenericPlayer::Unload();
}

// 0x800E3AC8
void TPPlayer::OnLoaded() {
    GenericPlayer::OnLoaded();
}

// 0x800E3AE8
unsigned int TPPlayer::GetType() {
    return GOT_TP_PLAYER;
}
