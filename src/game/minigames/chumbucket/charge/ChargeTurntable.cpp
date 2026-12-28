// Charge!: the turntable's object (type 0x8F), which gets the turntable's think part.
// The file name is made up (the original's isn't known), and so are the names.
#include "game/minigames/chumbucket/charge/ChargeTurntable.h"
#include "game/minigames/chumbucket/charge/IThink_Charge_Turntable.h"
#include "engine/world/World.h"

// 0x802B69A8
ChargeTurntable::ChargeTurntable(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0)
{
}

// 0x802B69F0
ChargeTurntable::~ChargeTurntable()
{
}

// 0x802B6A58
bool ChargeTurntable::Init(World* a_world, ObjectData* a_data)
{
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_Charge_Turntable(this, a_data);
    return true;
}

// 0x802B6AA4
bool ChargeTurntable::Unload()
{
    return GameObject::Unload();
}

// 0x802B6AC4
void ChargeTurntable::OnLoaded()
{
    GameObject::OnLoaded();
}
