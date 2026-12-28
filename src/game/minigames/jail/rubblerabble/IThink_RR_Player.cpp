// Rubble Rabble: The think part of the players' objects (IThink_RR_Player): it walks a character
// along their end of the conveyer by the pad (or chases rocks, when it's a computer player), swings
// the hammer, pulls the lever and chokes. With it is the script function RR_Player_SetScriptedState.
// The file name is made up (the original's isn't known). The script function's name is real; the
// other names are made up.
#include "game/minigames/jail/rubblerabble/IThink_RR_Player.h"
#include "game/minigames/jail/rubblerabble/IThink_RR_Conveyer.h"
#include "game/util/RenderMatrix.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IPfx.h"
#include "game/rendering/Viewport.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/memory/EngineHeap.h"
#include "engine/camera/Camera.h"
#include "engine/world/World.h"
#include "game/system/GameObjectType.h"
#include "game/system/CallScriptFunction.h"
#include "engine/macros.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "engine/world/ObjectWorld.h"
#include <new>
#include <math.h>

// The buttons that swing the hammer
enum {
    BUTTON_SWING_A = 0x49,  // A
    BUTTON_SWING_B = 0x4A,  // B
    BUTTON_SWING_C = 0x4B,  // X
    BUTTON_SWING_D = 0x4C   // Y
};

// The vector's default constructor, inline here (the original never calls it)
inline Vector3::Vector3() {}

static inline void CopyPosition(const RenderMatrix& a_matrix, Vector3& a_position) {
    a_position.x = a_matrix.m_matrix.pos.x;
    a_position.y = a_matrix.m_matrix.pos.y;
    a_position.z = a_matrix.m_matrix.pos.z;
}

static inline GameObject* GetObjectOf(IThinkPlayer* a_think) {
    return a_think->GetPlayerObject();
}

static inline IAnimate* GetAnimatePart(GameObject* a_object) {
    return a_object->m_animate;
}

// The object's think part, or NULL if it isn't a character of this minigame
static inline IThink_RR_Player* GetRRPlayerThink(GameObject* a_object) {
    if (a_object != 0 && a_object->GetType() == GOT_RR_PLAYER) {
        return (IThink_RR_Player*)a_object->m_think;
    }
    return 0;
}

// 0x80117AE0
IThink_RR_Player::~IThink_RR_Player() {}

// 0x80117B64
// Makes a character's think part from its object's data
IThink_RR_Player* CreateIThink_RR_Player(GameObject* a_object, ObjectData* a_data) {
    IThink_RR_Player* think = (IThink_RR_Player*)MemAlloc(sizeof(IThink_RR_Player), 0);
    new (think) IThink_RR_Player;
    think->SetOwner(a_object);
    IThink_RR_PlayerData* data = (IThink_RR_PlayerData*)a_data;
    think->SetUp(data, true);
    think->m_state = IThink_RR_Player::STATE_NORMAL;
    think->m_places.m_leftMarkerName = data->m_leftMarkerName;
    think->m_places.m_rightMarkerName = data->m_rightMarkerName;
    think->m_places.m_conveyerName = data->m_conveyerName;
    think->m_places.m_halfWidth = 1.0f;
    think->m_actions.m_swingHitTimes[0] = data->m_swingHitTimes[0];
    think->m_actions.m_swingHitTimes[1] = data->m_swingHitTimes[1];
    think->m_actions.m_swingHitTimes[2] = data->m_swingHitTimes[2];
    think->m_actions.m_swingHitTimes[3] = data->m_swingHitTimes[3];
    think->m_actions.m_chokeTimes = data->m_chokeTimes;
    think->m_actions.m_startMatrix = GetRenderMatrix(a_object);
    CopyPosition(think->m_actions.m_startMatrix, think->m_places.m_center);
    think->m_actions.m_swingSpeed = data->m_swingSpeed;
    think->m_computer.m_chaseDuration = data->m_chaseDuration;
    BindRRPlayerLib(g_scriptMachine);
    return think;
}

