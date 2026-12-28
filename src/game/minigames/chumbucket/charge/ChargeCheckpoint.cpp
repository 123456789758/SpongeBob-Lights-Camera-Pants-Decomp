// Charge!: a checkpoint's object (type 0x90), which gets the checkpoint's think part.
// The file name is made up (the original's isn't known), and so are the names.
#include "game/minigames/chumbucket/charge/ChargeCheckpoint.h"
#include "game/minigames/chumbucket/charge/IThink_Charge_Checkpoint.h"
#include "engine/world/World.h"

// 0x802B6858
ChargeCheckpoint::ChargeCheckpoint(const GameObjectHandle& a_handle, int a_type)
    : AnimControlObject(a_handle, a_type)
{
}

// 0x802B689C
ChargeCheckpoint::~ChargeCheckpoint()
{
}

// 0x802B6904
bool ChargeCheckpoint::Init(World* a_world, ObjectData* a_data)
{
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_Charge_Checkpoint(this, a_data);
    return true;
}

// 0x802B6950
bool ChargeCheckpoint::Unload()
{
    return AnimControlObject::Unload();
}

// 0x802B6970
void ChargeCheckpoint::OnLoaded()
{
    AnimControlObject::OnLoaded();
}
