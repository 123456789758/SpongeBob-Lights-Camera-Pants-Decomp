// Two Up: The manager object: it keeps the game's settings and gives itself the manager's think part
// (IThinkTUManager.cpp).
// The file name is made up (the original's isn't known), and so are the names in it.
#include "game/minigames/tiebreakers/twoup/TUManager.h"
#include "game/minigames/tiebreakers/twoup/IThinkTUManager.h"

// What the manager object is made from
struct TUManagerData : public ScriptedObjectData {
    /* 0x78 */ float m_pickTimeLimit;
    /* 0x7C */ float m_buttonWaitTime;
};

// 0x8026DA14
TUManager::TUManager(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0)
{
}

// 0x8026DA5C
TUManager::~TUManager()
{
}

// 0x8026DAC4
bool TUManager::Init(World* a_world, ObjectData* a_data)
{
    ScriptedObject::Init(a_world, a_data);
    TUManagerData* managerData = static_cast<TUManagerData*>(a_data);
    m_pickTimeLimit = managerData->m_pickTimeLimit;
    m_buttonWaitTime = managerData->m_buttonWaitTime;
    m_think = CreateIThinkTUManager(this, managerData);
    return true;
}

// 0x8026DB20
void TUManager::OnLoaded()
{
    GameObject::OnLoaded();
}
