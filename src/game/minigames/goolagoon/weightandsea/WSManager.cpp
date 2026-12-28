// Weight & Sea: The manager's object, which is given its script and the manager's think part. The
// file name and the names in it are made up.

#include "game/minigames/goolagoon/weightandsea/WSManager.h"
#include "game/players/IThinkPlayer.h"
#include "game/util/ObjectUtil.h"
#include "game/minigames/goolagoon/weightandsea/IThink_WS_Manager.h"
#include "engine/objects/GameObject.h"

// 0x8019D5F8
WSManager::WSManager(const GameObjectHandle& a_handle) : GameObject(a_handle, 0)
{
}

// 0x8019D640
WSManager::~WSManager()
{
}

// 0x8019D6A8
// Sets it up and gives it its think part
bool WSManager::Init(World* a_world, ObjectData* a_data)
{
    GameObject::Init(a_world, a_data);
    PartData* script = static_cast<IThink_WS_ManagerData*>(a_data)->m_scriptData;
    if (script != 0) {
        m_script = CreateIScript(this, script, a_data->FindChunk(0xA0006));
    }
    m_think = CreateIThink_WS_Manager(this, a_data);
    return true;
}

// 0x8019D738
bool WSManager::Unload()
{
    return GameObject::Unload();
}

// 0x8019D758
void WSManager::OnLoaded()
{
    GameObject::OnLoaded();
}
