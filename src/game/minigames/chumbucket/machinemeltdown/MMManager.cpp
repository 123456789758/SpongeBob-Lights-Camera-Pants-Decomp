// Machine Meltdown: the manager object, whose think part is IThink_MM_Manager.
// The file and class names are made up (the originals aren't known).
#include "game/minigames/chumbucket/machinemeltdown/MMManager.h"
#include "game/minigames/chumbucket/machinemeltdown/IThink_MM_Manager.h"
#include "engine/input/Gamepad.h"
#include "engine/world/World.h"
#include "game/system/GameObjectType.h"

// 0x8016B314
MMManager::MMManager(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x8016B35C
MMManager::~MMManager() {
}

// 0x8016B3C4
bool MMManager::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_MM_Manager(this, a_data);
    return true;
}

// 0x8016B410
bool MMManager::Unload() {
    return GameObject::Unload();
}

// 0x8016B430
void MMManager::OnLoaded() {
    GameObject::OnLoaded();
}

// 0x8016B450
unsigned int MMManager::GetType() {
    return GOT_MM_MANAGER;
}