// 0x80117DF8
void IThink_RR_Player::Release() {
    this->~IThink_RR_Player();
    MemFree(this);
}

// 0x80117E3C
// Finds the two markers the character stays between and the conveyer they work at, and joins the
// conveyer
bool IThink_RR_Player::Activate() {
    IThinkPlayer::Activate();
    GameObject* left = IComponent::m_owner->m_world->FindObject(m_places.m_leftMarkerName);
    GameObject* right = IComponent::m_owner->m_world->FindObject(m_places.m_rightMarkerName);
    if (left != 0 && right != 0) {
        Vector3 leftPosition = RwPositionOf(left);
        Vector3 rightPosition = RwPositionOf(right);
        m_places.m_center = (leftPosition + rightPosition) * 0.5f;
        m_places.m_halfWidth = m_places.m_center.x - leftPosition.x;
    }
    GameObject* conveyer = IComponent::m_owner->m_world->FindObject(m_places.m_conveyerName);
    if (conveyer != 0 && conveyer->GetType() == GOT_RR_CONVEYER) {
        m_places.m_conveyer = conveyer;
        IThink_RR_Conveyer* conveyerThink = (IThink_RR_Conveyer*)conveyer->m_think;
        if (conveyerThink != 0) {
            conveyerThink->AddPlayer(IComponent::m_owner);
        }
    }
    return true;
}

// 0x80117F58
// Changes the state (State): leaves the old one and starts the new one
void IThink_RR_Player::SetState(int a_state) {
    if (a_state == m_state) {
        return;
    }
    switch (m_state) {
    case STATE_NORMAL:
        break;
    case STATE_SCRIPTED: {
        IMoveBiPed* mover = static_cast<IMoveBiPed*>(IComponent::m_owner->m_move);
        mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
        mover->SetTopSpeed(0.0f);
        mover->SetFlags(0);
        break;
    }
    default:
        break;
    }
    switch (a_state) {
    case STATE_NORMAL:
        break;
    case STATE_SCRIPTED: {
        IMoveBiPed* mover = static_cast<IMoveBiPed*>(IComponent::m_owner->m_move);
        mover->SetScriptFlags(MOVE_OPT_UNSCALED);
        float speed = m_anims[ANIM_RUN].m_anim != 0 ? m_anims[ANIM_RUN].m_anim->m_motionSpeed : 0.0f;
        mover->SetTopSpeed(speed);
        mover->SetFlags(0);
        if (m_motion.m_isMoving) {
            m_motion.m_isMoving = false;
            {
                IScript* script = IComponent::m_owner->m_script;
                if (gmCallScript::BeginObject("OnStopMoving", &script->m_table, script->GetUserObject(), false)) {
                    gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                    gmCallScript::End();
                }
            }
        }
        break;
    }
    case STATE_SWING:
        m_actions.m_swingStep = 0;
        break;
    case STATE_LEVER:
        m_actions.m_leverStep = 0;
        break;
    case STATE_CHOKE:
        m_actions.m_chokeStep = 0;
        break;
    }
    m_state = a_state;
}

// 0x801182A8
void IThink_RR_Player::Update(float a_dt) {
    switch (m_state) {
    case STATE_NORMAL:
        UpdateNormal(a_dt);
        break;
    default:
        UpdateScripted();
        break;
    case STATE_SWING:
        UpdateSwing();
        break;
    case STATE_CHOKE:
        UpdateChoke();
        break;
    case STATE_LEVER:
        UpdateLever();
        break;
    }
    KeepOnTrack();
}

