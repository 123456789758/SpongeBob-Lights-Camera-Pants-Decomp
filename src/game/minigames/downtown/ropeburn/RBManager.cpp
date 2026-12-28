// Rope Burn: the manager's object (type 0x5A), which gets IThink_RB_Manager as its think part.
// The file name is made up (the original's isn't known). The names are made up.

#include "game/minigames/downtown/ropeburn/RBManager.h"
#include "game/minigames/downtown/ropeburn/IThink_RB_Manager.h"
#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/world/World.h"
#include "game/system/GameObjectType.h"

// 0x801B54B8
RBManager::RBManager(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x801B5500
RBManager::~RBManager() {
}

// 0x801B5568
// Sets it up, with its think part
bool RBManager::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_RB_Manager(this, static_cast<IThink_RB_ManagerData*>(a_data));
    return true;
}

// 0x801B55B4
bool RBManager::Unload() {
    return GameObject::Unload();
}

// 0x801B55D4
void RBManager::OnLoaded() {
    GameObject::OnLoaded();
}

// 0x801B55F4
// Its type
unsigned int RBManager::GetType() {
    return GOT_RB_MANAGER;
}
