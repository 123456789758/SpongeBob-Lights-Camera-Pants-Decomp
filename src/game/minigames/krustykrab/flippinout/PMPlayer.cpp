// Flippin' Out: A player's object (type 0x38): gets its think part (IThink_PM_Player) from its data.
// The file name is made up (the original's isn't known). The names are made up too.
#include "game/minigames/krustykrab/flippinout/PMPlayer.h"
#include "game/minigames/krustykrab/flippinout/IThink_PM_Player.h"
#include "engine/objects/GameObject.h"

// 0x80104C34
PMPlayer::PMPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x80104C7C
PMPlayer::~PMPlayer() {
}

// 0x80104CE4
bool PMPlayer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_PM_Player(this, a_data);
    return true;
}

// 0x80104D30
bool PMPlayer::Unload() {
    return GenericPlayer::Unload();
}

// 0x80104D50
void PMPlayer::OnLoaded() {
    GenericPlayer::OnLoaded();
}