// 0x8011832C
// Moves the character by the pad (along the camera's axes) and swings the hammer on a button. A
// computer player is moved by UpdateComputer.
void IThink_RR_Player::UpdateNormal(float a_dt) {
    GameObject* object = GetObjectOf(this);
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    IAnimate* animate = GetAnimatePart(object);
    UpdateTopSpeed(&m_anims[ANIM_RUN]);
    if (m_padIndex >= 0) {
        Viewport* view = ViewportAt(m_viewIndex);
        Camera* camera = view != 0 ? view->GetCamera() : 0;
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            float stickX = pad->GetAxis(0) / 127.0f;
            float stickY = pad->GetAxis(1) / 127.0f;
            if (camera != 0) {
                // The stick's direction along the camera's forward and right, kept flat
                RwMatrixTag* ltm = RwFrameGetLTM(camera->m_frame);
                Vector3 forward(ltm->at);
                Vector3 right(ltm->right);
                Vector3 move(0.0f, 0.0f, 0.0f);
                Vector3 flat;
                flat = forward;
                flat.y = 0.0f;
                Normalize(flat);
                flat *= -stickY;
                move += flat;
                flat = right;
                flat.y = 0.0f;
                Normalize(flat);
                flat *= -stickX;
                move += flat;
                move *= m_topSpeed;
                float playSpeed = m_animController.m_playSpeed;
                move.z = 0.0f;
                float speed = playSpeed * sqrtf(move.LengthSquared());
                float maxSpeed = m_topSpeed * playSpeed;
                if (speed > maxSpeed) {
                    speed = maxSpeed;
                }
                if (speed < m_topSpeed / 10.0f) {
                    speed = 0.0f;
                }
                Normalize(move);
                float startX = object->m_frame->modelling.pos.x;
                mover->SetTopSpeed(speed);
                if (speed > 0.000001f) {
                    if (!m_motion.m_isMoving) {
                        m_motion.m_isMoving = true;
                        {
                            IScript* script = object->m_script;
                            if (gmCallScript::BeginObject("OnStartMoving", &script->m_table, script->GetUserObject(), false)) {
                                gmCallScript::Thread()->m_user = (int)object;
                                gmCallScript::End();
                            }
                        }
                    }
                    Normalize(move);
                    m_motion.m_speed = speed;
                    m_motion.m_direction = move;
                    move *= m_motion.m_speed * a_dt;
                    move.y = 0.0f;
                    // Keeps the character between the markers
                    float offset = (startX + move.x) - m_places.m_center.x;
                    if (offset > m_places.m_halfWidth) {
                        move.x -= offset - m_places.m_halfWidth;
                    } else if (offset < -m_places.m_halfWidth) {
                        move.x += fabsf(offset) - m_places.m_halfWidth;
                    }
                    mover->MoveBy(&move, true);
                } else if (fabsf(m_motion.m_speed) > 0.000001f) {
                    if (!m_motion.m_isYielding) {
                        m_motion.m_speed = 0.0f;
                    } else {
                        move = m_motion.m_direction * m_topSpeed * a_dt;
                        move.y = 0.0f;
                        mover->MoveBy(&move, true);
                    }
                } else if (m_motion.m_isMoving) {
                    m_motion.m_isMoving = false;
                    {
                        IScript* script = object->m_script;
                        if (gmCallScript::BeginObject("OnStopMoving", &script->m_table, script->GetUserObject(), false)) {
                            gmCallScript::Thread()->m_user = (int)object;
                            gmCallScript::End();
                        }
                    }
                }
                move = Vector3(0.0f, 0.0f, 1.0f);
                mover->SetTarget(&move);
                mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
            }
            if (!m_motion.m_isYielding) {
                if (pad->JustPressed(BUTTON_SWING_A) || pad->JustPressed(BUTTON_SWING_B) ||
                    pad->JustPressed(BUTTON_SWING_C) || pad->JustPressed(BUTTON_SWING_D)) {
                    SetState(STATE_SWING);
                }
            }
        } else {
            mover->SetFlags(0);
        }
        m_animController.BeginUpdate(animate);
        UpdateMoveAnims(mover, animate);
        m_animController.EndUpdate();
        return;
    }
    UpdateComputer(a_dt);
    m_animController.BeginUpdate(animate);
    UpdateMoveAnims(mover, animate);
    m_animController.EndUpdate();
}

// 0x80119244
// The scripted state: only the walk and run animations follow the mover
void IThink_RR_Player::UpdateScripted() {
    GameObject* object = IComponent::m_owner;
    IAnimate* animate = object->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    m_animController.BeginUpdate(animate);
    UpdateMoveAnims(mover, animate);
    m_animController.EndUpdate();
}

