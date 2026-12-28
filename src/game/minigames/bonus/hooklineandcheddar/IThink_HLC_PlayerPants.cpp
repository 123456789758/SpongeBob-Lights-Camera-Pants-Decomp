// Hook, Line & Cheddar: The stretching pants' think part: it keeps the pants on a player's bone,
// stretches their animation as far as the pants have moved, and retracts them.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/bonus/hooklineandcheddar/HLCPlayerPants.h"
#include "game/minigames/bonus/hooklineandcheddar/IThink_HLC_PlayerPants.h"
#include "game/system/SBZone.h"
#include "game/minigames/bonus/hooklineandcheddar/IThinkHLCLine.h"
#include "game/minigames/bonus/hooklineandcheddar/IThinkHLCPlayer.h"
#include "engine/objects/parts/Module.h"
#include "engine/rendering/RenderSystem.h"

// The ranges of the two animations' phases
#pragma explicit_zero_data on
static float s_stretchMin = 0.0f;
static float s_stretchMax = 1.0f;
static float s_retractMin = 0.0f;
static float s_retractMax = 1.0f;
#pragma explicit_zero_data off

// 0x802B41DC
IThink_HLC_PlayerPants::~IThink_HLC_PlayerPants()
{
}

// 0x802B426C
IThink_HLC_PlayerPants* CreateIThink_HLC_PlayerPants(GameObject* a_object, HLCPlayerPantsData* a_data)
{
    IThink_HLC_PlayerPants* part =
        static_cast<IThink_HLC_PlayerPants*>(MemAlloc(sizeof(IThink_HLC_PlayerPants), 0));
    new (part) IThink_HLC_PlayerPants;
    part->SetOwner(a_object);
    return part;
}

// 0x802B4384
void IThink_HLC_PlayerPants::Release()
{
    this->~IThink_HLC_PlayerPants();
    MemFree(this);
}

// Shows one of the animations, held at a point of the way through it
static inline void SetStretch(IThink_HLC_PlayerPants* a_pants, IAnimate* a_animate, int a_anim, float a_phase)
{
    a_pants->m_animController.BeginUpdate(a_animate);
    a_pants->m_anims[a_anim].m_weight = 1.0f;
    a_pants->m_animController.EndUpdate();
    if (a_pants->m_anims[a_anim].m_blend != 0) {
        a_pants->m_anims[a_anim].m_blend->m_speed = 0.0f;
    }
    AnimInstance* animation = a_pants->m_anims[a_anim].m_blend;
    if (animation != 0) {
        animation->SetPhase(a_phase);
    }
}

// Sets where a matrix puts things (and has RenderWare treat it as changed)
static inline void SetMatrixPosition(RwMatrixTag* a_matrix, const Vector3& a_position)
{
    a_matrix->pos.x = a_position.x;
    a_matrix->pos.y = a_position.y;
    a_matrix->pos.z = a_position.z;
    a_matrix->flags &= ~MATRIX_IDENTITY;
}

// 0x802B43C8
void IThink_HLC_PlayerPants::Update(float dt)
{
    HLCPlayerPants* pants = static_cast<HLCPlayerPants*>(IComponent::m_owner);
    if (GetPlayerObject() == 0) {
        return;
    }
    IThinkHLCPlayer* player = GetPlayer();
    IThinkHLCLine* line = player->GetHookingLine();
    Matrix matrix = pants->GetMatrix();
    SetMatrixPosition(&matrix, GetPlayer()->GetBonePosition(
                                   static_cast<HLCPlayer*>(GetPlayerObject())->m_bones.m_armBone));
    RwFrameTransform(pants->m_frame, &matrix, 0);
    if (m_isStretching) {
        Vector3 linePosition = line->GetPosition();
        float phase = Clamp((linePosition.y - m_startY) / pants->m_reach, s_stretchMin, s_stretchMax);
        SetStretch(this, pants->m_animate, HLC_PANTS_STRETCH, phase);
    }
    if (m_isRetracting) {
        Vector3 playerPosition = player->GetPosition();
        float phase = Clamp((playerPosition.y - m_startY) / pants->m_reach, s_retractMin, s_retractMax);
        SetStretch(this, pants->m_animate, HLC_PANTS_RETRACT, phase);
    }
}

// 0x802B4658
bool IThink_HLC_PlayerPants::Activate()
{
    IAnimate* animate = IComponent::m_owner->m_animate;
    if (animate != 0) {
        animate->m_controller = &m_animController;
    }
    return true;
}

// 0x802B4678
void IThink_HLC_PlayerPants::Deactivate()
{
}

// 0x802B467C
void IThink_HLC_PlayerPants::NameAnimations(void* a_pants)
{
    IThink_HLC_PlayerPants* pants = static_cast<IThink_HLC_PlayerPants*>(a_pants);
    pants->m_anims[HLC_PANTS_STRETCH].m_flags = ANIM_BLEND_OUT_AFTER;
    pants->m_anims[HLC_PANTS_STRETCH].m_name = "Stretch";
    pants->m_anims[HLC_PANTS_STRETCH].m_blendInTime = 0.01f;
    pants->m_anims[HLC_PANTS_STRETCH].m_blendOutTime = 0.01f;
    pants->m_anims[HLC_PANTS_RETRACT].m_flags = ANIM_BLEND_OUT_AFTER;
    pants->m_anims[HLC_PANTS_RETRACT].m_name = "Retract";
    pants->m_anims[HLC_PANTS_RETRACT].m_blendInTime = 0.01f;
    pants->m_anims[HLC_PANTS_RETRACT].m_fadeOutTime = 0.01f;
}

// 0x802B46F0
GameObject* IThink_HLC_PlayerPants::GetPlayerObject()
{
    return GetObject(m_player);
}

// 0x802B4728
IThinkHLCPlayer* IThink_HLC_PlayerPants::GetPlayer()
{
    GameObject* object = GetObject(m_player);
    if (!object) {
        return 0;
    }
    return static_cast<IThinkHLCPlayer*>(object->m_think);
}

// 0x802B4774
void IThink_HLC_PlayerPants::Stretch(GameObject* a_player, float a_startY)
{
    GameObject* pants = IComponent::m_owner;
    m_player = a_player;
    m_startY = a_startY;
    Matrix matrix = pants->GetMatrix();
    SetMatrixPosition(&matrix, GetPlayer()->GetPosition());
    RwFrameTransform(pants->m_frame, &matrix, 0);
    m_isStretching = true;
    m_isRetracting = false;
}

// 0x802B48EC
void IThink_HLC_PlayerPants::Retract()
{
    m_animController.FadeOutAll(0.0f);
    m_isStretching = false;
    m_isRetracting = true;
}
