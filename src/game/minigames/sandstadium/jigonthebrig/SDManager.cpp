// Jig on the Brig: The object the manager's think part runs on, Squilliam (see IThink_SD_Manager.cpp).
// The file name is made up (the original's isn't known), and so are the names.

#include "game/minigames/sandstadium/jigonthebrig/SDManager.h"
#include "game/minigames/sandstadium/jigonthebrig/IThink_SD_Manager.h"
#include "game/minigames/sandstadium/jigonthebrig/IThink_SD_Player.h"
#include "engine/objects/GameObject.h"
#include "engine/sound/SoundManager.h"
#include "game/ui/SBHUDisplayModule.h"
#include "game/system/GameObjectType.h"

// 0x80253858
SDManager::SDManager(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x802538A0
SDManager::~SDManager() {
}

// 0x80253908
bool SDManager::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_SD_Manager(this, a_data);
    return true;
}

// 0x80253954
bool SDManager::Unload() {
    return GenericPlayer::Unload();
}

// 0x80253974
void SDManager::OnLoaded() {
    GenericPlayer::OnLoaded();
}

// 0x80253994
unsigned int SDManager::GetType() {
    return GOT_SD_MANAGER;
}
