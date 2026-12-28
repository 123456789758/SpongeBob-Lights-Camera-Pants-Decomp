// Jellyfish Jamboree: The manager's object. It makes the manager's think part for itself
// (IThink_JJ_Manager.cpp).
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJManager.h"
#include "game/menus/FrontEndScreen.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Jellyfish.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Manager.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Player.h"
#include "engine/world/World.h"
#include "game/system/GameObjectType.h"

// 0x8017BA64
JJManager::JJManager(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x8017BAAC
JJManager::~JJManager() {
}

// 0x8017BB14
bool JJManager::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_JJ_Manager(this, a_data);
    return true;
}

// 0x8017BB60
bool JJManager::Unload() {
    return GameObject::Unload();
}

// 0x8017BB80
void JJManager::OnLoaded() {
    GameObject::OnLoaded();
}

// 0x8017BBA0
IThink_JJ_Manager* JJ_GetManagerThink(GameObject* a_object) {
    return static_cast<IThink_JJ_Manager*>(a_object->m_think);
}

// 0x8017BBA8
unsigned int JJManager::GetType() {
    return GOT_JJ_MANAGER;
}
