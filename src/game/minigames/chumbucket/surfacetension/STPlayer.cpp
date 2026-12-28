// Surface Tension: The player object, which gets the player's think part (IThink_ST_Player.cpp).
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/chumbucket/surfacetension/STPlayer.h"
#include "game/minigames/chumbucket/surfacetension/IThink_ST_Player.h"
#include "engine/world/World.h"

// 0x8012773C
STPlayer::STPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x80127784
STPlayer::~STPlayer() {
}

// 0x801277EC
bool STPlayer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_ST_Player(this, (IThink_ST_PlayerData*)a_data);
    return true;
}

// 0x80127838
bool STPlayer::Unload() {
    return GenericPlayer::Unload();
}

// 0x80127858
void STPlayer::OnLoaded() {
    GenericPlayer::OnLoaded();
}
