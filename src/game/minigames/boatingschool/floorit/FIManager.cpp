// Floor It: The race's manager object (type 0x6D), which is given its script and the manager's
// think part.
// The file name is made up (the original's isn't known), as are the names.

#include "game/minigames/boatingschool/floorit/FIManager.h"
#include "game/minigames/boatingschool/floorit/IThink_FI_Manager.h"
#include "engine/objects/GameObject.h"
#include "game/camera/CameraTrack.h"
#include "game/players/StartPosition.h"  // unused here, but the object has its -1 constant
#include "game/system/GameObjectType.h"

// 0x802101E0
FIManager::FIManager(const GameObjectHandle& a_handle) : GameObject(a_handle, 0) {
}

// 0x80210228
FIManager::~FIManager() {
}

// 0x80210290
bool FIManager::Init(World* a_world, ObjectData* a_data) {
    GameObject::Init(a_world, a_data);
    IThink_FI_ManagerData* managerData = static_cast<IThink_FI_ManagerData*>(a_data);
    if (managerData->m_scriptData != 0) {
        m_script = CreateIScript(this, managerData->m_scriptData, managerData->FindChunk(0xA0006));
    }
    m_think = CreateIThink_FI_Manager(this, managerData);
    return true;
}

// 0x80210320
bool FIManager::Unload() {
    return GameObject::Unload();
}

// 0x80210340
void FIManager::OnLoaded() {
    GameObject::OnLoaded();
}

// 0x80210360
unsigned int FIManager::GetType() {
    return GOT_FI_MANAGER;
}
