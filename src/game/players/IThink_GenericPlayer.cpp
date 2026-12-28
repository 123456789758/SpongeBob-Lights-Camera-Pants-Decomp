// The file name is made up (the original's isn't known).
// IThink_GenericPlayer: the pad walks and runs the player relative to the camera, the buttons run
// script functions and the animations follow the movement. A script can take it over.
// The script function, the events and the animation names are real; the other names are made up.
#include "game/util/RenderMatrix.h"
#include "game/players/IThink_GenericPlayer.h"
#include "engine/physics/Transform.h"
#include "engine/system/GameLoop.h"
#include "engine/camera/Camera.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/Module.h"
#include "game/rendering/Viewport.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/math/MatrixUtil.h"
#include "engine/world/World.h"
#include "engine/macros.h"
#include "game/system/GameObjectType.h"
#include "game/system/SBGame.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <string.h>

extern "C" {
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
}

// The button's bit, through the pad's button map
static inline unsigned char GetButtonBit(const Gamepad* a_pad, int a_button)
{
    return a_pad->m_buttonMap != 0 ? a_pad->m_buttonMap[a_button] : a_button;
}

// This frame
static inline bool WasPressed(const Gamepad* a_pad, unsigned char a_button)
{
    int bit = 1 << GetButtonBit(a_pad, a_button);
    return (a_pad->m_buttons & bit) != 0 && (a_pad->m_prevButtons & bit) == 0;
}
// Not Gamepad::JustReleased: this one takes the button as an unsigned char, which the code needs
static inline bool WasReleased(const Gamepad* a_pad, unsigned char a_button)
{
    int bit = 1 << GetButtonBit(a_pad, a_button);
    return (a_pad->m_buttons & bit) == 0 && (a_pad->m_prevButtons & bit) != 0;
}

static inline void ScaleVector(Vector3& a_vector, const float& a_scale)
{
    a_vector *= a_scale;
}

// 0x80193844
IThink_GenericPlayer::~IThink_GenericPlayer()
{
}

// 0x801938C8
IThink_GenericPlayer* CreateIThink_GenericPlayer(GameObject* a_object, IThinkPlayerData* a_data)
{
    IThink_GenericPlayer* part = (IThink_GenericPlayer*)MemAlloc(sizeof(IThink_GenericPlayer), 0);
    new (part) IThink_GenericPlayer;
    part->SetOwner(a_object);
    part->SetUp(a_data, true);
    BindGenericPlayerLib(g_scriptMachine);
    return part;
}

// 0x801939B8
void IThink_GenericPlayer::Update(float a_dt)
{
    IThinkPlayer::Update(a_dt);
    switch (m_state) {
    case STATE_NORMAL:
    case STATE_SCRIPTED:
        UpdateMovement(a_dt);
        break;
    }
}

