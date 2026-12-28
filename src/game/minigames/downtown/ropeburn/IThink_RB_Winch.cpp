// Rope Burn: the winch's rope: turns the winch object, sways the rope and draws it with a rope
// effect (FxP2P).
// The file name is made up (the original's isn't known). The RB_Winch_ names are real (scripts),
// the rest made up.

#include "game/minigames/downtown/ropeburn/IThink_RB_Winch.h"
#include "engine/objects/parts/IMoveFrame.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "game/effects/FxP2P.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/files/ResourceSystem.h"
#include "engine/physics/Transform.h"
#include "engine/math/MatrixUtil.h"
#include "engine/memory/EngineHeap.h"
#include "game/system/GameObjectType.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "engine/macros.h"
#include "engine/math/MatrixHelpers.h"
#include <math.h>
#include <new>

extern "C" {
RwFrame* RwFrameTransform(RwFrame* a_frame, const RwMatrixTag* a_matrix, int a_combine);
}

// FxP2P.cpp
extern signed char g_p2pStateFlag;

inline Vector3::Vector3() {}

// 0x8019023C
IThink_RB_Winch::~IThink_RB_Winch()
{
}

// 0x801902A4
IThink_RB_Winch* CreateIThink_RB_Winch(GameObject* a_object, RBWinchData* a_data)
{
    IThink_RB_Winch* winch = new (MemAlloc(sizeof(IThink_RB_Winch), 0)) IThink_RB_Winch;
    winch->SetOwner(a_object);
    winch->m_ropeLength = a_data->m_ropeLength;
    winch->m_effectName = a_data->m_effectName;
    winch->m_topSpeed = a_data->m_topSpeed;
    winch->m_acceleration = a_data->m_acceleration;
    winch->m_winchRadius = a_data->m_winchRadius;
    winch->m_swayAmount = a_data->m_swayAmount;
    winch->m_swaySpeed = a_data->m_swaySpeed;
    winch->m_ropeOffset = a_data->m_ropeOffset;
    BindRBWinchLib(g_scriptMachine);
    return winch;
}

// 0x801903D8
void IThink_RB_Winch::Release()
{
}

// 0x801903DC
bool IThink_RB_Winch::Activate()
{
    if (m_effectName != 0) {
        ResourceFile* resource = FindResource(m_effectName);
        if (resource != 0) {
            m_effect = static_cast<FxP2P*>(resource->GetData());
        }
    }
    return true;
}

// 0x80190428
void IThink_RB_Winch::Deactivate()
{
    m_effect = 0;
}

// 0x80190434
void RB_DrawRope(IRender* a_render)
{
    IThink_RB_Winch* winch = static_cast<IThink_RB_Winch*>(a_render->IComponent::m_owner->m_think);
    if (winch->m_effect == 0) {
        return;
    }
    Vector3 top;
    winch->GetRopePosition(&top);
    // Two units of rope at a time, down from the winch; below the first piece only near the climber
    bool first = true;
    top.x -= winch->m_ropeOffset;
    Vector3 bottom = top;
    bottom.y -= 2.0f;
    float length = winch->m_ropeLength;
    g_p2pStateFlag = -1;
    while (length > 0.0f) {
        if (first) {
            winch->m_effect->m_textureOffset = winch->m_scroll;
            winch->m_effect->SetStart(reinterpret_cast<const RwV3d*>(&bottom));
            winch->m_effect->SetEnd(reinterpret_cast<const RwV3d*>(&top));
            winch->m_effect->Update(0.001f);
            winch->m_effect->Draw();
            first = false;
        } else if (fabsf(top.y - winch->m_climberPosition.y) < winch->m_ropeVisibleLength ||
                   fabsf(bottom.y - winch->m_climberPosition.y) < winch->m_ropeVisibleLength) {
            Vector3 pieceTop = top;
            Vector3 pieceBottom = bottom;
            pieceTop.x += winch->m_ropeOffset;
            pieceBottom.x += winch->m_ropeOffset;
            winch->m_effect->m_textureOffset = winch->m_scroll;
            winch->m_effect->SetStart(reinterpret_cast<const RwV3d*>(&pieceBottom));
            winch->m_effect->SetEnd(reinterpret_cast<const RwV3d*>(&pieceTop));
            winch->m_effect->Update(0.001f);
            winch->m_effect->Draw();
        }
        length -= 2.0f;
        top.y = bottom.y;
        bottom.y -= 2.0f;
    }
    g_p2pStateFlag = 0;
}

