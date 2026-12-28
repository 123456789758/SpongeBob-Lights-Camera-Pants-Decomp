// Jellyfish Swish: The jellyfish manager's object (type 0x7D), which makes its script part and the
// manager's think part (see IThink_Yoink_Manager.cpp).
// The file name is made up (the original's isn't known). The names are made up.

#include "game/minigames/jellyfishfields/jellyfishswish/YoinkManager.h"
#include "game/minigames/jellyfishfields/jellyfishswish/IThink_Yoink_Manager.h"
#include "game/minigames/jellyfishfields/jellyfishswish/IThink_YoinkPlayer.h"
#include "game/system/GameObjectType.h"

// 0x80248828
YoinkManager::YoinkManager(const GameObjectHandle& a_handle) : GameObject(a_handle, 0) {
}

// 0x80248870
YoinkManager::~YoinkManager() {
}

// 0x802488D8
bool YoinkManager::Init(World* a_world, ObjectData* a_data) {
    GameObject::Init(a_world, a_data);
    Yoink_ManagerData* data = static_cast<Yoink_ManagerData*>(a_data);
    if (data->m_scriptData != 0) {
        m_script = CreateIScript(this, data->m_scriptData, data->FindChunk(0xA0006));
    }
    m_think = CreateIThink_Yoink_Manager(this, data);
    return true;
}

// 0x80248968
bool YoinkManager::Unload() {
    return GameObject::Unload();
}

// 0x80248988
void YoinkManager::OnLoaded() {
    GameObject::OnLoaded();
}

// 0x802489A8
unsigned int YoinkManager::GetType() {
    return GOT_YOINK_MANAGER;
}