// 0x801192AC
// The swing: at the hit time the hammer hits the rocks in reach. Next to the lever with a rock jammed,
// the button pulls the lever instead.
void IThink_RR_Player::UpdateSwing() {
    GameObject* object = IComponent::m_owner;
    IAnimate* animate = object->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    GameObject* conveyerObject = GetObject(m_places.m_conveyer);
    IThink_RR_Conveyer* conveyerThink = 0;
    if (conveyerObject != 0 && conveyerObject->GetType() == GOT_RR_CONVEYER) {
        conveyerThink = (IThink_RR_Conveyer*)conveyerObject->m_think;
    }
    switch (m_actions.m_swingStep) {
    case 0:
        if (conveyerThink != 0 && conveyerThink->CanPullLever(object)) {
            SetState(STATE_LEVER);
            break;
        }
        m_actions.m_swingHit = 3;
        m_actions.m_swingAnim = &m_anims[ANIM_SWING];
        SetPosition(m_actions.m_startMatrix, RwPositionOf(object));
        SetObjectTransform(object, m_actions.m_startMatrix);
        mover->SetFlags(0);
        mover->SetSpeed(0.0f);
        m_animController.BeginUpdate(animate);
        m_animController.FadeOutAll(0.01f);
        m_actions.m_swingAnim->m_weight = 1.0f;
        m_actions.m_swingAnim->SetSpeed(m_actions.m_swingSpeed);
        m_animController.EndUpdate();
        m_actions.m_swingStep = 1;
        {
            IScript* script = GetScriptOf(object);
            if (gmCallScript::BeginObject("OnSwingPick", &script->m_table, script->GetUserObject(), false)) {
                gmCallScript::Thread()->m_user = (int)object;
                gmCallScript::End();
            }
        }
        break;
    case 1:
        if (m_actions.m_swingAnim->GetPhase() > m_actions.m_swingHitTimes[m_actions.m_swingHit]) {
            if (conveyerThink != 0) {
                conveyerThink->HitRocks(object, GetCurveValue(CURVE_SWING_FORCE, false, m_difficulty));
            }
            m_actions.m_swingStep = 2;
        }
        m_animController.BeginUpdate(animate);
        m_actions.m_swingAnim->m_weight = 1.0f;
        m_actions.m_swingAnim->SetSpeed(m_actions.m_swingSpeed);
        m_animController.EndUpdate();
        break;
    case 2:
    default:
        SetState(STATE_NORMAL);
        break;
    }
}

// 0x801196F4
// Pulling the lever: goes to the lever and plays the animation, which ejects the jammed rock a third
// of the way through
void IThink_RR_Player::UpdateLever() {
    GameObject* object = IComponent::m_owner;
    IAnimate* animate = object->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    GameObject* conveyerObject = GetObject(m_places.m_conveyer);
    IThink_RR_Conveyer* conveyerThink = 0;
    if (conveyerObject != 0 && conveyerObject->GetType() == GOT_RR_CONVEYER) {
        conveyerThink = (IThink_RR_Conveyer*)conveyerObject->m_think;
        Vector3 toLever;
        conveyerThink->GetLeverPosition(object, &toLever);
        toLever -= RwPositionOf(object);
        toLever.y = 0.0f;
        mover->MoveBy(&toLever, false);
    }
    switch (m_actions.m_leverStep) {
    case 0:
        mover->SetFlags(0);
        mover->SetSpeed(0.0f);
        m_motion.m_speed = 0.0f;
        m_animController.BeginUpdate(animate);
        m_animController.FadeOutAll(0.01f);
        m_anims[ANIM_LEVER].m_weight = 1.0f;
        m_animController.EndUpdate();
        m_actions.m_leverStep = 1;
        {
            IScript* script = object->m_script;
            if (gmCallScript::BeginObject("OnPullLever", &script->m_table, script->GetUserObject(), false)) {
                gmCallScript::Thread()->m_user = (int)object;
                gmCallScript::End();
            }
        }
        break;
    case 1:
        if (m_anims[ANIM_LEVER].GetPhase() > 0.3f) {
            m_actions.m_leverStep = 2;
            if (conveyerThink != 0) {
                conveyerThink->CallOnEjected();
            }
        }
        m_animController.BeginUpdate(animate);
        m_anims[ANIM_LEVER].m_weight = 1.0f;
        m_animController.EndUpdate();
        break;
    case 2:
        if (m_anims[ANIM_LEVER].GetPhase() > 0.975f) {
            SetState(STATE_NORMAL);
            {
                IScript* script = object->m_script;
                if (gmCallScript::BeginObject("OnReleaseLever", &script->m_table, script->GetUserObject(), false)) {
                    gmCallScript::Thread()->m_user = (int)object;
                    gmCallScript::End();
                }
            }
        }
        m_animController.BeginUpdate(animate);
        m_anims[ANIM_LEVER].m_weight = 1.0f;
        m_animController.EndUpdate();
        break;
    default:
        SetState(STATE_NORMAL);
        break;
    }
}

