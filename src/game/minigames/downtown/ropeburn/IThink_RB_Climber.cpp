// Rope Burn: the climber: climbs up and down a winch's rope, jumps between two ropes and falls when it
// runs into a window.
// The file name is made up (the original's isn't known). The RB_Climber_ names are real (scripts),
// the rest made up.
#include "game/minigames/downtown/ropeburn/IThink_RB_Climber.h"
#include "game/minigames/downtown/ropeburn/IThink_RB_Winch.h"
#include "engine/objects/GameObject.h"
#include "engine/camera/Camera.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/sound/SoundManager.h"
#include "game/rendering/Viewport.h"
#include "engine/world/World.h"
#include "engine/system/GameLoop.h"
#include "engine/math/MatrixUtil.h"
#include "engine/memory/EngineHeap.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "engine/macros.h"
#include <math.h>
#include <stdio.h>
#include <new>

extern "C" {
RwFrame* RwFrameTransform(RwFrame* a_frame, const RwMatrixTag* a_matrix, int a_combine);
}

#pragma explicit_zero_data on
float g_rbFallPhaseMin = 0.0f;
float g_rbFallPhaseMax = 1.0f;
#pragma explicit_zero_data reset

inline Vector3::Vector3()
{
}

// The climber of the object the script runs on (NULL if it isn't one)
static inline IThink_RB_Climber* GetClimber(gmThread* a_thread)
{
    GameObject* object = static_cast<GameObject*>(a_thread->ThisUser_NoChecks());
    if (object != 0 && object->GetType() == GOT_RB_CLIMBER) {
        return static_cast<IThink_RB_Climber*>(object->m_think);
    }
    return 0;
}

// 0x8018D6C4
IThink_RB_Climber::~IThink_RB_Climber()
{
}

inline IThink_RB_ClimberState::IThink_RB_ClimberState()
{
    m_cameraTargetName = 0;
    m_cameraTarget = 0;
    m_climbUpSpeed = 1.0f;
    m_cameraTargetLag = 1.0f;
    m_cameraTargetOffset = 0.0f;
    m_winchNames[1] = 0;
    m_winchNames[0] = 0;
    m_winches[0] = m_winches[1] = 0;
    m_climbHeight = 10.0f;
    m_gravity = -22.0f;
    m_jumpTime = 1.0f;
    m_fallTime = 2.0f;
    m_jumpExtraHeight = 1.0f;
    m_maxFallSpeed = -10.0f;
    m_isInLedgeZone = false;
    m_isScripted = false;
    m_waitsForRope = 0;
    m_speed = 0.0f;
    m_rope = 0;
    m_isAtRopeEnd = false;
    m_isAtTop = false;
    m_isAtBottom = false;
    m_isWinchWinding = false;
    m_jumpSpeed = 0.0f;
    unk64 = 0;
    m_autoClimbTime = 0.0f;
    unk6C = false;
    m_jumpPhase = 0;
    m_jumpTimeLeft = 0.0f;
    m_toRope = 0;
    m_fromRope = 0;
    m_fallTimeLeft = 0.0f;
}

inline IThink_RB_ClimberLedges::IThink_RB_ClimberLedges()
{
    m_testTime = 0.0f;
    m_isClearBelow = false;
    m_isClearAbove = false;
}

inline bool IThink_RB_ClimberLedges::HasLedgeNear(const Vector3& a_position, float a_height) const
{
    for (unsigned int i = 0; i < m_positions.m_size; i++) {
        Vector3 ledge = m_positions.m_data[i];
        Vector3 size = m_sizes.m_data[i];
        ledge.x -= a_position.x;
        if (fabsf(ledge.x) < size.x) {
            ledge.z -= a_position.z;
            if (fabsf(ledge.z) < size.z) {
                if (a_height > 0.0f) {
                    if (a_position.y + a_height > ledge.y && a_position.y < ledge.y + size.y) {
                        return true;
                    }
                } else if (a_position.y + a_height < ledge.y + size.y && a_position.y > ledge.y) {
                    return true;
                }
            }
        }
    }
    return false;
}

inline IThink_RB_Climber::IThink_RB_Climber()
{
    m_climbDownSound = 0;
    m_climbUpSound = 0;
}

