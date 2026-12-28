// Pedal of Honor: The player object (type 98), which is given the player's think part.
// The file name is made up (the original's isn't known), as are the names.

#include "game/minigames/boatingschool/pedalofhonor/PHPlayer.h"
#include "engine/objects/GameObject.h"
#include "game/players/PlayerObject.h"
#include "game/minigames/boatingschool/pedalofhonor/IThink_PH_Player.h"
#include "game/rendering/BlobShadows.h"
#include "engine/world/Zone.h"

// 0x801D1CF4
PHPlayer::PHPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x801D1D3C
PHPlayer::~PHPlayer() {
}

// 0x801D1DA4
bool PHPlayer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_PH_Player(this, a_data);
    return true;
}

// 0x801D1DF0
bool PHPlayer::Unload() {
    return GenericPlayer::Unload();
}

// 0x801D1E10
void PHPlayer::OnLoaded() {
    GenericPlayer::OnLoaded();
}