// 0x80119D24
// Choking (the horse apple's cloud): plays the start animation, m_chokeTimes loops of the choke and
// the end
void IThink_RR_Player::UpdateChoke() {
    GameObject* object = IComponent::m_owner;
    IAnimate* animate = GetAnimatePart(object);
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    switch (m_actions.m_chokeStep) {
    case 0:
        mover->SetFlags(0);
        mover->SetSpeed(0.0f);
        m_animController.BeginUpdate(animate);
        m_animController.FadeOutAll(0.01f);
        m_anims[ANIM_CHOKE_START].m_weight = 1.0f;
        m_animController.EndUpdate();
        m_actions.m_chokeCount = 0;
        m_actions.m_chokeStep = 1;
        break;
    case 1:
        if (m_anims[ANIM_CHOKE_START].GetPhase() > 0.975f) {
            m_animController.BeginUpdate(animate);
            m_anims[ANIM_CHOKE].m_weight = 1.0f;
            m_actions.m_chokeStep = 2;
            m_animController.EndUpdate();
            break;
        }
        m_animController.BeginUpdate(animate);
        m_anims[ANIM_CHOKE_START].m_weight = 1.0f;
        m_animController.EndUpdate();
        break;
    case 2:
        if (m_anims[ANIM_CHOKE].GetPhase() > 0.5f) {
            m_actions.m_chokeCount++;
            if (m_actions.m_chokeCount < m_actions.m_chokeTimes) {
                m_actions.m_chokeStep = 3;
            } else {
                m_actions.m_chokeStep = 4;
            }
        }
        m_animController.BeginUpdate(animate);
        m_anims[ANIM_CHOKE].m_weight = 1.0f;
        m_animController.EndUpdate();
        break;
    case 3:
        if (m_anims[ANIM_CHOKE].GetPhase() < 0.5f) {
            m_actions.m_chokeStep = 2;
        }
        m_animController.BeginUpdate(animate);
        m_anims[ANIM_CHOKE].m_weight = 1.0f;
        m_animController.EndUpdate();
        break;
    case 4: {
        float phase = m_anims[ANIM_CHOKE].GetPhase();
        m_animController.BeginUpdate(animate);
        if (phase < 0.5f || phase > 0.975f) {
            m_actions.m_chokeStep = 5;
            m_anims[ANIM_CHOKE_END].m_weight = 1.0f;
        } else {
            m_anims[ANIM_CHOKE].m_weight = 1.0f;
        }
        m_animController.EndUpdate();
        break;
    }
    case 5:
        if (m_anims[ANIM_CHOKE_END].GetPhase() > 0.975f) {
            m_actions.m_chokeStep = -1;
            m_animController.BeginUpdate(animate);
            m_anims[ANIM_IDLE].m_weight = 1.0f;
            m_animController.EndUpdate();
            break;
        }
        m_animController.BeginUpdate(animate);
        m_anims[ANIM_CHOKE_END].m_weight = 1.0f;
        m_animController.EndUpdate();
        break;
    default:
        SetState(STATE_NORMAL);
        break;
    }
}