// 0x8018D780
IThink_RB_Climber* CreateIThink_RB_Climber(GameObject* a_object, IThink_RB_ClimberData* a_data)
{
    IThink_RB_Climber* climber = (IThink_RB_Climber*)MemAlloc(sizeof(IThink_RB_Climber), 0);
    new (climber) IThink_RB_Climber;
    climber->SetOwner(a_object);
    climber->SetUp(a_data, true);
    climber->m_climb.m_state = IThink_RB_ClimberState::STATE_CLIMBING;
    climber->m_climb.m_cameraTargetName = a_data->m_cameraTargetName;
    climber->m_climb.m_climbUpSpeed = a_data->m_climbUpSpeed;
    climber->m_climb.m_cameraTargetLag = a_data->m_cameraTargetLag;
    climber->m_climb.m_winchNames[0] = a_data->m_firstWinchName;
    climber->m_climb.m_winchNames[1] = a_data->m_secondWinchName;
    climber->m_climb.m_climbDownSpeed = a_data->m_climbDownSpeed;
    climber->m_climb.m_windingAnimScale = a_data->m_windingAnimScale;
    climber->m_climb.m_gravity = a_data->m_gravity;
    climber->m_climb.m_start = PositionOf(a_object);
    climber->m_climb.m_climbHeight = a_data->m_climbHeight;
    climber->m_climb.m_jumpTime = a_data->m_jumpTime;
    climber->m_climb.m_fallTime = a_data->m_fallTime;
    climber->m_climb.m_jumpExtraHeight = a_data->m_jumpExtraHeight;
    climber->m_climb.m_maxFallSpeed = a_data->m_maxFallSpeed;
    climber->m_climb.m_waitsForRope = a_data->m_waitsForRope;
    BindRBClimberLib(g_scriptMachine);
    return climber;
}

// 0x8018DA04
void IThink_RB_Climber::Release()
{
    if (m_climbUpSound != 0) {
        m_climbUpSound->SetCallback(0, 0);
        m_climbUpSound->Stop(0.0f, false);
    }
    if (m_climbDownSound != 0) {
        m_climbDownSound->SetCallback(0, 0);
        m_climbDownSound->Stop(0.0f, false);
    }
    this->~IThink_RB_Climber();
    MemFree(this);
}

// 0x8018DA9C
bool IThink_RB_Climber::Activate()
{
    IThinkPlayer::Activate();
    GameObject* target = IComponent::m_owner->m_world->FindObject(m_climb.m_cameraTargetName);
    if (target != 0) {
        m_climb.m_cameraTarget = target;
    }
    for (int i = 0; i < ARRAY_SIZE(m_climb.m_winchNames); i++) {
        GameObject* winch = IComponent::m_owner->m_world->FindObject(m_climb.m_winchNames[i]);
        if (winch != 0) {
            m_climb.m_winches[i] = winch;
        }
    }
    return true;
}

// 0x8018DB3C
void IThink_RB_Climber::SetState(int a_state)
{
    if (a_state != m_climb.m_state) {
        switch (m_climb.m_state) {
        case IThink_RB_ClimberState::STATE_CLIMBING:
            m_climb.m_autoClimbTime = -1.0f;
            break;
        default:
            break;
        }
        switch (a_state) {
        case IThink_RB_ClimberState::STATE_CLIMBING:
            break;
        case IThink_RB_ClimberState::STATE_JUMPING:
            m_climb.m_jumpPhase = 0;
            if (m_climbUpSound != 0) {
                m_climbUpSound->Stop(0.1f, false);
                m_climbUpSound->SetCallback(0, 0);
                m_climbUpSound = 0;
            }
            if (m_climbDownSound != 0) {
                m_climbDownSound->Stop(0.1f, false);
                m_climbDownSound->SetCallback(0, 0);
                m_climbDownSound = 0;
            }
            break;
        case IThink_RB_ClimberState::STATE_FALLING:
            m_climb.m_fallTimeLeft = m_climb.m_fallTime;
            CallScript("OnFallStart");
            if (m_climbUpSound != 0) {
                m_climbUpSound->Stop(0.1f, false);
                m_climbUpSound->SetCallback(0, 0);
                m_climbUpSound = 0;
            }
            if (m_climbDownSound != 0) {
                m_climbDownSound->Stop(0.1f, false);
                m_climbDownSound->SetCallback(0, 0);
                m_climbDownSound = 0;
            }
            break;
        default:
            break;
        }
        m_climb.m_state = a_state;
    }
}

// 0x8018DC84
void IThink_RB_Climber::Update(float a_dt)
{
    switch (m_climb.m_state) {
    case IThink_RB_ClimberState::STATE_CLIMBING:
    default:
        UpdateClimbing(a_dt);
        break;
    case IThink_RB_ClimberState::STATE_JUMPING:
        UpdateJumping(a_dt);
        break;
    case IThink_RB_ClimberState::STATE_FALLING:
        UpdateFalling(a_dt);
        break;
    }
    MoveCameraTarget();
    UpdateEffects(a_dt);
}

