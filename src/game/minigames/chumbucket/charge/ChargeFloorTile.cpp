// Charge!: a floor tile's object (type 0x91), which gets the floor tile's think part.
// The file name is made up (the original's isn't known), and so are the names.
#include "game/minigames/chumbucket/charge/ChargeFloorTile.h"
#include "game/minigames/chumbucket/charge/IThink_Charge_FloorTile.h"
#include "game/system/SBZone.h"
#include "engine/world/World.h"

// 0x802B78E8
ChargeFloorTile::ChargeFloorTile(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0)
{
}

// 0x802B7930
ChargeFloorTile::~ChargeFloorTile()
{
}

// 0x802B7998
bool ChargeFloorTile::Init(World* a_world, ObjectData* a_data)
{
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_Charge_FloorTile(this, a_data);
    return true;
}

// 0x802B79E4
bool ChargeFloorTile::Unload()
{
    return GameObject::Unload();
}

// 0x802B7A04
void ChargeFloorTile::OnLoaded()
{
    GameObject::OnLoaded();
}