// 0x8011A060
// Names the animations
void IThink_RR_Player::NameAnimations() {
    m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_IDLE].m_name = "Idle";
    m_anims[ANIM_WALK].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WALK].m_name = "Walk";
    m_anims[ANIM_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_RUN].m_name = "Run";
    m_anims[ANIM_TURN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_TURN].m_name = "Turn";
    m_anims[ANIM_SWING].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_SWING].m_name = "Swing";
    m_anims[ANIM_SWING].m_blendOutTime = 0.5f;
    m_anims[ANIM_CHOKE_START].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_CHOKE_START].m_name = "ChokeStart";
    m_anims[ANIM_CHOKE_START].m_blendOutTime = 0.5f;
    m_anims[ANIM_CHOKE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_CHOKE].m_name = "Choke";
    m_anims[ANIM_CHOKE_END].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_CHOKE_END].m_name = "ChokeEnd";
    m_anims[ANIM_CHOKE_END].m_blendOutTime = 0.5f;
    m_anims[ANIM_LEVER].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_LEVER].m_name = "Lever";
    m_anims[ANIM_LEVER].m_blendOutTime = 0.5f;
}

// 0x8011A1A4
// Blends the turn, or idle, walk and run by the mover's speed, and tells the animate part the motion
// speed
void IThink_RR_Player::UpdateMoveAnims(IMoveBiPed* a_mover, IAnimate* a_animate) {
    const Vector3* velocity = a_mover->GetActualVelocity();
    Vector3 groundVelocity(velocity->x, 0.0f, velocity->z);
    float speed = sqrtf(groundVelocity.LengthSquared());
    if (a_mover->GetFlags() & MOVE_STATE_STOP_TO_TURN) {
        m_anims[ANIM_TURN].m_weight = 1.0f;
    } else if (m_animController.BlendBySpeed(speed, &m_anims[ANIM_IDLE], &m_anims[ANIM_WALK])) {
        if (speed > 0.001f) {
            m_anims[ANIM_WALK].m_weight = 1.0f;
            m_anims[ANIM_IDLE].m_weight = -1.0f;
            a_animate->SetMotionSpeed(speed, BONE_SET_WALK);
        }
    } else if (!m_animController.BlendBySpeed(speed, &m_anims[ANIM_WALK], &m_anims[ANIM_RUN]) &&
               m_animController.BlendBySpeed(speed, &m_anims[ANIM_RUN], 0)) {
        a_animate->SetMotionSpeed(speed, BONE_SET_RUN);
    }
}