// 0x8018DD14
void IThink_RB_Climber::UpdateClimbing(float a_dt)
{
    GameObject* object = IComponent::m_owner;
    IAnimate* animate;
    IMoveBiPed* mover;
    mover = static_cast<IMoveBiPed*>(object->m_move);
    animate = object->m_animate;
    mover->SetFlags(0);
    if (m_climb.m_isInLedgeZone) {
        SetState(IThink_RB_ClimberState::STATE_FALLING);
    }
    float lastSpeed = m_climb.m_speed;
    m_climb.m_jumpSpeed = 0.0f;
    if (m_climb.m_autoClimbTime > -1.0f) {
        m_climb.m_autoClimbTime -= a_dt;
        if (m_climb.m_autoClimbTime > 0.0f) {
            if (!m_climb.unk6C) {
                m_climb.m_speed = m_climb.m_climbUpSpeed;
            } else {
                m_climb.m_speed = 0.0f;
            }
        } else {
            m_climb.unk6C = false;
            m_climb.m_speed = 0.0f;
        }
    } else {
        m_climb.m_speed = 0.0f;
        m_climb.unk64 = 0;
    }
    if (m_climb.m_isScripted) {
        m_climb.m_speed = 0.0f;
        m_climb.unk64 = 0;
        float wantedSpeed = m_climb.m_speed;
        m_climb.m_speed *= 0.25f;
        m_climb.m_speed += 0.75f * lastSpeed;
        if (fabsf(wantedSpeed) < 0.000001f && fabsf(m_climb.m_speed) < 0.01f) {
            m_climb.m_speed = 0.0f;
        }
        Vector3 move(0.0f, m_climb.m_speed * a_dt, 0.0f);
        mover->MoveBy(&move, true);
        m_animController.BeginUpdate(animate);
        UpdateClimbAnimation(mover, animate);
        m_animController.EndUpdate();
        MoveOnRope(true, a_dt);
        return;
    }
    if (m_padIndex >= 0) {
        ViewportManager* viewports = g_viewportManager;
        Viewport* viewport = viewports->GetViewport(m_viewIndex);
        Camera* camera = viewport != 0 ? viewport->GetCamera() : 0;
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            pad->GetAxis(0);
            float stickY = pad->GetAxis(1) / 127.0f;
            if (camera != 0) {
                if (pad->JustPressed(RB_ACTION_JUMP)) {
                    SetState(IThink_RB_ClimberState::STATE_JUMPING);
                }
                if (stickY < -0.25f) {
                    m_climb.m_speed = m_climb.m_climbUpSpeed;
                } else if (stickY > 0.25f) {
                    m_climb.m_speed = -m_climb.m_climbDownSpeed;
                }
            }
        }
    } else {
        UpdateBot(a_dt);
    }
    float wantedSpeed = m_climb.m_speed;
    m_climb.m_speed *= 0.25f;
    m_climb.m_speed += 0.75f * lastSpeed;
    if (fabsf(wantedSpeed) < 0.000001f && fabsf(m_climb.m_speed) < 0.01f) {
        m_climb.m_speed = 0.0f;
    }
    m_climb.m_isAtRopeEnd = false;
    m_climb.m_isAtTop = false;
    m_climb.m_isAtBottom = false;
    Vector3 move(0.0f, m_climb.m_speed * a_dt, 0.0f);
    const float& height = object->m_frame->modelling.pos.y;
    if (height + move.y > m_climb.m_start.y + m_climb.m_climbHeight) {
        move.y = m_climb.m_start.y + m_climb.m_climbHeight - height;
        m_climb.m_isAtRopeEnd = true;
        m_climb.m_isAtTop = true;
    } else if (height + move.y < m_climb.m_start.y) {
        move.y = m_climb.m_start.y - height;
        m_climb.m_isAtRopeEnd = true;
        m_climb.m_isAtBottom = true;
    }
    mover->MoveBy(&move, true);
    m_animController.BeginUpdate(animate);
    UpdateClimbAnimation(mover, animate);
    m_animController.EndUpdate();
    MoveOnRope(true, a_dt);
    UpdateClimbSounds();
}

