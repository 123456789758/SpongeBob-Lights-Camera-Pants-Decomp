// Surf Resc-Goo: The player's object, which is given the player's think part. The file name and the
// names in it are made up.

#include "game/minigames/goolagoon/surfrescgoo/SRPlayer.h"
#include "game/minigames/goolagoon/surfrescgoo/IThink_SR_Player.h"
#include "game/players/PlayerObject.h"
#include "game/system/SBZone.h"
#include "game/rendering/Viewport.h"
#include "engine/input/Gamepad.h"
#include "game/system/GameObjectType.h"

// 0x802137A4
SRPlayer::SRPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x802137EC
SRPlayer::~SRPlayer() {
}

// 0x80213854
// Sets it up and gives it its think part
bool SRPlayer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_SR_Player(this, reinterpret_cast<IThink_SR_PlayerData*>(a_data));
    return true;
}

// 0x802138A0
bool SRPlayer::Unload() {
    return GenericPlayer::Unload();
}

// 0x802138C0
void SRPlayer::OnLoaded() {
    GenericPlayer::OnLoaded();
}

// 0x802138E0
unsigned int SRPlayer::GetType() {
    return GOT_SR_PLAYER;
}
