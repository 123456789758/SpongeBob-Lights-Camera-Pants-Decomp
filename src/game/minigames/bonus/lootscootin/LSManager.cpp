// Loot Scootin': The manager's object (type 0x83): it gives itself the manager's think part
// (IThink_LS_Manager.cpp) and has it find the ship. The file name is made up (the original's isn't
// known). The names are made up.
#include "game/movies/OpeningMoviesScreen.h"
#include "game/minigames/bonus/lootscootin/LSManager.h"
#include "game/minigames/bonus/lootscootin/IThink_LS_Manager.h"
#include "game/minigames/bonus/lootscootin/IThink_LSPlayer.h"
#include "game/system/SBZone.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJBot.h"
#include "engine/input/Gamepad.h"
#include "engine/world/World.h"

inline Vector3::Vector3() {}

// 0x8028B908
LSManager::LSManager(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0)
{
}

// 0x8028B950
LSManager::~LSManager()
{
}

// 0x8028B9B8
bool LSManager::Init(World* a_world, ObjectData* a_data)
{
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_LS_Manager(this, static_cast<LSManagerData*>(a_data));
    return true;
}

// 0x8028BA04
bool LSManager::Unload()
{
    return GameObject::Unload();
}

// 0x8028BA24
void LSManager::OnLoaded()
{
    GameObject::OnLoaded();
}

// 0x8028BA44
void LSManager::AddToUpdateLists()
{
    GameObject::AddToUpdateLists();
    GetThink()->SetUpShip();
}

// 0x8028BA7C
IThink_LS_Manager* LSManager::GetThink() const
{
    return static_cast<IThink_LS_Manager*>(m_think);
}