// 0x8018E17C
void IThink_RB_Climber::UpdateJumping(float a_dt)
{
    GameObject* object = IComponent::m_owner;
    IAnimate* animate;
    IMoveBiPed* mover;
    mover = static_cast<IMoveBiPed*>(object->m_move);
    animate = object->m_animate;
    IThink_RB_Winch* winches[2];
    for (int i = 0; i < ARRAY_SIZE(winches); i++) {
        winches[i] = 0;
        GameObject* winch = GetObject(m_climb.m_winches[i]);
        if (winch != 0 && winch->GetType() == GOT_RB_WINCH) {
            winches[i] = static_cast<IThink_RB_Winch*>(winch->m_think);
        }
    }
    switch (m_climb.m_jumpPhase) {
    case 0:
        m_climb.m_jumpPhase = 1;
        m_climb.m_jumpTimeLeft = m_climb.m_jumpTime;
        m_climb.m_jumpSpeed = -0.5f * (m_climb.m_gravity * m_climb.m_jumpTime);
        m_climb.m_jumpSpeed += -0.5f * (m_climb.m_gravity *
                                        sqrtf(m_climb.m_jumpExtraHeight / (-0.5f * m_climb.m_gravity)));
        m_climb.m_fromRope = m_climb.m_rope;
        m_climb.m_toRope = m_climb.m_fromRope ^ 1;
        m_ledges.m_isClearBelow = true;
        m_ledges.m_isClearAbove = true;
        CallScript("OnJump");
        break;
    case 1: {
        m_climb.m_jumpTimeLeft -= a_dt;
        if (m_climb.m_jumpTimeLeft <= 0.0f) {
            m_climb.m_jumpTimeLeft = 0.0f;
            m_climb.m_jumpPhase = 2;
        }
        float timeLeft = m_climb.m_jumpTimeLeft / m_climb.m_jumpTime;
        Vector3 next(object->m_frame->modelling.pos);
        next.y += m_climb.m_jumpSpeed * a_dt;
        Vector3 from(object->m_frame->modelling.pos);
        Vector3 to(object->m_frame->modelling.pos);
        if (winches[m_climb.m_fromRope] != 0) {
            winches[m_climb.m_fromRope]->GetRopePosition(&from);
            from.y = next.y;
        }
        if (winches[m_climb.m_toRope] != 0) {
            winches[m_climb.m_toRope]->GetRopePosition(&to);
            to.y = next.y;
        }
        next.x = to.x * (1.0f - timeLeft) + from.x * timeLeft;
        next.z = m_climb.m_start.z;
        if (next.y > m_climb.m_start.y + m_climb.m_climbHeight) {
            next.y = m_climb.m_start.y + m_climb.m_climbHeight;
            if (m_climb.m_jumpSpeed > 0.0f) {
                m_climb.m_jumpSpeed = 0.0f;
            }
        }
        if (next.y < m_climb.m_start.y) {
            next.y = m_climb.m_start.y;
        }
        if (m_climb.m_isInLedgeZone && m_climb.m_jumpSpeed > 0.0f) {
            CallScript("OnHitHeadInJump");
            m_climb.m_jumpSpeed = 0.0f;
        }
        from = PositionOf(object);
        next -= from;
        mover->MoveBy(&next, true);
        m_climb.m_jumpSpeed += m_climb.m_gravity * a_dt;
        if (m_climb.m_jumpSpeed < m_climb.m_maxFallSpeed) {
            m_climb.m_jumpSpeed = m_climb.m_maxFallSpeed;
        }
        break;
    }
    case 2:
        m_climb.m_rope = m_climb.m_toRope;
        MoveOnRope(false, a_dt);
        if (!m_climb.m_isInLedgeZone) {
            CallScript("OnLand");
            IThink_RB_Winch* winch = winches[m_climb.m_rope];
            if (winch != 0 && winch->m_speed < 0.0f) {
                m_climb.m_autoClimbTime = 0.5f;
            }
            SetState(IThink_RB_ClimberState::STATE_CLIMBING);
        } else {
            CallScript("OnJumpedOntoLedge");
            Vector3 next(object->m_frame->modelling.pos);
            next.y += m_climb.m_jumpSpeed * a_dt;
            Vector3 position(object->m_frame->modelling.pos);
            if (winches[m_climb.m_toRope] != 0) {
                winches[m_climb.m_toRope]->GetRopePosition(&position);
                position.y = next.y;
            }
            next.x = position.x;
            next.z = m_climb.m_start.z;
            if (next.y > m_climb.m_start.y + m_climb.m_climbHeight) {
                next.y = m_climb.m_start.y + m_climb.m_climbHeight;
                if (m_climb.m_jumpSpeed > 0.0f) {
                    m_climb.m_jumpSpeed = 0.0f;
                }
            }
            if (next.y < m_climb.m_start.y) {
                next.y = m_climb.m_start.y;
            }
            m_climb.m_jumpSpeed += m_climb.m_gravity * a_dt;
            if (m_climb.m_jumpSpeed < m_climb.m_maxFallSpeed) {
                m_climb.m_jumpSpeed = m_climb.m_maxFallSpeed;
            }
            position = PositionOf(object);
            next -= position;
            mover->MoveBy(&next, true);
            SetState(IThink_RB_ClimberState::STATE_FALLING);
        }
        break;
    }
    if (m_climb.m_state == IThink_RB_ClimberState::STATE_JUMPING) {
        m_animController.BeginUpdate(animate);
        if (m_climb.m_jumpSpeed > 0.0f) {
            m_anims[ANIM_JUMP].m_weight = 1.0f;
        } else {
            m_anims[ANIM_JUMP_FALL].m_weight = 1.0f;
        }
        m_animController.EndUpdate();
    } else {
        m_animController.BeginUpdate(animate);
        if (!m_climb.m_isInLedgeZone) {
            m_animController.FadeOutAll(0.01f);
            m_anims[ANIM_IDLE].m_weight = 1.0f;
        } else {
            m_anims[ANIM_JUMP_FALL].m_weight = 1.0f;
        }
        m_animController.EndUpdate();
    }
}

