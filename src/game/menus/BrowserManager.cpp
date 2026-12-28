// The file name is made up (the original's isn't known).
// The collection browser's object (type 0x88), which makes the browser's mode part (see
// IThinkBrowserManager.cpp). The names are made up.

#include "game/menus/BrowserManager.h"
#include "engine/world/World.h"
#include "game/minigames/bonus/lootscootin/IThink_LSPlayer.h"
#include "game/util/ObjectUtil.h"
#include "game/minigames/bonus/lootscootin/IThink_LS_Manager.h"
#include "game/menus/IThinkBrowserManager.h"
#include "game/ui/SBDisplayModule.h"
#include "game/system/GameObjectType.h"

// 0x802AA500
BrowserManager::BrowserManager(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x802AA548
BrowserManager::~BrowserManager() {
}

// 0x802AA5B0
bool BrowserManager::Init(World* a_world, ObjectData* a_data) {
    GameObject::Init(a_world, a_data);
    m_think = CreateIThinkBrowserManager(this, static_cast<BrowserManagerData*>(a_data));
    return true;
}

// 0x802AA5FC
bool BrowserManager::Unload() {
    return GameObject::Unload();
}

// 0x802AA61C
void BrowserManager::OnLoaded() {
    GameObject::OnLoaded();
}

// 0x802AA63C
unsigned int BrowserManager::GetType() {
    return GOT_BROWSER_MANAGER;
}