// 0x80193A20
// Walks, runs and jumps from the pad, and runs the buttons' scripts
void IThink_GenericPlayer::UpdateMovement(float a_dt)
{
    PlayerObject* object = static_cast<PlayerObject*>(IComponent::m_owner);
    if (object->m_move->GetType() != 3) {
        return;
    }
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    IAnimate* animate = object->m_animate;
    bool landed = mover->IsOnFloor();
    if (m_state == STATE_SCRIPTED) {
        mover->SetTopSpeed(m_anims[ANIM_RUN].m_anim != 0 ? m_anims[ANIM_RUN].m_anim->m_motionSpeed : 0.0f);
    }
    if (landed) {
        m_floorTime = 0.2f;
    } else if (m_floorTime > -0.001f) {
        m_floorTime -= a_dt;
    }
    Vector3 move(*mover->GetActualVelocity());
    if (object != 0) {
        RenderMatrix matrix = GetRenderMatrix(object);
        matrix.m_matrix.pos.x = 0.0f;
        matrix.m_matrix.pos.y = 0.0f;
        matrix.m_matrix.pos.z = 0.0f;
        MatrixInvert(&matrix.m_matrix);
        TransformInPlace(&move, reinterpret_cast<const Transform*>(&matrix));
    }
    float rightX;
    float rightZ;
    float atX;
    float atZ;
    float fallSpeed = move.y;
    move.y = 0.0f;
    Gamepad* pad = 0;
    if (m_padIndex >= 0) {
        pad = g_input->GetPad(m_padIndex, INPUT_GAME);
    }
    ViewportManager* views = g_viewportManager;
    Viewport* view = views->GetViewport(m_viewIndex);
    Camera* camera = view != 0 ? view->GetCamera() : 0;
    bool jumping = false;
    m_animController.BeginUpdate(animate);
    if (object->m_world->m_waitingZones.m_size != 0) {
        camera = 0;
    }
    bool jumpAllowed = true;
    if (m_anims[ANIM_JUMP].m_lastWeight > 0.0f) {
        if (m_anims[ANIM_JUMP].m_blend != 0 && m_anims[ANIM_JUMP].GetPhase() < 0.99f) {
            if (m_anims[ANIM_JUMP].GetPhase() < 0.5f) {
                landed = false;
                jumping = true;
            }
            jumpAllowed = false;
            m_anims[ANIM_JUMP].m_weight = 1.0f;
            m_isInAir = true;
        }
    }
    if (jumpAllowed && mover != 0 && mover->GetType() == 3) {
        if (m_anims[ANIM_JUMP].m_blend != 0) {
            m_anims[ANIM_JUMP].m_weight = -1.0f;
            Vector3 velocity(0.0f, fallSpeed, 0.0f);
            if (object != 0) {
                RenderMatrix matrix = GetRenderMatrix(object);
                matrix.m_matrix.pos.x = 0.0f;
                matrix.m_matrix.pos.y = 0.0f;
                matrix.m_matrix.pos.z = 0.0f;
                TransformInPlace(&velocity, reinterpret_cast<const Transform*>(&matrix));
                matrix.SetIdentity();
                mover->SetHeadingOffset(&matrix.m_matrix);
            }
            float upSpeed = mover->GetVelocity()->y;
            if (upSpeed > 0.0f) {
                velocity.y += upSpeed;
            }
            mover->SetVelocity(reinterpret_cast<const RwV3d*>(&velocity));
        }
        mover->ClearScriptFlags(MOVE_OPT_ROOT_MOVE);
        mover->SetGravityEnabled(true);
        if (animate != 0) {
            animate->m_rootFlags = 0;
        }
        if (object->m_collide != 0) {
            object->m_collide->m_object->m_moveMode = MOVE_STEP;
        }
    }
    if (m_padDelay > 0.0f) {
        m_padDelay -= a_dt;
    }
    if (CanWalk()) {
        if (m_padDelay < 0.01f && IsPadControlled()) {
            if (camera != 0) {
                RwMatrixTag* matrix = RwFrameGetLTM(camera->m_frame);
                rightX = matrix->right.x;
                rightZ = matrix->right.z;
                atX = matrix->at.x;
                atZ = matrix->at.z;
            }
            if (pad != 0) {
                float stickX = pad->GetAxis(0) / 127.0f;
                float stickY = pad->GetAxis(1) / 127.0f;
                if (camera != 0) {
                    Vector3 dir(0.0f, 0.0f, 0.0f);
                    Vector3 forward(atX, 0.0f, atZ);
                    Normalize(forward);
                    ScaleVector(forward, -stickY);
                    dir += forward;
                    Vector3 side(rightX, 0.0f, rightZ);
                    Normalize(side);
                    ScaleVector(side, -stickX);
                    dir += side;
                    dir *= m_topSpeed;
                    float run = m_animController.m_playSpeed;
                    float speed = run * sqrtf(dir.LengthSquared());
                    float top = m_topSpeed * run;
                    if (speed > top) {
                        speed = top;
                    }
                    if (speed < m_topSpeed / 10.0f) {
                        speed = 0.0f;
                    }
                    Normalize(dir);
                    mover->SetTopSpeed(speed);
                    if (speed > 0.000001f) {
                        mover->SetTarget(&dir);
                        mover->SetFlags(MOVE_STATE_TO_TARGET);
                    } else {
                        mover->SetFlags(0);
                    }
                }
                for (int i = ACTION_B_FA; i <= ACTION_B_FD; i++) {
                    if (WasPressed(pad, i)) {
                        IScript* script = object->m_script;
                        if (script != 0) {
                            if (gmCallScript::BeginObject("OnButtonPressed", &script->m_table,
                                                          script->GetUserObject(), true)) {
                                gmCallScript::Thread()->m_user = (int)object;
                                gmCallScript::AddParamInt(i - ACTION_B_FA);
                                gmCallScript::End();
                            }
                        }
                    }
                    if (WasReleased(pad, i)) {
                        IScript* script = object->m_script;
                        if (script != 0) {
                            if (gmCallScript::BeginObject("OnButtonReleased", &script->m_table,
                                                          script->GetUserObject(), true)) {
                                gmCallScript::Thread()->m_user = (int)object;
                                gmCallScript::AddParamInt(i - ACTION_B_FA);
                                gmCallScript::End();
                            }
                        }
                    }
                }
            } else {
                mover->SetFlags(0);
            }
        }
    } else {
        UpdateWithoutWalking(a_dt);
    }
    UpdateAnimations(&move, animate, object, mover, jumpAllowed, jumping, landed, a_dt, fallSpeed);
}