// 0x8018E814
void IThink_RB_Climber::UpdateFalling(float a_dt)
{
    GameObject* object = IComponent::m_owner;
    IAnimate* animate;
    IMoveBiPed* mover;
    mover = static_cast<IMoveBiPed*>(object->m_move);
    animate = object->m_animate;
    m_climb.m_fallTimeLeft -= a_dt;
    if (m_climb.m_isInLedgeZone) {
        m_climb.m_fallTimeLeft = m_climb.m_fallTime;
    }
    if (m_climb.m_fallTimeLeft < 0.0f) {
        CallScript("OnFallEnd");
        SetState(IThink_RB_ClimberState::STATE_CLIMBING);
        m_animController.BeginUpdate(animate);
        m_animController.FadeOutAll(0.01f);
        m_anims[ANIM_IDLE].m_weight = 1.0f;
        m_animController.EndUpdate();
        return;
    }
    m_animController.BeginUpdate(animate);
    float timeLeft = Clamp(m_climb.m_fallTimeLeft / m_climb.m_fallTime, g_rbFallPhaseMin, g_rbFallPhaseMax);
    if (m_anims[ANIM_FALL].m_blend != 0) {
        m_anims[ANIM_FALL].m_blend->SetPhase(1.0f - timeLeft);
    }
    m_anims[ANIM_FALL].m_weight = 1.0f;
    m_animController.EndUpdate();
    Vector3 next(object->m_frame->modelling.pos);
    next.y += m_climb.m_jumpSpeed * a_dt;
    m_climb.m_jumpSpeed = m_climb.m_gravity * a_dt + m_climb.m_jumpSpeed;
    if (m_climb.m_jumpSpeed < m_climb.m_maxFallSpeed) {
        m_climb.m_jumpSpeed = m_climb.m_maxFallSpeed;
    }
    next -= Vector3(object->m_frame->modelling.pos);
    mover->MoveBy(&next, true);
    MoveOnRope(false, a_dt);
}

// 0x8018EA10
void IThink_RB_Climber::NameAnimations()
{
    m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_IDLE].m_name = "Idle";
    m_anims[ANIM_CLIMB_UP].m_flags = ANIM_CYCLE;
    m_anims[ANIM_CLIMB_UP].m_name = "ClimbUp";
    m_anims[ANIM_CLIMB_DOWN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_CLIMB_DOWN].m_name = "ClimbDown";
    m_anims[ANIM_JUMP].m_flags = ANIM_CYCLE;
    m_anims[ANIM_JUMP].m_name = "Jump";
    m_anims[ANIM_FALL].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_FALL].m_name = "Fall";
    m_anims[ANIM_FALL].m_blendOutTime = 0.25f;
    m_anims[ANIM_JUMP_FALL].m_flags = ANIM_CYCLE;
    m_anims[ANIM_JUMP_FALL].m_name = "JumpFall";
}

