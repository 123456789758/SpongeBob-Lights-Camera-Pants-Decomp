#ifndef GAME_ITHINK_CHARGE_CHECKPOINT_H
#define GAME_ITHINK_CHARGE_CHECKPOINT_H

#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"
#include "game/objects/IThink_AnimControl.h"
#include "gmThread.h"
#include "gmMachine.h"

// Charge!: the think part of a checkpoint (a "Spinner" on screen), which a player zaps to their
// color and which then spins until the charge runs out, and its script functions
// (IThink_Charge_Checkpoint.cpp).
// The file name is made up (the original's isn't known). The names after gmf are real (scripts),
// the rest made up.

struct IThink_Charge_CheckpointData : public ScriptedObjectData {
    /* 0x78 */ const char* m_animSetName;
    /* 0x7C */ float m_drainRate;  // charge lost a second
    /* 0x80 */ float m_spinSpeed;  // degrees a second, at full charge
};

// Makes slot a_index of the handles a handle to a_object
inline void Charge_SetHandle(GameObjectHandle* a_handles, int a_index, GameObject* a_object)
{
    a_handles[a_index] = a_object;
}

class IThink_Charge_Checkpoint : public IThink_AnimControl {
public:
    IThink_Charge_Checkpoint();
    virtual ~IThink_Charge_Checkpoint();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();

    /* 0x1A0 */ float m_drainRate;
    /* 0x1A4 */ float m_charge;     // 0 to 1
    /* 0x1A8 */ float m_spinSpeed;  // radians a second
    /* 0x1AC */ float m_angle;
    /* 0x1B0 */ char m_ownerName[0x10];  // the player who charged it; empty when it has no charge
    /* 0x1C0 */ GameObjectHandle m_floorTiles[6];  // the floor tiles it's a corner of
};

IThink_Charge_Checkpoint* CreateIThink_Charge_Checkpoint(GameObject* a_object, ObjectData* a_data);
// Gives the checkpoint a full charge, for a_player
void Charge_TakeCheckpoint(IThink* a_part, GameObject* a_player);
void Charge_AddFloorTile(IThink* a_part, GameObject* a_floorTile);
const char* Charge_GetCheckpointOwner(IThink* a_part);
void BindChargeCheckpointLib(gmMachine* a_machine);

// Named after their script functions (real); the gmf prefix is made up
int gmfCharge_IsPartOfActiveGrid(gmThread* a_thread);
int gmfCharge_GetCheckpointCharge(gmThread* a_thread);

extern gmFunctionEntry s_charge_CheckpointLib[2];

#endif
