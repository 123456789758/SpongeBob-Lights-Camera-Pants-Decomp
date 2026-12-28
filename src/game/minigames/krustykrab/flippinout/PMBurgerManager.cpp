// Flippin' Out: The burger manager's object (type 0x39): gets its script and its think part
// (IThink_PM_BurgerManager) from its data.
// The file name is made up (the original's isn't known). The names are made up too.
#include "game/minigames/krustykrab/flippinout/PMBurgerManager.h"
#include "game/minigames/krustykrab/flippinout/IThink_PM_BurgerManager.h"
#include "engine/objects/GameObject.h"

// 0x80104A9C
PMBurgerManager::PMBurgerManager(const GameObjectHandle& a_handle) : GameObject(a_handle, 0) {
}

// 0x80104AE4
PMBurgerManager::~PMBurgerManager() {
}

// 0x80104B4C
bool PMBurgerManager::Init(World* a_world, ObjectData* a_data) {
    PMBurgerManagerData* data = static_cast<PMBurgerManagerData*>(a_data);
    GameObject::Init(a_world, a_data);
    if (data->m_scriptData != 0) {
        m_script = CreateIScript(this, data->m_scriptData, data->FindChunk(0xA0006));
    }
    m_think = CreateIThink_PM_BurgerManager(this, a_data);
    return true;
}

// 0x80104BDC
bool PMBurgerManager::Unload() {
    return GameObject::Unload();
}

// 0x80104BFC
void PMBurgerManager::OnLoaded() {
    GameObject::OnLoaded();
}