// 0x8018EAE8
void IThink_RB_Climber::UpdateClimbAnimation(IMoveBiPed* a_mover, IAnimate* a_animate)
{
    if (m_climb.m_isAtRopeEnd) {
        m_anims[ANIM_IDLE].m_weight = 1.0f;
    } else if (m_climb.m_speed > 0.000001f) {
        m_anims[ANIM_CLIMB_UP].m_weight = 1.0f;
        m_anims[ANIM_CLIMB_UP].SetSpeed(m_climb.m_speed / m_climb.m_climbUpSpeed);
    } else if (m_climb.m_speed < -0.000001f) {
        float speed = m_climb.m_climbDownSpeed;
        if (m_climb.m_isWinchWinding) {
            speed /= m_climb.m_windingAnimScale;
        }
        m_anims[ANIM_CLIMB_DOWN].m_weight = 1.0f;
        m_anims[ANIM_CLIMB_DOWN].SetSpeed(-m_climb.m_speed / speed);
    } else {
        m_anims[ANIM_IDLE].m_weight = 1.0f;
    }
}

// 0x8018EB90
void IThink_RB_Climber::MoveOnRope(bool a_isWithWinch, float a_dt)
{
    GameObject* object = IComponent::m_owner;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    m_climb.m_isWinchWinding = false;
    if (mover == 0) {
        return;
    }
    Vector3 position = PositionOf(object);
    Vector3 next;
    next.x = position.x;
    next.y = position.y;
    GameObject* ropeObject = GetObject(m_climb.m_winches[m_climb.m_rope]);
    if (ropeObject != 0 && ropeObject->GetType() == GOT_RB_WINCH) {
        IThink_RB_Winch* winch = static_cast<IThink_RB_Winch*>(ropeObject->m_think);
        winch->GetRopePosition(&next);
        next.y = position.y;
        if (a_isWithWinch) {
            float winchSpeed = winch->m_speed;
            if (m_climb.m_isAtTop && winchSpeed > 0.0f) {
                winchSpeed = 0.0f;
            } else if (m_climb.m_isAtBottom && winchSpeed < 0.0f) {
                winchSpeed = 0.0f;
            }
            next.y += winchSpeed * a_dt;
        }
        if (winch->m_speed > 0.0f) {
            m_climb.m_isWinchWinding = true;
        }
        winch->m_climberPosition = position;
    }
    GameObject* otherObject = GetObject(m_climb.m_winches[m_climb.m_rope ^ 1]);
    if (otherObject != 0 && otherObject->GetType() == GOT_RB_WINCH) {
        static_cast<IThink_RB_Winch*>(otherObject->m_think)->m_climberPosition = position;
    }
    next.z = m_climb.m_start.z;
    if (next.y < m_climb.m_start.y) {
        next.y = m_climb.m_start.y;
        m_climb.m_isAtRopeEnd = true;
    } else if (next.y > m_climb.m_start.y + m_climb.m_climbHeight) {
        next.y = m_climb.m_start.y + m_climb.m_climbHeight;
        m_climb.m_isAtRopeEnd = true;
    }
    next -= position;
    mover->MoveBy(&next, true);
}

// 0x8018EE2C
// Keeps the camera target's height between the climber's and m_cameraTargetLag below it
void IThink_RB_Climber::MoveCameraTarget()
{
    GameObject* target = GetObject(m_climb.m_cameraTarget);
    if (target != 0) {
        Matrix matrix = target->m_frame->modelling;
        Vector3 position(matrix.pos);
        float height = IComponent::m_owner->m_frame->modelling.pos.y;
        height += m_climb.m_cameraTargetOffset;
        bool moved = false;
        if (height < position.y) {
            position.y = height;
            moved = true;
        } else {
            float lowest = height - m_climb.m_cameraTargetLag;
            if (lowest > position.y) {
                moved = true;
                position.y = lowest;
            }
        }
        if (moved) {
            matrix.pos.x = position.x;
            matrix.pos.y = position.y;
            matrix.pos.z = position.z;
            matrix.flags &= ~MATRIX_IDENTITY;
            RwFrameTransform(target->m_frame, &matrix, 0);
        }
    }
}

