// Breakin' Out: the players' object: it makes their think part (IThink_BO_Player.cpp).
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/jail/breakinout/BOPlayer.h"
#include "game/minigames/jail/breakinout/IThink_BO_Player.h"

// 0x802263E0
BOPlayer::BOPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x80226428
BOPlayer::~BOPlayer() {
}

// 0x80226490
bool BOPlayer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_BO_Player(this, a_data);
    return true;
}

// 0x802264DC
bool BOPlayer::Unload() {
    return GenericPlayer::Unload();
}

// 0x802264FC
void BOPlayer::OnLoaded() {
    GenericPlayer::OnLoaded();
}

// 0x8022651C
// The animations' strides are set here
void BOPlayer::AddToUpdateLists() {
    GameObject::AddToUpdateLists();
    GetThink()->SetAnimationStrides();
}

// 0x80226554
IThink_BO_Player* BOPlayer::GetThink() {
    return static_cast<IThink_BO_Player*>(m_think);
}
