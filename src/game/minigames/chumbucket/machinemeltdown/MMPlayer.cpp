// Machine Meltdown: the player object, whose think part is IThink_MM_Player.
// The file and class names are made up (the originals aren't known).
#include "game/minigames/chumbucket/machinemeltdown/MMPlayer.h"
#include "game/minigames/chumbucket/machinemeltdown/IThink_MM_Player.h"

// 0x80125664
MMPlayer::MMPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x801256AC
MMPlayer::~MMPlayer() {
}

// 0x80125714
bool MMPlayer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_MM_Player(this, a_data);
    return true;
}

// 0x80125760
bool MMPlayer::Unload() {
    return GenericPlayer::Unload();
}

// 0x80125780
void MMPlayer::OnLoaded() {
    GenericPlayer::OnLoaded();
}
