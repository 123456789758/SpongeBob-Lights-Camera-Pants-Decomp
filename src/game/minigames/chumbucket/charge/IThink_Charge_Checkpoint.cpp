// Charge!: the think part of a checkpoint: it spins while it has charge, calls its script's
// OnGoneFlat when that runs out, and tells the scripts whether it's part of an active grid (one of
// its floor tiles is lit) and how much charge is left.
// The file name is made up (the original's isn't known). The names after gmf are real (scripts),
// the rest made up.
#include "game/minigames/chumbucket/charge/IThink_Charge_Checkpoint.h"
#include "game/minigames/chumbucket/charge/ChargeMatrix.h"
#include "game/minigames/chumbucket/charge/IThink_Charge_FloorTile.h"
#include "game/minigames/chumbucket/charge/IThink_Charge_Turntable.h"
#include "game/UnlockIds.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/memory/EngineHeap.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include "gmCallScript.h"

extern "C" RwFrame* RwFrameTransform(RwFrame* a_frame, const RwMatrixTag* a_matrix, int a_combine);

// 0x802B6AFC
IThink_Charge_Checkpoint::~IThink_Charge_Checkpoint()
{
}

IThink_Charge_Checkpoint::IThink_Charge_Checkpoint()
{
    m_drainRate = 0.0f;
    m_charge = 0.0f;
    m_spinSpeed = 0.0f;
    m_angle = 0.0f;
    m_ownerName[0] = 0;
    for (int i = 0; i < ARRAY_SIZE(m_floorTiles); i++) {
        Charge_SetHandle(m_floorTiles, i, 0);
    }
    m_animController.m_setupCallback = NameAnimControlAnims;
    m_animController.m_eventCallback = OnAnimControlEvent;
    m_animController.m_owner = (AnimControllerOwner*)this;
    m_animController.Reset();
}

// 0x802B6B64
IThink_Charge_Checkpoint* CreateIThink_Charge_Checkpoint(GameObject* a_object, ObjectData* a_data)
{
    IThink_Charge_Checkpoint* part =
        static_cast<IThink_Charge_Checkpoint*>(MemAlloc(sizeof(IThink_Charge_Checkpoint), 0));
    new (part) IThink_Charge_Checkpoint;
    part->SetOwner(a_object);
    IThink_Charge_CheckpointData* data = static_cast<IThink_Charge_CheckpointData*>(a_data);
    part->m_drainRate = data->m_drainRate;
    part->m_spinSpeed = 0.017453292f * data->m_spinSpeed;
    LoadAnimControlData(part, a_data);
    BindChargeCheckpointLib(g_scriptMachine);
    return part;
}

// 0x802B6C8C
void IThink_Charge_Checkpoint::Release()
{
    this->~IThink_Charge_Checkpoint();
    MemFree(this);
}

// 0x802B6CD0
bool IThink_Charge_Checkpoint::Activate()
{
    IThink_AnimControl::Activate();
    return true;
}

// 0x802B6CF4
void IThink_Charge_Checkpoint::Update(float a_dt)
{
    if (m_charge > 0.000001f) {
        GameObject* object = IComponent::m_owner;
        m_angle += a_dt * (m_spinSpeed * m_charge);
        m_angle = fmod(m_angle, 6.29f);
        Vector3 position(object->m_frame->modelling.pos);
        RenderMatrix matrix;
        Charge_SetRotationY(&matrix, m_angle);
        matrix.m_matrix.pos.x = position.x;
        matrix.m_matrix.pos.y = position.y;
        matrix.m_matrix.pos.z = position.z;
        matrix.m_matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(object->m_frame, &matrix.m_matrix, 0);
        m_weight1 = 1.0f - m_charge;
        m_weight2 = m_charge;
        m_charge -= m_drainRate * a_dt;
        if (m_charge <= 0.000001f) {
            m_charge = 0.0f;
            m_ownerName[0] = 0;
            m_weight1 = 1.0f;
            m_weight2 = -1.0f;
            IScript* script = object->m_script;
            if (script != 0) {
                if (gmCallScript::BeginObject("OnGoneFlat", &script->m_table, script->GetUserObject())) {
                    gmCallScript::Thread()->m_user = (int)object;
                    gmCallScript::End();
                }
            }
        }
    }
    IThink_AnimControl::Update(a_dt);
}

// 0x802B70D8
void Charge_TakeCheckpoint(IThink* a_part, GameObject* a_player)
{
    IThink_Charge_Checkpoint* checkpoint = static_cast<IThink_Charge_Checkpoint*>(a_part);
    checkpoint->m_charge = 1.0f;
#if AVOID_UB
    // a longer name would overflow m_ownerName, and then the copies the floor tiles make of it
    strncpy(checkpoint->m_ownerName, a_player->m_name.m_chars, ARRAY_SIZE(checkpoint->m_ownerName) - 1);
    checkpoint->m_ownerName[ARRAY_SIZE(checkpoint->m_ownerName) - 1] = 0;
#else
    strcpy(checkpoint->m_ownerName, a_player->m_name.m_chars);
#endif
}

// 0x802B7108
void Charge_AddFloorTile(IThink* a_part, GameObject* a_floorTile)
{
    int i;
    IThink_Charge_Checkpoint* checkpoint = static_cast<IThink_Charge_Checkpoint*>(a_part);
    for (i = 0; i < ARRAY_SIZE(checkpoint->m_floorTiles); i++) {
        if (GetObject(checkpoint->m_floorTiles[i]) == 0) {
            checkpoint->m_floorTiles[i] = a_floorTile;
            return;
        }
    }
}

// 0x802B7220
const char* Charge_GetCheckpointOwner(IThink* a_part)
{
    return static_cast<IThink_Charge_Checkpoint*>(a_part)->m_ownerName;
}

static inline IThink_Charge_Checkpoint* GetCheckpoint(GameObject* a_object)
{
    if (a_object == 0) {
        return 0;
    }
    if (a_object->GetType() != GOT_CHARGE_CHECKPOINT) {
        return 0;
    }
    return static_cast<IThink_Charge_Checkpoint*>(a_object->m_think);
}

// 0x802B7228
int gmfCharge_IsPartOfActiveGrid(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(0);
    IThink_Charge_Checkpoint* part = GetCheckpoint((GameObject*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    for (int i = 0; i < ARRAY_SIZE(part->m_floorTiles); i++) {
        GameObject* floorTile = GetObject(part->m_floorTiles[i]);
        if (floorTile != 0 &&
            static_cast<IThink_Charge_FloorTile*>(floorTile->m_think)->m_ownerName[0] != 0) {
            a_thread->PushInt(1);
            return GM_OK;
        }
    }
    a_thread->PushInt(0);
    return GM_OK;
}

// 0x802B7398
int gmfCharge_GetCheckpointCharge(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(0);
    IThink_Charge_Checkpoint* part = GetCheckpoint((GameObject*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (part->m_ownerName[0] != 0) {
        a_thread->PushFloat(part->m_charge);
    } else {
        a_thread->PushFloat(0.0f);
    }
    return GM_OK;
}

// 0x802B74BC
void BindChargeCheckpointLib(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_charge_CheckpointLib, ARRAY_SIZE(s_charge_CheckpointLib));
}

gmFunctionEntry s_charge_CheckpointLib[] = {
    {"Charge_IsPartOfActiveGrid", gmfCharge_IsPartOfActiveGrid},
    {"Charge_GetCheckpointCharge", gmfCharge_GetCheckpointCharge},
};