// 0x80190648
void IThink_RB_Winch::Update(float a_dt)
{
    m_scroll = -(m_speed * a_dt - m_scroll);
    m_scroll = fmod(m_scroll, 1.0f);
    if (m_scroll < 0.0f) {
        m_scroll += 1.0f;
    }
    if (fabsf(m_targetSpeed - m_speed) > 0.000001f) {
        if (m_targetSpeed > m_speed) {
            m_speed = m_acceleration * a_dt + m_speed;
            if (m_speed > m_targetSpeed) {
                m_speed = m_targetSpeed;
            }
        } else {
            m_speed = -(m_acceleration * a_dt - m_speed);
            if (m_speed < m_targetSpeed) {
                m_speed = m_targetSpeed;
            }
        }
    }
    GameObject* object = IComponent::m_owner;
    Matrix matrix = object->m_frame->modelling;
    Vector3 scale;
    MatrixGetScale(&matrix, &scale);
    Vector3 position(matrix.pos);
    float spin = m_speed * a_dt / (scale.z * m_winchRadius);
    m_winchAngle -= spin;
    m_winchAngle = fmod(m_winchAngle, 6.29f);
    SetIdentity(matrix);
    TurnAboutX(matrix, m_winchAngle);
    ScaleAxes(matrix, scale);
    matrix.pos.x = position.x;
    matrix.pos.y = position.y;
    matrix.pos.z = position.z;
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(object->m_frame, &matrix, 0);
    m_swayAngle += spin * m_swaySpeed;
    m_swayAngle = fmod(m_swayAngle, 6.29f);
}

// 0x801909F8
void IThink_RB_Winch::GetRopePosition(Vector3* a_out)
{
    GameObject* object = IComponent::m_owner;
    *a_out = object->m_frame->modelling.pos;
    Vector3 scale;
    MatrixGetScale(&object->m_frame->modelling, &scale);
    a_out->z += m_winchRadius * scale.z;
    a_out->x += m_swayAmount * (float)cos(m_swayAngle);
    a_out->x += m_ropeOffset;
}

// 0x80190A9C
void IThink_RB_Winch::StartWinding()
{
    m_targetSpeed = m_topSpeed;
}

// 0x80190AA8
void IThink_RB_Winch::StopWinding()
{
    m_targetSpeed = 0.0f;
}

gmFunctionEntry s_RB_WinchLib[] = {
    {"RB_Winch_GetRopeX", gmfRB_Winch_GetRopeX},
    {"RB_Winch_SetRopeVisibleLength", gmfRB_Winch_SetRopeVisibleLength},
};

// The winch of the object the script runs on (NULL if it isn't one)
static inline IThink_RB_Winch* GetWinch(gmThread* a_thread)
{
    GameObject* object = static_cast<GameObject*>(a_thread->ThisUser_NoChecks());
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_RB_WINCH) {
        return 0;
    }
    return static_cast<IThink_RB_Winch*>(object->m_think);
}

// Named after their script functions (real); the gmf prefix is made up

// 0x80190AB4
int gmfRB_Winch_GetRopeX(gmThread* a_thread)
{
    IThink_RB_Winch* winch = GetWinch(a_thread);
    if (winch == 0) {
        return GM_EXCEPTION;
    }
    GameObject* object = winch->IComponent::m_owner;
    const RwMatrixTag* matrix = &object->m_frame->modelling;
    float ropeX = matrix->pos.x;
    Vector3 scale;
    MatrixGetScale(matrix, &scale);
    ropeX += winch->m_swayAmount * (float)cos(winch->m_swayAngle);
    ropeX += winch->m_ropeOffset;
    a_thread->PushFloat(ropeX);
    return GM_OK;
}

// 0x80190BC0
int gmfRB_Winch_SetRopeVisibleLength(gmThread* a_thread)
{
    IThink_RB_Winch* winch = GetWinch(a_thread);
    if (winch == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(length, 0);
    winch->m_ropeVisibleLength = length;
    return GM_OK;
}

// 0x80190CD0
void BindRBWinchLib(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_RB_WinchLib, ARRAY_SIZE(s_RB_WinchLib));
}
