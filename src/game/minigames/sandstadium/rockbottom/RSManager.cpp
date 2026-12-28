// Rock Bottom: The manager object: it gets its script and gives itself the manager's think part
// (IThink_RS_Manager.cpp).
// The file name is made up (the original's isn't known), and so are the names in it.
#include "game/minigames/sandstadium/rockbottom/RSManager.h"
#include "game/minigames/sandstadium/rockbottom/IThink_RS_Player.h"
#include "game/ui/SBHUDisplayModule.h"
#include "game/minigames/sandstadium/rockbottom/IThink_RS_Manager.h"
#include "engine/world/World.h"

// 0x80195774
RSManager::RSManager(const GameObjectHandle& a_handle) : GameObject(a_handle, 0)
{
}

// 0x801957D4
RSManager::~RSManager()
{
}

// 0x8019584C
// Gets its script and its think part
bool RSManager::Init(World* a_world, ObjectData* a_data)
{
    GameObject::Init(a_world, a_data);
    IThink_RS_ManagerData* managerData = static_cast<IThink_RS_ManagerData*>(a_data);
    if (managerData->m_scriptData != 0) {
        m_script = CreateIScript(this, managerData->m_scriptData, managerData->FindChunk(0xA0006));
    }
    m_think = CreateIThink_RS_Manager(this, managerData);
    return true;
}

// 0x801958DC
void RSManager::OnLoaded()
{
}
