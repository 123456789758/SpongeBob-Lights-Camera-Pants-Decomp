// Order Up: A team's manager object (type 0x4D): its think part is the manager (IThink_FF_Manager.cpp),
// and it gets a script part if its data names a script.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/krustykrab/orderup/FFManager.h"
#include "game/minigames/krustykrab/orderup/IThink_FF_Manager.h"
#include "engine/world/World.h"
#include "engine/world/Zone.h"
#include "game/system/GameObjectType.h"

// 0x80161B84
FFManager::FFManager(const GameObjectHandle& a_handle) : GameObject(a_handle, 0) {
}

// 0x80161BCC
FFManager::~FFManager() {
}

// 0x80161C34
bool FFManager::Init(World* a_world, ObjectData* a_data) {
    GameObject::Init(a_world, a_data);
    IThink_FF_ManagerData* data = static_cast<IThink_FF_ManagerData*>(a_data);
    if (data->m_script != 0) {
        m_script = CreateIScript(this, data->m_script, data->FindChunk(0xA0006));
    }
    m_think = CreateIThink_FF_Manager(this, data);
    return true;
}

// 0x80161CC4
bool FFManager::Unload() {
    return GameObject::Unload();
}

// 0x80161CE4
void FFManager::OnLoaded() {
    GameObject::OnLoaded();
}

// 0x80161D04
unsigned int FFManager::GetType() {
    return GOT_FF_MANAGER;
}
