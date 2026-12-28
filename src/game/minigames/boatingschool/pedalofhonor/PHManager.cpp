// Pedal of Honor: The ramp manager object (type 99), which is given its script and the ramp
// manager's think part.
// The file name is made up (the original's isn't known), as are the names.

#include "game/minigames/boatingschool/pedalofhonor/PHManager.h"
#include "game/minigames/boatingschool/pedalofhonor/IThink_PH_Manager.h"
#include "engine/objects/GameObject.h"
#include "game/minigames/boatingschool/pedalofhonor/IThink_PH_Player.h"
#include "game/rendering/BlobShadows.h"
#include "engine/world/Zone.h"

// 0x801D1B5C
PHManager::PHManager(const GameObjectHandle& a_handle) : GameObject(a_handle, 0) {
}

// 0x801D1BA4
PHManager::~PHManager() {
}

// 0x801D1C0C
bool PHManager::Init(World* a_world, ObjectData* a_data) {
    GameObject::Init(a_world, a_data);
    IThink_PH_ManagerData* managerData = static_cast<IThink_PH_ManagerData*>(a_data);
    if (managerData->m_scriptData != 0) {
        m_script = CreateIScript(this, managerData->m_scriptData, a_data->FindChunk(0xA0006));
    }
    m_think = CreateIThink_PH_Manager(this, a_data);
    return true;
}

// 0x801D1C9C
bool PHManager::Unload() {
    return GameObject::Unload();
}

// 0x801D1CBC
void PHManager::OnLoaded() {
    GameObject::OnLoaded();
}