// 0x8018EF98
void IThink_RB_Climber::UpdateBot(float a_dt)
{
    Vector3 position = PositionOf(IComponent::m_owner);
    m_ledges.m_testTime -= a_dt;
    if (m_ledges.m_testTime <= 0.0f) {
        // the curve is crv_0006_climber_skill
        m_ledges.m_testTime = 1.0f - GetCurveValue(0, false, m_difficulty);
        m_ledges.m_testTime *= 0.25f;
        m_ledges.m_isClearAbove = !m_ledges.HasLedgeNear(position, m_climb.GetJumpReach());
        m_ledges.m_isClearBelow = !m_ledges.HasLedgeNear(position, -0.5f);
    }
    GameObject* ropeObject = GetObject(m_climb.m_winches[m_climb.m_rope]);
    GameObject* otherObject = GetObject(m_climb.m_winches[m_climb.m_rope ^ 1]);
    if (ropeObject != 0 && otherObject != 0 && ropeObject->GetType() == GOT_RB_WINCH &&
        otherObject->GetType() == GOT_RB_WINCH) {
        IThink_RB_Winch* winch = static_cast<IThink_RB_Winch*>(ropeObject->m_think);
        IThink_RB_Winch* other = static_cast<IThink_RB_Winch*>(otherObject->m_think);
        if (winch->m_speed > -0.000001f) {
            if (!m_ledges.m_isClearAbove) {
                if (m_climb.m_waitsForRope != 0) {
                    if (other->m_speed > -0.000001f) {
                        SetState(IThink_RB_ClimberState::STATE_JUMPING);
                    } else if (winch->m_speed > 0.000001f) {
                        m_climb.m_speed = -m_climb.m_climbDownSpeed;
                    } else {
                        m_climb.m_speed = 0.0f;
                    }
                } else {
                    SetState(IThink_RB_ClimberState::STATE_JUMPING);
                }
            } else {
                m_climb.m_speed = m_climb.m_climbUpSpeed;
                if (other->m_speed > winch->m_speed) {
                    Vector3 ropePosition;
                    other->GetRopePosition(&ropePosition);
                    ropePosition.z = position.z;
                    ropePosition.y = position.y;
                    if (!m_ledges.HasLedgeNear(ropePosition, m_climb.GetJumpReach())) {
                        SetState(IThink_RB_ClimberState::STATE_JUMPING);
                    }
                }
            }
        } else {
            if (m_ledges.m_isClearAbove) {
                m_climb.m_speed = m_climb.m_climbUpSpeed;
            }
            if (other->m_speed > winch->m_speed) {
                Vector3 ropePosition;
                other->GetRopePosition(&ropePosition);
                ropePosition.z = position.z;
                ropePosition.y = position.y;
                if (!m_ledges.HasLedgeNear(ropePosition, m_climb.GetJumpReach())) {
                    SetState(IThink_RB_ClimberState::STATE_JUMPING);
                }
            }
            if (!m_ledges.m_isClearBelow && winch->m_speed < -m_climb.m_climbUpSpeed) {
                SetState(IThink_RB_ClimberState::STATE_JUMPING);
            }
        }
    }
}

// 0x8018F608
// Forgets a climbing sound that has stopped
static void RB_OnClimbSoundDone(SoundInstance* a_sound, void* a_data, int a_event)
{
    IThink_RB_Climber* climber = static_cast<IThink_RB_Climber*>(a_data);
    if (a_event == 0 && climber != 0) {
        if (a_sound == climber->m_climbUpSound) {
            climber->m_climbUpSound = 0;
        }
        if (a_sound == climber->m_climbDownSound) {
            climber->m_climbDownSound = 0;
        }
    }
}

// 0x8018F644
void IThink_RB_Climber::UpdateClimbSounds()
{
    if (!m_climb.m_isAtTop && m_climb.m_speed > 0.000001f) {
        if (m_climbDownSound != 0) {
            m_climbDownSound->Stop(0.1f, false);
            m_climbDownSound->SetCallback(0, 0);
            m_climbDownSound = 0;
        }
        if (m_climbUpSound == 0) {
            char name[0x40];
            sprintf(name, "%s_climbup", IComponent::m_owner->m_name.CStr());
            SoundManager* sounds = g_world->m_sounds;
            if (sounds != 0) {
                m_climbUpSound = sounds->PlaySound(String(name), false, 0.0f);
            }
            if (m_climbUpSound != 0) {
                m_climbUpSound->SetCallback(RB_OnClimbSoundDone, this);
            }
        }
        if (m_climbUpSound != 0) {
            m_climbUpSound->SetVolume(m_climb.m_speed / m_climb.m_climbUpSpeed);
        }
    } else if (!m_climb.m_isAtBottom && m_climb.m_speed < -0.000001f) {
        if (m_climbUpSound != 0) {
            m_climbUpSound->Stop(0.1f, false);
            m_climbUpSound->SetCallback(0, 0);
            m_climbUpSound = 0;
        }
        if (m_climbDownSound == 0) {
            char name[0x40];
            sprintf(name, "%s_climbdown", IComponent::m_owner->m_name.CStr());
            SoundManager* sounds = g_world->m_sounds;
            if (sounds != 0) {
                m_climbDownSound = sounds->PlaySound(String(name), false, 0.0f);
            }
            if (m_climbDownSound != 0) {
                m_climbDownSound->SetCallback(RB_OnClimbSoundDone, this);
            }
        }
        if (m_climbDownSound != 0) {
            m_climbDownSound->SetVolume(fabsf(m_climb.m_speed) / m_climb.m_climbDownSpeed);
        }
    } else {
        if (m_climbUpSound != 0) {
            m_climbUpSound->Stop(0.1f, false);
            m_climbUpSound->SetCallback(0, 0);
            m_climbUpSound = 0;
        }
        if (m_climbDownSound != 0) {
            m_climbDownSound->Stop(0.1f, false);
            m_climbDownSound->SetCallback(0, 0);
            m_climbDownSound = 0;
        }
    }
}

