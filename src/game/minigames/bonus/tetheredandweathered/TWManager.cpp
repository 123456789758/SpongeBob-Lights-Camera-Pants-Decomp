// Tethered & Weathered: The manager's object (type 0x3C).
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/bonus/tetheredandweathered/TWManager.h"
#include "game/minigames/bonus/tetheredandweathered/IThink_TW_Manager.h"
#include "game/system/GameObjectType.h"

// 0x8011780C
TWManager::TWManager(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x80117854
TWManager::~TWManager() {}

// 0x801178BC
bool TWManager::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_TW_Manager(this, static_cast<TWManagerData*>(a_data));
    return true;
}

// 0x80117908
void TWManager::OnLoaded() {
    GameObject::OnLoaded();
}

// 0x80117928
unsigned int TWManager::GetType() {
    return GOT_TW_MANAGER;
}
