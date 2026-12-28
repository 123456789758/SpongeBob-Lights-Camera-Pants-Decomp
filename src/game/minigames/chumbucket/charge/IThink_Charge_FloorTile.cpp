// Charge!: the think part of a floor tile: it watches its three checkpoints, and calls its
// script's OnActivate and OnDeactivate as all three turn one player's color, and as they stop being so.
// The file name is made up (the original's isn't known), and so are the names.
#include "game/minigames/chumbucket/charge/IThink_Charge_FloorTile.h"
#include "game/minigames/chumbucket/charge/IThink_Charge_Checkpoint.h"
#include "game/system/Inventory.h"
#include "game/system/SBZone.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/World.h"
#include "engine/memory/EngineHeap.h"
#include "game/system/CallScriptFunction.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include "gmCallScript.h"

// 0x802B7A3C
IThink_Charge_FloorTile::~IThink_Charge_FloorTile()
{
}

// 0x802B7AA4
IThink_Charge_FloorTile* CreateIThink_Charge_FloorTile(GameObject* a_object, ObjectData* a_data)
{
    IThink_Charge_FloorTile* part = (IThink_Charge_FloorTile*)MemAlloc(sizeof(IThink_Charge_FloorTile), 0);
    new (part) IThink_Charge_FloorTile;
    part->SetOwner(a_object);
    IThink_Charge_FloorTileData* data = static_cast<IThink_Charge_FloorTileData*>(a_data);
    part->m_checkpointNames[0] = data->m_checkpointNames[0];
    part->m_checkpointNames[1] = data->m_checkpointNames[1];
    part->m_checkpointNames[2] = data->m_checkpointNames[2];
    BindChargeFloorTileLib(g_scriptMachine);
    return part;
}

// 0x802B7B98
void IThink_Charge_FloorTile::Release()
{
    this->~IThink_Charge_FloorTile();
    MemFree(this);
}

// 0x802B7BDC
bool IThink_Charge_FloorTile::Activate()
{
    for (int i = 0; i < ARRAY_SIZE(m_checkpoints); i++) {
        GameObject* checkpoint = IComponent::m_owner->m_world->FindObject(m_checkpointNames[i]);
        if (checkpoint->GetType() == GOT_CHARGE_CHECKPOINT) {
            m_checkpoints[i] = checkpoint;
            Charge_AddFloorTile(checkpoint->m_think, IComponent::m_owner);
        }
    }
    return true;
}

// 0x802B7C7C
void IThink_Charge_FloorTile::Update(float a_dt)
{
    if (m_ownerName[0] == 0) {
        char name[0x10];
        GameObject* first = GetObject(m_checkpoints[0]);
        if (first != 0) {
            IThink* part = first->m_think;
            if (*Charge_GetCheckpointOwner(part) != 0) {
                strcpy(name, Charge_GetCheckpointOwner(part));
                GameObject* second = GetObject(m_checkpoints[1]);
                if (second != 0 && strcmp(name, Charge_GetCheckpointOwner(second->m_think)) == 0) {
                    GameObject* third = GetObject(m_checkpoints[2]);
                    if (third != 0 && strcmp(name, Charge_GetCheckpointOwner(third->m_think)) == 0) {
                        strcpy(m_ownerName, name);
                        GameObject* object = IComponent::m_owner;
                        IScript* script = object->m_script;
                        if (script != 0) {
                            if (gmCallScript::BeginObject("OnActivate", &script->m_table,
                                                          script->GetUserObject())) {
                                gmCallScript::Thread()->m_user = (int)object;
                                gmCallScript::AddParamString(m_ownerName);
                                gmCallScript::End();
                            }
                        }
                    }
                }
            }
        }
    } else {
        char name[0x10];
        bool isHeld = false;
        GameObject* first = GetObject(m_checkpoints[0]);
        if (first != 0) {
            IThink* part = first->m_think;
            if (*Charge_GetCheckpointOwner(part) != 0) {
                strcpy(name, Charge_GetCheckpointOwner(part));
                GameObject* second = GetObject(m_checkpoints[1]);
                if (second != 0 && strcmp(name, Charge_GetCheckpointOwner(second->m_think)) == 0) {
                    GameObject* third = GetObject(m_checkpoints[2]);
                    if (third != 0 && strcmp(name, Charge_GetCheckpointOwner(third->m_think)) == 0) {
                        isHeld = true;
                    }
                }
            }
        }
        if (!isHeld) {
            m_ownerName[0] = 0;
            GameObject* object = IComponent::m_owner;
            IScript* script = object->m_script;
            if (script != 0) {
                if (gmCallScript::BeginObject("OnDeactivate", &script->m_table, script->GetUserObject())) {
                    gmCallScript::Thread()->m_user = (int)object;
                    gmCallScript::End();
                }
            }
        }
    }
}

// 0x802B8338
void BindChargeFloorTileLib(gmMachine* a_machine)
{
}