// 0x8011A3C4
// Keeps the character on their line between the markers, and makes one of the two step aside when
// they're close
void IThink_RR_Player::KeepOnTrack() {
    GameObject* object = IComponent::m_owner;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    if (mover == 0) {
        return;
    }
    const RwV3d& position = RwPositionOf(object);
    float startX = position.x;
    Vector3 move(m_places.m_center.x - startX, m_places.m_center.y - position.y, m_places.m_center.z - position.z);
    float toCenterX = move.x;
    move.y = 0.0f;
    move.x = 0.0f;
    mover->MoveBy(&move, true);
    bool wasYielding = m_motion.m_isYielding;
    m_motion.m_isYielding = false;
    GameObject* conveyerObject = GetObject(m_places.m_conveyer);
    if (conveyerObject != 0 && conveyerObject->GetType() == GOT_RR_CONVEYER) {
        GameObject* otherPlayer = ((IThink_RR_Conveyer*)conveyerObject->m_think)->GetOtherPlayer(object);
        if (otherPlayer != 0 && fabsf(RwPositionOf(otherPlayer).x - startX) < 0.75f) {
            IThink_RR_Player* otherThink = (IThink_RR_Player*)otherPlayer->m_think;
            if (wasYielding) {
                m_motion.m_isYielding = true;
            } else if (otherThink->m_state != STATE_NORMAL) {
                m_motion.m_isYielding = true;
                otherThink->m_motion.m_isYielding = false;
            } else if (m_state != STATE_NORMAL) {
                otherThink->m_motion.m_isYielding = true;
                m_motion.m_isYielding = false;
            } else if (!otherThink->m_motion.m_isYielding) {
                if (m_motion.m_speed >= 0.000001f) {
                    if (otherThink->m_motion.m_speed < 0.000001f) {
                        m_motion.m_isYielding = true;
                    } else if (m_motion.m_direction.x > 0.0f && otherThink->m_motion.m_direction.x < 0.0f) {
                        m_motion.m_isYielding = true;
                    } else if ((m_motion.m_direction.x > 0.0f && otherThink->m_motion.m_direction.x > 0.0f) ||
                               (m_motion.m_direction.x < 0.0f && otherThink->m_motion.m_direction.x < 0.0f)) {
                        if (RandRange(0.0f, 1.0f) > 0.5f) {
                            m_motion.m_isYielding = true;
                        } else {
                            otherThink->m_motion.m_isYielding = true;
                        }
                    } else {
                        otherThink->m_motion.m_isYielding = true;
                    }
                }
            }
        }
    }
    if (m_motion.m_isYielding) {
        Vector3 aside(0.0f, 0.0f, -0.5f);
        mover->MoveBy(&aside, true);
    }
    if (toCenterX > m_places.m_halfWidth) {
        move = Vector3(toCenterX - m_places.m_halfWidth, 0.0f, 0.0f);
        mover->MoveBy(&move, false);
    } else if (toCenterX < -m_places.m_halfWidth) {
        move = Vector3(toCenterX + m_places.m_halfWidth, 0.0f, 0.0f);
        mover->MoveBy(&move, false);
    }
}

