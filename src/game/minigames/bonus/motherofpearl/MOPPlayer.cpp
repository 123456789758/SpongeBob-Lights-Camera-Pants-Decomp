// Mother of Pearl: The player object (type 0x7E), which makes the player's think part (see
// IThink_MOP_Player.cpp).
// The file name is made up (the original's isn't known). The names are made up.

#include "game/minigames/bonus/motherofpearl/MOPPlayer.h"
#include "game/minigames/bonus/motherofpearl/IThink_MOP_Player.h"
#include "engine/input/Gamepad.h"
#include "engine/camera/FollowCameraMode.h"
#include "game/system/GameObjectType.h"

// 0x80243F34
MOPPlayer::MOPPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x80243F7C
MOPPlayer::~MOPPlayer() {
}

// 0x80243FE4
bool MOPPlayer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_MOP_Player(this, static_cast<MOP_PlayerData*>(static_cast<void*>(a_data)));
    return true;
}

// 0x80244030
bool MOPPlayer::Unload() {
    return GenericPlayer::Unload();
}

// 0x80244050
void MOPPlayer::OnLoaded() {
    GenericPlayer::OnLoaded();
}

// 0x80244070
unsigned int MOPPlayer::GetType() {
    return GOT_MOP_PLAYER;
}
