// Charge!: the think part of the turntable: it spins at the speed the scripts set
// (Charge_SetTurntableSpeed) and swings round whoever's on it.
// The file name is made up (the original's isn't known). The name after gmf is real (script), the
// rest made up.
#include "game/minigames/chumbucket/charge/IThink_Charge_Turntable.h"
#include "game/minigames/chumbucket/charge/ChargeMatrix.h"
#include "game/movies/WidgetFlashEffect.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/world/World.h"
#include "engine/math/MatrixUtil.h"
#include "engine/memory/EngineHeap.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include <math.h>
#include <new>

extern "C" RwFrame* RwFrameTransform(RwFrame* a_frame, const RwMatrixTag* a_matrix, int a_combine);

// Takes a_position into a_matrix's space
static inline void TransformPoint(Vector3* a_position, const RwMatrixTag& a_matrix)
{
    float x = a_matrix.pos.x + (a_position->x * a_matrix.right.x + a_position->y * a_matrix.up.x +
                                a_position->z * a_matrix.at.x);
    float y = a_matrix.pos.y + (a_position->x * a_matrix.right.y + a_position->y * a_matrix.up.y +
                                a_position->z * a_matrix.at.y);
    float z = a_matrix.pos.z + (a_position->x * a_matrix.right.z + a_position->y * a_matrix.up.z +
                                a_position->z * a_matrix.at.z);
    a_position->x = x;
    a_position->y = y;
    a_position->z = z;
}

// 0x802B603C
IThink_Charge_Turntable::~IThink_Charge_Turntable()
{
}

// 0x802B60A4
IThink_Charge_Turntable* CreateIThink_Charge_Turntable(GameObject* a_object, ObjectData* a_data)
{
    IThink_Charge_Turntable* part = new (MemAlloc(sizeof(IThink_Charge_Turntable), 0)) IThink_Charge_Turntable;
    part->SetOwner(a_object);
    IThink_Charge_TurntableData* data = static_cast<IThink_Charge_TurntableData*>(a_data);
    part->m_radius = data->m_radius;
    part->m_targetSpeed = 0.017453292f * data->m_speed;
    BindChargeTurntableLib(g_scriptMachine);
    return part;
}

// 0x802B616C
void IThink_Charge_Turntable::Release()
{
    this->~IThink_Charge_Turntable();
    MemFree(this);
}

// 0x802B61B0
bool IThink_Charge_Turntable::Activate()
{
    return true;
}

// 0x802B61B8
void IThink_Charge_Turntable::Update(float a_dt)
{
    GameObject* object = IComponent::m_owner;
    m_speed *= 0.99f;
    m_speed += 0.01f * m_targetSpeed;
    Vector3 position(object->GetMatrix().pos);
    m_angle += m_speed * a_dt;
    m_angle = fmod(m_angle, 6.29f);
    RenderMatrix matrix;
    Charge_SetRotationY(&matrix, m_angle);
    matrix.SetPosition(position);
    RwFrameTransform(object->m_frame, &matrix.m_matrix, 0);
}

// 0x802B634C
extern "C" void Charge_CarryOnTurntable(IThink* a_part, GameObject* a_object, float a_dt)
{
    IThink_Charge_Turntable* turntable = static_cast<IThink_Charge_Turntable*>(a_part);
    const RwMatrixTag& table = turntable->IComponent::m_owner->GetMatrix();
    Vector3 center(table.pos);
    Matrix matrix = a_object->GetMatrix();
    Vector3 position(matrix.pos);
    Vector3 move(position.x, position.y, position.z);
    position -= center;
    if (sqrtf(position.LengthSquared()) < turntable->m_radius) {
        RenderMatrix turn;
        Charge_SetRotationY(&turn, turntable->m_speed * a_dt);
        TransformPoint(&position, turn.m_matrix);
        position += center;
        MatrixPrepend(&matrix, &turn.m_matrix);
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(a_object->m_frame, &matrix, 0);
        IMoveBiPed* mover = static_cast<IMoveBiPed*>(a_object->m_move);
        move = position - move;
        mover->MoveBy(&move, false);
    }
}

static inline IThink_Charge_Turntable* GetTurntable(GameObject* a_object)
{
    if (a_object == 0) {
        return 0;
    }
    if (a_object->GetType() != GOT_CHARGE_TURNTABLE) {
        return 0;
    }
    return static_cast<IThink_Charge_Turntable*>(a_object->m_think);
}

// 0x802B66FC
int gmfCharge_SetTurntableSpeed(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    IThink_Charge_Turntable* part = GetTurntable((GameObject*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(speed, 0);
    part->m_targetSpeed = 0.017453292f * speed;
    return GM_OK;
}

// 0x802B6814
void BindChargeTurntableLib(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_charge_TurntableLib, ARRAY_SIZE(s_charge_TurntableLib));
}

gmFunctionEntry s_charge_TurntableLib[] = {
    {"Charge_SetTurntableSpeed", gmfCharge_SetTurntableSpeed},
};
