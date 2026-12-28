// Jig on the Brig: The object a dancer's think part runs on (see IThink_SD_Player.cpp).
// The file name is made up (the original's isn't known), and so are the names.

#include "game/minigames/sandstadium/jigonthebrig/SDPlayer.h"
#include "game/minigames/sandstadium/jigonthebrig/IThink_SD_Player.h"
#include "engine/objects/GameObject.h"
#include "engine/sound/SoundManager.h"
#include "game/ui/SBHUDisplayModule.h"
#include "game/system/GameObjectType.h"

// 0x802539AC
SDPlayer::SDPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x802539F4
SDPlayer::~SDPlayer() {
}

// 0x80253A5C
bool SDPlayer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_SD_Player(this, a_data);
    return true;
}

// 0x80253AA8
bool SDPlayer::Unload() {
    return GenericPlayer::Unload();
}

// 0x80253AC8
void SDPlayer::OnLoaded() {
    GenericPlayer::OnLoaded();
}

// 0x80253AE8
unsigned int SDPlayer::GetType() {
    return GOT_SD_PLAYER;
}
