// Blistering Barnacles: the player object (type 0x35), which gets IThink_BlisteringBarnaclesPlayer
// as its think part.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/downtown/blisteringbarnacles/BlisteringBarnaclesPlayerObject.h"
#include "game/minigames/downtown/blisteringbarnacles/IThink_BlisteringBarnaclesPlayer.h"

// 0x800F4EB0
BlisteringBarnaclesPlayerObject::BlisteringBarnaclesPlayerObject(const GameObjectHandle& a_handle)
    : GenericPlayer(a_handle, 0) {
}

// 0x800F4EF8
BlisteringBarnaclesPlayerObject::~BlisteringBarnaclesPlayerObject() {
}

// 0x800F4F60
// Sets it up from its data, and gives it the think part that runs the player
bool BlisteringBarnaclesPlayerObject::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_BlisteringBarnaclesPlayer(this, a_data);
    return true;
}

// 0x800F4FAC
bool BlisteringBarnaclesPlayerObject::Unload() {
    return GenericPlayer::Unload();
}

// 0x800F4FCC
void BlisteringBarnaclesPlayerObject::OnLoaded() {
    GenericPlayer::OnLoaded();
}
