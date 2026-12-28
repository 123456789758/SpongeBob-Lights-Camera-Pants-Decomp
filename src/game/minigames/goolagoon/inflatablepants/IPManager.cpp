// Inflatable Pants: The manager object (type 0x60), whose think part (IThink_IP_Manager.cpp) runs
// the minigame.
// The file name is made up (the original's isn't known). The names are made up.

#include "game/minigames/goolagoon/inflatablepants/IPManager.h"
#include "game/players/IThinkPlayer.h"
#include "engine/objects/ScriptedObject.h"
#include "game/util/ObjectUtil.h"
#include "game/minigames/goolagoon/inflatablepants/IThink_IP_Manager.h"
#include "engine/world/World.h"

// 0x801B88D0
IPManager::IPManager(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x801B8918
IPManager::~IPManager() {
}

// 0x801B8980
bool IPManager::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_IP_Manager(this, a_data);
    return true;
}

// 0x801B89CC
bool IPManager::Unload() {
    return GameObject::Unload();
}

// 0x801B89EC
void IPManager::OnLoaded() {
    GameObject::OnLoaded();
}

// 0x801B8A0C
IThink_IP_Manager* IPManager::GetThink() const {
    return static_cast<IThink_IP_Manager*>(m_think);
}
