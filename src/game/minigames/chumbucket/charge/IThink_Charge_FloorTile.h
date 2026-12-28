#ifndef GAME_ITHINK_CHARGE_FLOORTILE_H
#define GAME_ITHINK_CHARGE_FLOORTILE_H

#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"
#include "game/minigames/chumbucket/charge/IThink_Charge_Checkpoint.h"
#include "engine/macros.h"

// Charge!: the think part of a floor tile, which lights up while its three checkpoints are all
// one player's color ("Join 3 Spinners") (IThink_Charge_FloorTile.cpp).
// The file name is made up (the original's isn't known), and so are the names.

class gmMachine;

struct IThink_Charge_FloorTileData : public ScriptedObjectData {
    /* 0x78 */ const char* m_checkpointNames[3];
};

class IThink_Charge_FloorTile : public IThink {
public:
    // Inlined into the factory
    IThink_Charge_FloorTile() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0)
    {
        for (int i = 0; i < ARRAY_SIZE(m_checkpoints); i++) {
            Charge_SetHandle(m_checkpoints, i, 0);
        }
        m_ownerName[0] = 0;
    }
    virtual ~IThink_Charge_FloorTile();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();

    /* 0x28 */ const char* m_checkpointNames[3];
    /* 0x34 */ GameObjectHandle m_checkpoints[3];
    /* 0x40 */ char m_ownerName[0x10];  // the player it's lit for; empty when it's off
};

IThink_Charge_FloorTile* CreateIThink_Charge_FloorTile(GameObject* a_object, ObjectData* a_data);
// Empty: a floor tile has no script functions
void BindChargeFloorTileLib(gmMachine* a_machine);

#endif