// 0x8018F8B4
void IThink_RB_Climber::CallScript(const char* a_name)
{
    IScript* script = IComponent::m_owner->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
            gmCallScript::End();
        }
    }
}

// Named after their script functions (real); the gmf prefix is made up

// 0x8018FAE4
int gmfRB_Climber_SetInLedgeZone(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(flag, 0);
    IThink_RB_Climber* climber = GetClimber(a_thread);
    if (climber == 0) {
        return GM_EXCEPTION;
    }
    climber->m_climb.m_isInLedgeZone = flag == 1;
    return GM_OK;
}

// 0x8018FBB4
// Adds a trigger object as a ledge
int gmfRB_Climber_MarkLedgeTrigger(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    IThink_RB_Climber* climber = GetClimber(a_thread);
    if (climber == 0) {
        return GM_EXCEPTION;
    }
    if (name != 0) {
        GameObject* trigger = climber->IComponent::m_owner->m_world->FindObject(name);
        if (trigger != 0) {
            Vector3 value = PositionOf(trigger);
            climber->m_ledges.m_positions.Add(value);
            MatrixGetScale(&trigger->m_frame->modelling, &value);
            climber->m_ledges.m_sizes.Add(value);
        } else {
            return GM_EXCEPTION;
        }
    }
    return GM_OK;
}

// 0x8018FD70
int gmfRB_Climber_UnmarkLedgeTrigger(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    IThink_RB_Climber* climber = GetClimber(a_thread);
    if (climber == 0) {
        return GM_EXCEPTION;
    }
    if (name != 0) {
        GameObject* trigger = climber->IComponent::m_owner->m_world->FindObject(name);
        if (trigger != 0) {
            Vector3 position = PositionOf(trigger);
            for (unsigned int i = 0; i < climber->m_ledges.m_positions.m_size; i++) {
                if (Distance(climber->m_ledges.m_positions.m_data[i], position) < 0.000001f) {
                    climber->m_ledges.m_positions.RemoveAt(i);
                    climber->m_ledges.m_sizes.RemoveAt(i);
                    break;
                }
            }
        } else {
            return GM_EXCEPTION;
        }
    }
    return GM_OK;
}

// 0x80190050
int gmfRB_Climber_SetScriptedState(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(flag, 0);
    IThink_RB_Climber* climber = GetClimber(a_thread);
    if (climber == 0) {
        return GM_EXCEPTION;
    }
    climber->m_climb.m_isScripted = flag == 1;
    return GM_OK;
}

// 0x80190120
int gmfRB_Climber_GetClimbHeight(gmThread* a_thread)
{
    IThink_RB_Climber* climber = GetClimber(a_thread);
    if (climber == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(climber->m_climb.m_climbHeight);
    return GM_OK;
}

gmFunctionEntry s_RB_ClimberLib[] = {
    {"RB_Climber_SetInLedgeZone", gmfRB_Climber_SetInLedgeZone},
    {"RB_Climber_MarkLedgeTrigger", gmfRB_Climber_MarkLedgeTrigger},
    {"RB_Climber_UnmarkLedgeTrigger", gmfRB_Climber_UnmarkLedgeTrigger},
    {"RB_Climber_SetScriptedState", gmfRB_Climber_SetScriptedState},
    {"RB_Climber_GetClimbHeight", gmfRB_Climber_GetClimbHeight},
};

// 0x801901E4
void BindRBClimberLib(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_RB_ClimberLib, ARRAY_SIZE(s_RB_ClimberLib));
}
