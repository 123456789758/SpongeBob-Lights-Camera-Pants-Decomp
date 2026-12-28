// The file name is made up (the original's isn't known).
// The credits screen's object (type 0x8B), which makes the credits' mode part. The names are made
// up.

#include "game/menus/CreditsManager.h"
#include "game/menus/IThink_CreditsManager.h"
#include "engine/input/Gamepad.h"
#include "engine/sound/SoundManager.h"
#include "engine/world/World.h"
#include "game/system/SBZone.h"
#include "game/system/SBGameGroup.h"
#include "game/ui/widgets/TextWidget.h"
#include "game/ui/SBDisplayModule.h"
#include "game/rendering/Viewport.h"
#include "game/system/GameObjectType.h"

// 0x802A6E24
CreditsManager::CreditsManager(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x802A6E6C
CreditsManager::~CreditsManager() {
}

// 0x802A6ED4
bool CreditsManager::Init(World* a_world, ObjectData* a_data) {
    GameObject::Init(a_world, a_data);
    m_think = CreateIThink_CreditsManager(this, a_data);
    return true;
}

// 0x802A6F20
bool CreditsManager::Unload() {
    return GameObject::Unload();
}

// 0x802A6F40
void CreditsManager::OnLoaded() {
    GameObject::OnLoaded();
}

// 0x802A6F60
unsigned int CreditsManager::GetType() {
    return GOT_CREDITS_MANAGER;
}