// Halfway between walking and running speed
static inline float GetWalkRunMidSpeed(const AnimControllerEntry* a_anims) {
    float walk = GetAnimMotionSpeed(a_anims[IThink_GenericPlayer::ANIM_WALK]);
    float run = GetAnimMotionSpeed(a_anims[IThink_GenericPlayer::ANIM_RUN]);
    return (walk + run) / 2.0f;
}

// 0x80194C1C
// Picks the animations from how it moves
void IThink_GenericPlayer::UpdateAnimations(const Vector3* a_move, IAnimate* a_animate,
                                            GameObject* a_object, IMoveBiPed* a_mover, bool a_jumpAllowed,
                                            bool a_jumping, bool a_landed, float a_dt, float a_fallSpeed)
{
    if (a_mover != 0 && a_mover->GetType() == 3) {
        bool taken = false;
        if (m_padDelay < 0.01f && IsPadControlled()) {
            taken = UpdateAnimationTakeover(a_dt);
        }
        m_isHurt &= !taken;
        if (a_animate != 0 && !taken) {
            UpdateInteractTarget(a_dt);
            float grip = a_mover->GetTotalGrip();
            if (sqrtf(a_mover->GetImpulse()->LengthSquared()) > 0.0f) {
                grip = 0.0f;
            }
            float speed = (1.0f - grip) * a_mover->GetSpeed();
            speed += grip * sqrtf(a_move->LengthSquared());
            if (speed < 0.1f) {
                speed = 0.0f;
            }
            if (m_isInAir) {
                if (a_landed) {
                    m_landWeight = 1.0f;
                    if (m_anims[ANIM_JUMP].m_weight > 0.0f) {
                        if (m_anims[ANIM_JUMP].m_blend != 0) {
                            m_landWeight = m_anims[ANIM_JUMP].GetPhase() - 0.5f;
                            m_landWeight *= 2.0f;
                            if (m_landWeight > 1.0f) {
                                m_landWeight = 1.0f;
                            }
                        }
                    }
                    if (static_cast<PlayerObject*>(a_object)->m_health > 0.0f) {
                        m_isLanding = true;
                        m_animController.FadeOutAll(0.0f);
                        if (m_anims[ANIM_RUN_LAND].m_anim == 0
                            || speed < GetWalkRunMidSpeed(m_anims)) {
                            m_isRunLanding = false;
                            if (m_anims[ANIM_LAND].m_anim == 0) {
                                m_isLanding = false;
                            }
                        } else {
                            m_isRunLanding = true;
                        }
                    }
                    m_isInAir = false;
                } else if (a_jumpAllowed) {
                    m_anims[ANIM_FALL].m_weight = 1.0f;
                }
            } else if (a_fallSpeed < -4.9f) {
                m_isInAir = true;
            }
            if (m_isLanding) {
                if (m_isRunLanding) {
                    m_anims[ANIM_RUN_LAND].m_weight = m_landWeight;
                    if (m_anims[ANIM_RUN_LAND].m_blend != 0 && m_anims[ANIM_RUN_LAND].GetPhase() > 0.95f) {
                        m_isLanding = false;
                    }
                } else {
                    m_anims[ANIM_LAND].m_weight = m_landWeight;
                    if (m_anims[ANIM_LAND].m_blend != 0 && m_anims[ANIM_LAND].GetPhase() > 0.95f) {
                        m_isLanding = false;
                    }
                }
            }
            bool hurt = false;
            if (a_jumpAllowed && (!m_isLanding || !(speed < 0.5f)) && !m_isInAir) {
                if (m_isHurt || m_anims[ANIM_HURT].m_lastWeight > 0.0f) {
                    m_isHurt = false;
                    if (m_anims[ANIM_HURT].GetPhase() < 0.9f) {
                        hurt = true;
                        m_anims[ANIM_HURT].m_weight = 1.0f;
                    }
                }
                if (!hurt) {
                    if (a_mover->GetFlags() & MOVE_STATE_STOP_TO_TURN) {
                        m_anims[ANIM_TURN].m_weight = 1.0f;
                    } else if (m_animController.BlendBySpeed(speed, &m_anims[ANIM_IDLE], &m_anims[ANIM_WALK])) {
                        if (speed > 0.001f) {
                            m_anims[ANIM_WALK].m_weight = 1.0f;
                            m_anims[ANIM_IDLE].m_weight = -1.0f;
                            a_animate->SetMotionSpeed(speed, BONE_SET_WALK);
                        }
                    } else if (!m_animController.BlendBySpeed(speed, &m_anims[ANIM_WALK], &m_anims[ANIM_RUN])
                               && m_animController.BlendBySpeed(speed, &m_anims[ANIM_RUN], 0)) {
                        a_animate->SetMotionSpeed(speed, BONE_SET_RUN);
                    }
                }
            }
            m_animController.EndUpdate();
        }
    }
}

