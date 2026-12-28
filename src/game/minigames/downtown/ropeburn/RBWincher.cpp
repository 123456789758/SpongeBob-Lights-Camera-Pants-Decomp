// Rope Burn: the wincher's player object (type 0x58), which gets IThink_RB_Wincher as its think
// part.
// The file name is made up (the original's isn't known). The names are made up.

#include "game/minigames/downtown/ropeburn/RBWincher.h"
#include "game/minigames/downtown/ropeburn/IThink_RB_Wincher.h"
#include "game/players/PlayerObject.h"
#include "game/rendering/Viewport.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "game/system/GameObjectType.h"

// 0x801B2488
RBWincher::RBWincher(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x801B24D0
RBWincher::~RBWincher() {
}

// 0x801B2538
// Sets it up, with its think part
bool RBWincher::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_RB_Wincher(this, reinterpret_cast<IThink_RB_WincherData*>(a_data));
    return true;
}

// 0x801B2584
bool RBWincher::Unload() {
    return GenericPlayer::Unload();
}

// 0x801B25A4
void RBWincher::OnLoaded() {
    GenericPlayer::OnLoaded();
}

// 0x801B25C4
// Its type
unsigned int RBWincher::GetType() {
    return GOT_RB_WINCHER;
}