// 0x8011A704
// A computer player: picks a rock every so often, walks to where it'll be and swings; now and then
// smacks a horse apple in reach. With no rock to hit, keeps out of the other character's way.
void IThink_RR_Player::UpdateComputer(float a_dt) {
    bool swingAtApples = false;
    m_computer.m_appleSwingTimer += a_dt * GetCurveValue(CURVE_APPLE_SMACKING, false, m_difficulty);
    if (m_computer.m_appleSwingTimer > 1.0f) {
        m_computer.m_appleSwingTimer -= 1.0f;
        swingAtApples = true;
    }
    GameObject* object = IComponent::m_owner;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    Vector3 position = RwPositionOf(object);
    GameObject* conveyerObject = GetObject(m_places.m_conveyer);
    IThink_RR_Conveyer* conveyerThink = 0;
    mover->SetScriptFlags(MOVE_OPT_UNSCALED);
    mover->SetTopSpeed(m_topSpeed);
    if (conveyerObject != 0 && conveyerObject->GetType() == GOT_RR_CONVEYER) {
        conveyerThink = (IThink_RR_Conveyer*)conveyerObject->m_think;
    }
    GameObject* rock = 0;
    float rockSpeed = 0.0f;
    m_computer.m_chaseTime += a_dt;
    if (m_computer.m_chaseTime < m_computer.m_chaseDuration * GetCurveValue(CURVE_SPEED, false, m_difficulty)) {
        rock = GetObject(m_computer.m_rock);
    } else if (conveyerThink != 0) {
        float sizeWeight = GetCurveValue(CURVE_SIZE_PLANNING, false, m_difficulty);
        rock = conveyerThink->FindBestRock(object, conveyerThink->GetOtherPlayer(object), &rockSpeed, sizeWeight);
        m_computer.m_rock = rock;
        m_computer.m_chaseTime = 0.0f;
    }
    bool isStill = true;
    if (rock != 0) {
        // Where the rock will be when the hammer comes down
        Vector3 target;
        CopyPosition(rock, target);
        target.z = position.z;
        float leadFactor = GetCurveValue(CURVE_TARGET_LEADING, false, m_difficulty);
        float swingTime = m_anims[ANIM_SWING].m_anim != 0 ? m_anims[ANIM_SWING].m_anim->m_duration : 0.0f;
        Vector3 velocity = object->m_frame->modelling.at;
        float lead = leadFactor * (m_actions.m_swingHitTimes[0] * swingTime);
        lead *= rockSpeed;
        velocity *= mover->GetSpeed();
        lead -= velocity.x * a_dt;
        target.x += lead;
        mover->SetTarget(&target);
        isStill = false;
        target -= position;
        target.y = 0.0f;
        if (sqrtf(target.LengthSquared()) < m_motion.m_speed * a_dt) {
            SetState(STATE_SWING);
        }
        if (swingAtApples && conveyerThink != 0 && conveyerThink->IsHorseAppleInReach(object)) {
            SetState(STATE_SWING);
        }
    } else {
        // No rock to hit: keeps clear of the other character if they're after one
        bool otherHasRock = false;
        GameObject* otherPlayer = 0;
        if (conveyerThink != 0) {
            otherPlayer = conveyerThink->GetOtherPlayer(object);
            if (otherPlayer != 0 &&
                conveyerThink->FindBestRock(otherPlayer, object, &rockSpeed,
                                            GetCurveValue(CURVE_SIZE_PLANNING, false, m_difficulty)) != 0) {
                otherHasRock = true;
            }
        }
        if (otherHasRock) {
            Vector3 target;
            CopyPosition(otherPlayer, target);
            Vector3 fromOther = RwPositionOf(object);
            fromOther -= target;
            float distance = sqrtf(fromOther.LengthSquared());
            if (distance > 1.5f) {
                fromOther *= 1.0f / distance;
                fromOther *= 1.5f;
                target += fromOther;
                isStill = false;
                mover->SetTarget(&target);
            }
        }
    }
    if (!isStill) {
        mover->SetFlags(0);
        if (!m_motion.m_isMoving) {
            m_motion.m_isMoving = true;
            {
                IScript* script = GetScriptOf(object);
                if (gmCallScript::BeginObject("OnStartMoving", &script->m_table, script->GetUserObject(), false)) {
                    gmCallScript::Thread()->m_user = (int)object;
                    gmCallScript::End();
                }
            }
        }
        const Vector3* goal = mover->GetTarget();
        Vector3 step(goal->x - position.x, goal->y - position.y, goal->z - position.z);
        Normalize(step);
        m_motion.m_speed = mover->GetTopSpeed();
        m_motion.m_direction = step;
        step *= m_motion.m_speed * a_dt;
        step.y = 0.0f;
        mover->MoveBy(&step, true);
    } else if (fabsf(m_motion.m_speed) > 0.000001f) {
        if (!m_motion.m_isYielding) {
            m_motion.m_speed = 0.0f;
        } else {
            Vector3 step = m_motion.m_direction * mover->GetTopSpeed() * a_dt;
            step.y = 0.0f;
            mover->MoveBy(&step, true);
        }
    } else if (m_motion.m_isMoving) {
        m_motion.m_isMoving = false;
        {
            IScript* script = GetScriptOf(object);
            if (gmCallScript::BeginObject("OnStopMoving", &script->m_table, script->GetUserObject(), false)) {
                gmCallScript::Thread()->m_user = (int)object;
                gmCallScript::End();
            }
        }
    }
    Vector3 faceTarget(0.0f, 0.0f, 1.0f);
    faceTarget += position;
    mover->SetTarget(&faceTarget);
    mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
}

// 0x8011B458
// RR_Player_SetScriptedState(on): puts the character in or out of its scripted state
int gmfRR_Player_SetScriptedState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_RR_Player* think = GetRRPlayerThink(object);
    if (think == 0) {
        return GM_EXCEPTION;
    }
    if (on != 0) {
        think->SetState(IThink_RR_Player::STATE_SCRIPTED);
    } else {
        think->SetState(IThink_RR_Player::STATE_NORMAL);
    }
    return GM_OK;
}

gmFunctionEntry s_RR_PlayerLib[] = {
    {"RR_Player_SetScriptedState", gmfRR_Player_SetScriptedState},
};

// 0x8011B534
// Registers the script function
void BindRRPlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_RR_PlayerLib, ARRAY_SIZE(s_RR_PlayerLib));
}