// 0x801952F0
void IThink_GenericPlayer::NameAnimations()
{
    m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_IDLE].m_name = "Idle";
    m_anims[ANIM_WALK].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WALK].m_name = "Walk";
    m_anims[ANIM_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_RUN].m_name = "Run";
    m_anims[ANIM_TURN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_TURN].m_name = "Turn";
    m_anims[ANIM_JUMP].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_JUMP].m_blendInTime = 0.0f;
    m_anims[ANIM_JUMP].m_blendOutTime = 20.0f;
    m_anims[ANIM_JUMP].m_name = "Jump";
    m_anims[ANIM_LAND].m_blendInTime = 0.01f;
    m_anims[ANIM_LAND].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_LAND].m_blendOutTime = GetBlendOutTime();
    m_anims[ANIM_LAND].m_name = "Land";
    m_anims[ANIM_RUN_LAND].m_blendInTime = 0.01f;
    m_anims[ANIM_RUN_LAND].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_RUN_LAND].m_blendOutTime = 0.1f;
    m_anims[ANIM_RUN_LAND].m_name = "RunLand";
    m_anims[ANIM_FALL].m_blendInTime = 0.5f;
    m_anims[ANIM_FALL].m_flags = ANIM_CYCLE;
    m_anims[ANIM_FALL].m_name = "Fall";
    m_anims[ANIM_HURT].m_flags = ANIM_BLEND_OUT_AFTER | ANIM_NO_ROOT_Z;
    m_anims[ANIM_HURT].m_blendInTime = 0.0f;
    m_anims[ANIM_HURT].m_name = "Hurt";
}

// 0x80195464
void IThink_GenericPlayer::OnAnimationEvent(AnimControllerEntry* a_anim, const char* a_event)
{
    IThinkPlayer::OnAnimationEvent(a_anim, a_event);
    if (strcmp(a_event, "footstep") == 0) {
        // empty: only the compare is left in the original
    }
}

// NULL if the script's object isn't a GenericPlayer
static inline IThink_GenericPlayer* GetGenericPlayer(gmThread* a_thread)
{
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_GENERIC_PLAYER) {
        return 0;
    }
    return static_cast<IThink_GenericPlayer*>(object->m_think);
}

// 0x801954A4
// GenericPlayer_SetScriptedState(on): takes the player's movement away, or gives it back
int gmfGenericPlayer_SetScriptedState(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(0);
    GM_CHECK_INT_PARAM(on, 0);
    IThink_GenericPlayer* part = GetGenericPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (on) {
        if (part->m_state != IThink_GenericPlayer::STATE_SCRIPTED) {
            if (part->GetPlayerObject()->m_move->GetType() == 3) {
                IMoveBiPed* mover =
                    static_cast<IMoveBiPed*>(part->GetPlayerObject()->m_move);
                mover->SetScriptFlags(0);
                const AnimControllerEntry& run = part->m_anims[IThink_GenericPlayer::ANIM_RUN];
                mover->SetTopSpeed(run.m_anim != 0 ? run.m_anim->m_motionSpeed : 0.0f);
                mover->SetFlags(0);
            }
            static_cast<PlayerObject*>(static_cast<GameObject*>(part->GetPlayerObject()))->m_isInvulnerable =
                true;
            part->GetPlayerObject()->m_render->Enable(true);
            part->m_state = IThink_GenericPlayer::STATE_SCRIPTED;
        }
    } else if (part->m_state != IThink_GenericPlayer::STATE_NORMAL) {
        if (part->GetPlayerObject()->m_move->GetType() == 3) {
            IMoveBiPed* mover = static_cast<IMoveBiPed*>(part->GetPlayerObject()->m_move);
            mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED);
            mover->SetTopSpeed(0.0f);
            mover->SetFlags(0);
        }
        part->m_isHurt = false;
        static_cast<PlayerObject*>(static_cast<GameObject*>(part->GetPlayerObject()))->m_isInvulnerable = false;
        part->m_state = IThink_GenericPlayer::STATE_NORMAL;
    }
    return GM_OK;
}

static gmFunctionEntry s_genericPlayerLib[] = {
    {"GenericPlayer_SetScriptedState", gmfGenericPlayer_SetScriptedState},
};

// 0x801956BC
void BindGenericPlayerLib(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_genericPlayerLib, ARRAY_SIZE(s_genericPlayerLib));
}

