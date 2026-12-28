// The Bouncers: A team manager's object (type 0x68): takes the names of its object manager and
// squares from its data and gets its think part (IThink_TB_TeamManager).
// The file name is made up (the original's isn't known). The names are made up too.

#include "game/minigames/krustykrab/thebouncers/TBTeamManager.h"
#include "game/minigames/krustykrab/thebouncers/IThink_TB_TeamManager.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/objects/GameObject.h"
#include "game/minigames/krustykrab/thebouncers/IThink_TB_Player.h"

// 0x801DFD70
TBTeamManager::TBTeamManager(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0)
{
}

// 0x801DFDE8
TBTeamManager::~TBTeamManager()
{
}

// 0x801DFE6C
bool TBTeamManager::Init(World* a_world, ObjectData* a_data)
{
    ScriptedObject::Init(a_world, a_data);
    TBTeamManagerData* data = static_cast<TBTeamManagerData*>(a_data);
    m_objectManagerName = data->m_objectManagerName;
    m_squareGroupName = data->m_squareGroupName;
    m_sortBackwards = data->m_sortBackwards != 0;
    m_think = CreateIThink_TB_TeamManager(this, a_data);
    return true;
}

// 0x801DFEE4
void TBTeamManager::OnLoaded()
{
    GameObject::OnLoaded();
}
