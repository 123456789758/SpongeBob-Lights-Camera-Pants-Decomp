// Surface Tension: The players: walking by pad or by itself, winding up and dashing, swiping at
// bubbles, falling down holes, being knocked about, trapped and zapped, and keeping score; also the
// scripts' functions for them.
// The file name is made up (the original's isn't known). The script parts of the gmf names are
// real; the other names are made up.
#include "game/system/SBLevel.h"
#include "game/minigames/chumbucket/surfacetension/IThink_ST_Player.h"
#include "game/util/RenderMatrix.h"
#include "game/minigames/chumbucket/surfacetension/IThink_ST_BubbleManager.h"
#include "game/UnlockIds.h"
#include "engine/physics/Transform.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/physics/CollisionObject.h"
#include "engine/physics/ZoneCollisionWorld.h"
#include "engine/physics/CollisionWorld.h"
#include "engine/system/GameLoop.h"
#include "engine/camera/Camera.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveJitter.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/sound/SoundManager.h"
#include "game/rendering/Viewport.h"
#include "engine/memory/EngineHeap.h"
#include "engine/files/CodeModule.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <new>
#include "engine/physics/SphereTests.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include "engine/world/ObjectWorld.h"

inline Vector3::Vector3() {}

// The stick along an axis, -1 to 1
static inline float GetStickAxis(Gamepad* a_pad, int a_axis) {
    signed char value = a_pad->GetAxis(a_axis);
    return value / 127.0f;
}

static inline Vector3 LerpVector(const Vector3& a_from, const Vector3& a_to, float a_fraction) {
    float newX = a_from.x + a_fraction * (a_to.x - a_from.x);
    float newY = a_from.y + a_fraction * (a_to.y - a_from.y);
    float newZ = a_from.z + a_fraction * (a_to.z - a_from.z);
    return Vector3(newX, newY, newZ);
}

static inline float ProbeDot(const IThinkPlayerProbe& a_probe, const Vector3& a_vector) {
    return a_probe.m_dirX * a_vector.x + a_probe.m_dirY * a_vector.y + a_probe.m_dirZ * a_vector.z;
}

static inline void MoveObjectTo(GameObject* a_object, const Vector3& a_position) {
    RenderMatrix matrix = GetRenderMatrix(a_object);
    matrix.SetPosition(a_position);
    RwFrameTransform(a_object->m_frame, &matrix.m_matrix, 0);
}

static inline Vector3 CopyPositionOf(GameObject* a_object) {
    RenderMatrix matrix = GetRenderMatrix(a_object);
    return Vector3(matrix.m_matrix.pos.x, matrix.m_matrix.pos.y, matrix.m_matrix.pos.z);
}

static inline int GetBlockMask(const CollisionObject* a_body) {
    return a_body->m_blockMask;
}

static inline void MakeUnit(Vector3& a_vector) {
    Normalize(a_vector);
}

static inline void TurnHalfwayTo(Vector3& a_vector, const Vector3& a_way) {
    a_vector += a_way;
    a_vector *= 0.5f;
    MakeUnit(a_vector);
}

inline IThink_ST_Player::IThink_ST_Player() {
    m_isKnockPending = false;
    m_score = 0;
    m_manager = 0;
    m_botHoleCheckTimer = 0.0f;
    m_botGoal = BOT_BUBBLE;
    m_isNearHole = true;
    m_botTarget = 0;
    m_botTime = 0.0f;
    m_hole = 0;
    m_holeExtraTime = 0.0f;
    m_holeTime = 0.0f;
    m_trapTime = 0.0f;
    m_zapTime = 0.0f;
    m_hasTimedEffect = false;
    m_isFrozen = false;
    m_effectTime = 0.0f;
    m_effectDuration = 0.0f;
    m_isDashing = 0;
    m_dashTimer = 0.0f;
    m_dashCurve = 0;
    m_footstep = 0;
#if AVOID_UB
    m_state = STATE_SCRIPTED;   // the factory's ScriptedStateEnable(STATE_PLAY) reads it
    m_windUpFrom = STATE_PLAY;  // IsTrapped reads it before the first wind-up
    m_struggles = 0.0f;         // a trap after a hole fall starts at step 1, past the step that
    m_botStruggleTime = 0.0f;   // clears these two
#endif
}

// 0x8012F5DC
IThink_ST_Player::~IThink_ST_Player() {
}

// 0x8012F660
IThink_ST_Player* CreateIThink_ST_Player(GameObject* a_object, IThink_ST_PlayerData* a_data) {
    IThink_ST_Player* part = (IThink_ST_Player*)MemAlloc(sizeof(IThink_ST_Player), 0);
    new (part) IThink_ST_Player;
    part->SetOwner(a_object);
    part->SetUp(a_data, true);
    part->m_knockStrength = a_data->m_knockStrength;
    part->m_swipeAngle = a_data->m_swipeAngle;
    part->m_swipeRange = a_data->m_swipeRange;
    part->m_swipeHeight = a_data->m_swipeHeight;
    part->m_windUpTimeMax = a_data->m_windUpTimeMax;
    part->m_chargeAngle = a_data->m_chargeAngle;
    part->m_dashSpeedScale = a_data->m_dashSpeedScale;
    part->m_dashTimeMax = a_data->m_dashTimeMax;
    part->m_knockStopSpeed = a_data->m_knockStopSpeed;
    part->m_breakoutWindUp = a_data->m_breakoutWindUp;
    part->m_managerName = a_data->m_managerName;
    part->m_holeRadius = a_data->m_holeRadius;
    part->m_holeStayTime = a_data->m_holeStayTime;
    part->m_holeStayPerPlayer = a_data->m_holeStayPerPlayer;
    part->m_recoverStartHeight = a_data->m_recoverStartHeight;
    part->m_recoverLandHeight = a_data->m_recoverLandHeight;
    part->m_recoverTime = a_data->m_recoverTime;
    part->m_recoverArcHeight = a_data->m_recoverArcHeight;
    part->m_recoverDistance = a_data->m_recoverDistance;
    part->m_recoverTrapTime = a_data->m_recoverTrapTime;
    part->m_recoverStruggles = a_data->m_recoverStruggles;
    part->m_botStruggleRate = a_data->m_botStruggleRate;
    part->m_botHoleCheckPeriod = a_data->m_botHoleCheckPeriod;
    part->m_botHoleLookAhead = a_data->m_botHoleLookAhead;
    part->m_botAvoidDistance = a_data->m_botAvoidDistance;
    part->m_botChargeReach = a_data->m_botChargeReach;
    if (a_object->m_world->m_data != 0) {
        if (a_data->m_dashCurveName != 0) {
            part->m_dashCurve = static_cast<Curve*>(FindSymbolAddress(a_data->m_dashCurveName));
        }
    }
    part->ScriptedStateEnable(IThink_ST_Player::STATE_PLAY);
    BindSTPlayerLib(g_scriptMachine);
    return part;
}

// 0x8012F8C0
void IThink_ST_Player::Release() {
    this->~IThink_ST_Player();
    MemFree(this);
}

inline Camera* IThink_ST_Player::GetCamera() const {
    int viewIndex = m_viewIndex;
    Viewport* view = ViewportAt(viewIndex);
    return view != 0 ? view->GetCamera() : 0;
}

// 0x8012F904
// Signs on with the bubble manager and applies the difficulty curves
bool IThink_ST_Player::Activate() {
    bool activated = IThinkPlayer::Activate();
    GameObject* manager = GetPlayerObject()->m_world->FindObject(m_managerName);
    if (manager != 0 && manager->GetType() == GOT_ST_BUBBLE_MANAGER) {
        m_manager = manager->m_handle;
        IThink_ST_BubbleManager* part = static_cast<IThink_ST_BubbleManager*>(manager->m_think);
        if (part != 0) {
            part->AddPlayer(GameObjectHandle(GetPlayerObject()->m_handle));
        }
    }
    m_knockStrength *= 1.0f + GetDifficultyModifier(CURVE_KNOCK);
    m_holeStayTime *= 1.0f + GetDifficultyModifier(CURVE_HURT_TIME);
    m_botSwipeSkill = (1.0f + GetCurveValue(CURVE_BOT_SWIPE, false, m_difficulty)) / 2.0f;
    m_botHoleCheckPeriod *= 1.0f - GetCurveValue(CURVE_BOT_HOLE_AVOID, false, m_difficulty);
    m_botAggression = (1.0f + GetCurveValue(CURVE_BOT_AGGRESSION, false, m_difficulty)) / 2.0f;
    if (m_botStruggleRate <= 0.0f) {
        m_botStruggleRate = 0.01f;
    }
    m_animController.SetPlaySpeed(1.0f);
    return activated;
}

// 0x8012FA80
void IThink_ST_Player::ScriptedStateEnable(int a_state) {
    if (a_state == m_state) {
        return;
    }
    GameObject* object = GetPlayerObject();
    IScript* script;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    mover->SetScriptFlags(0);
    mover->SetTopSpeed(0.0f);
    mover->SetFlags(0);
    script = object->m_script;
    if (m_state == STATE_WIND_UP && m_isDashing == 0) {
        if (script != 0 &&
            gmCallScript::BeginObject("OnWindUpInterrupted", &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)object;
            gmCallScript::End();
        }
    }
    if (m_state == STATE_DASH && m_isDashing != 0) {
        m_isDashing = 0;
        if (script != 0 &&
            gmCallScript::BeginObject("OnDashEnd", &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)object;
            gmCallScript::AddParamInt(1);
            gmCallScript::End();
        }
    }
    switch (a_state) {
    case STATE_PLAY:
        mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
        if (m_padIndex < 0) {
            m_botGoal = BOT_WAIT;
            m_botTarget = 0;
            m_botTime = 0.0f;
            float mid = 1.0f + -1.0f * GetCurveValue(CURVE_BOT_HOLE_AVOID, false, m_difficulty);
            mid *= 0.5f;
            m_botWaitTime = RandRange(mid - 0.15f, mid + 0.15f);
        }
        m_isKnockPending = false;
        break;
    case STATE_SCRIPTED:
        object->SetRenderEnabled(true);
        mover->SetScriptFlags(MOVE_OPT_UNSCALED);
        mover->SetTopSpeed(m_anims[ANIM_RUN].m_anim != 0 ? m_anims[ANIM_RUN].m_anim->m_motionSpeed : 0.0f);
        break;
    case STATE_WIND_UP:
        mover->StopPhysics();
        mover->SetSpeed(0.0f);
        mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_UNSCALED);
        break;
    case STATE_DASH:
        mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_UNSCALED);
        mover->SetTopSpeed(m_dashSpeedScale *
                           (m_anims[ANIM_DASH].m_anim != 0 ? m_anims[ANIM_DASH].m_anim->m_motionSpeed : 0.0f));
        m_dashTimer = 0.0f;
        break;
    case STATE_HOLE_FALL:
        m_holeStep = 0;
        break;
    case STATE_HOLE_RECOVER:
        m_holeStep = 0;
        break;
    case STATE_KNOCKED:
        m_knockStep = 0;
        break;
    case STATE_SWIPE:
        m_swipeStep = 0;
        break;
    case STATE_TRAPPED:
        mover->StopPhysics();
        mover->SetSpeed(0.0f);
        m_trapStep = 0;
        break;
    case STATE_BUBBLE_DROP:
        mover->StopPhysics();
        mover->SetSpeed(0.0f);
        mover->SetGravityEnabled(true);
        m_dropStep = 0;
        break;
    case STATE_ZAPPED:
        mover->StopPhysics();
        mover->SetSpeed(0.0f);
        m_zapStep = 0;
        break;
    case STATE_DIRTY_STUN:
        mover->StopPhysics();
        mover->SetSpeed(0.0f);
        break;
    }
    m_state = a_state;
}

// 0x80130248
void IThink_ST_Player::Update(float a_dt) {
    m_botHoleCheckTimer -= a_dt;
    if (m_hasTimedEffect) {
        m_effectTime += a_dt;
        if (m_effectTime >= m_effectDuration) {
            m_hasTimedEffect = false;
            m_isFrozen = false;
            m_animController.SetPlaySpeed(1.0f);
        }
    }
    switch (m_state) {
    case STATE_PLAY:
        StepPlay(a_dt);
        break;
    case STATE_SCRIPTED:
        StepScripted(a_dt);
        break;
    case STATE_WIND_UP:
        StepWindUp(a_dt);
        break;
    case STATE_DASH:
        StepDash(a_dt);
        break;
    case STATE_HOLE_FALL:
        StepHoleFall(a_dt);
        break;
    case STATE_HOLE_RECOVER:
        StepHoleRecover(a_dt);
        break;
    case STATE_KNOCKED:
        StepKnocked(a_dt);
        break;
    case STATE_SWIPE:
        StepSwipe(a_dt);
        break;
    case STATE_TRAPPED:
        StepTrapped(a_dt);
        break;
    case STATE_BUBBLE_DROP:
        StepBubbleDrop(a_dt);
        break;
    case STATE_ZAPPED:
        StepZapped(a_dt);
        break;
    case STATE_DIRTY_STUN:
        StepDirtyStun(a_dt);
        break;
    }
    UpdateBlink(true, a_dt);
    UpdateEffects(a_dt);
}

// 0x801303DC
void IThink_ST_Player::StepPlay(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* anim;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    anim = object->m_animate;
    UpdateTopSpeed(&m_anims[ANIM_RUN]);
    if (!m_isFrozen) {
        if (m_padIndex >= 0) {
            Camera* camera = GetCamera();
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            if (pad != 0) {
                float stickX = GetStickAxis(pad, 0);
                float stickY = GetStickAxis(pad, 1);
                if (camera != 0) {
                    const RwMatrixTag* cameraMatrix = RwFrameGetLTM(camera->m_frame);
                    Vector3 forward(cameraMatrix->at);
                    Vector3 right(cameraMatrix->right);
                    Vector3 direction(0.0f, 0.0f, 0.0f);
                    Vector3 flat;
                    flat = forward;
                    flat.y = 0.0f;
                    Normalize(flat);
                    flat *= -stickY;
                    direction += flat;
                    flat = right;
                    flat.y = 0.0f;
                    Normalize(flat);
                    flat *= -stickX;
                    direction += flat;
                    direction *= m_topSpeed;
                    float top = m_animController.m_playSpeed;
                    float speed = top * sqrtf(direction.LengthSquared());
                    if (speed > m_topSpeed * top) {
                        speed = m_topSpeed * top;
                    }
                    if (speed < m_topSpeed / 10.0f) {
                        speed = 0.0f;
                    }
                    Normalize(direction);
                    mover->SetTopSpeed(speed);
                    if (speed > 0.000001f) {
                        mover->SetTarget(&direction);
                        mover->SetFlags(MOVE_STATE_TO_TARGET);
                    } else {
                        mover->SetFlags(0);
                    }
                    if (pad->JustPressed(ST_ACTION_SWIPE)) {
                        ScriptedStateEnable(STATE_SWIPE);
                    }
                    if (pad->JustPressed(ST_ACTION_WIND_UP) || pad->JustPressed(ST_ACTION_WIND_UP_ALT)) {
                        StartWindUp();
                    }
                }
            } else {
                mover->SetFlags(0);
            }
        } else {
            StepBot(a_dt);
        }
        CheckHoles();
        ChargePlayers();
        ApplyKnock();
    }
    m_animController.BeginUpdate(anim);
    BlendMovementAnims(mover, anim);
    m_animController.EndUpdate();
}

// 0x80130C20
// Goes after a bubble or another player, and every 5 seconds may change its mind
void IThink_ST_Player::StepBot(float a_dt) {
    GameObject* object = GetPlayerObject();
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
    RestoreTarget(mover);
    Vector3 position = PositionOf(object);
    m_botTime += a_dt;
    if (m_botGoal == BOT_WAIT) {
        if (m_botTime < m_botWaitTime) {
            return;
        }
        m_botTime = 0.0f;
        m_botGoal = BOT_BUBBLE;
        m_botTarget = 0;
    } else if (m_botTime > 5.0f) {
        m_botTime = 0.0f;
        if (m_botGoal == BOT_CHARGE) {
            m_botGoal = BOT_BUBBLE;
            m_botTarget = 0;
        } else if (RandRange(0.0f, 1.0f) < m_botAggression) {
            m_botGoal = BOT_CHARGE;
            m_botTarget = 0;
        }
    }
    GameObject* target = GetObject(m_botTarget);
    if (target == 0) {
        GameObject* manager = GetObject(m_manager);
        if (manager != 0 && manager->GetType() == GOT_ST_BUBBLE_MANAGER) {
            IThink_ST_BubbleManager* part = static_cast<IThink_ST_BubbleManager*>(manager->m_think);
            if (part != 0) {
                if (m_botGoal == BOT_CHARGE) {
                    target = part->FindNearestPlayer(position, object->m_handle);
                } else {
                    target = part->FindNearestTarget(position, m_swipeHeight + m_swipeRange);
                }
                if (target != 0) {
                    m_botTarget = target->m_handle;
                }
            }
        }
    }
    if (target != 0) {
        Vector3 targetPosition = PositionOf(target);
        if (m_botGoal == BOT_CHARGE) {
            if (target->m_think != 0 && !static_cast<IThink_ST_Player*>(target->m_think)->CanBeHit()) {
                m_botTarget = 0;
            }
        } else if (targetPosition.y > (2.0f - m_botSwipeSkill) * (m_swipeHeight + m_swipeRange)) {
            m_botTarget = 0;
        }
        Vector3 offset = targetPosition - position;
        offset.y = 0.0f;
        float dist = sqrtf(offset.LengthSquared());
        Normalize(offset);
        float reach;
        float angle;
        if (m_botGoal == BOT_CHARGE) {
            reach = m_botChargeReach;
            angle = m_chargeAngle;
        } else {
            reach = m_swipeRange;
            angle = m_swipeAngle;
        }
        if (dist < reach) {
#if AVOID_UB
            if (57.295776f * (float)acos(Clamp(Dot(FacingOf(object), offset), -1.0f, 1.0f)) < angle / 2.0f)
#else
            if (57.295776f * (float)acos(Dot(FacingOf(object), offset)) < angle / 2.0f)
#endif
            {
                if (m_botGoal == BOT_CHARGE) {
                    StartWindUp();
                    m_botGoal = BOT_BUBBLE;
                    m_botTarget = 0;
                    m_botTime = 0.0f;
                    mover->SetFlags(0);
                } else {
                    ScriptedStateEnable(STATE_SWIPE);
                }
            } else {
                offset *= dist;
                mover->SetTarget(&offset);
                mover->SetTopSpeed(0.0f);
                mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
            }
        } else {
            offset *= dist;
            mover->SetTarget(&offset);
            mover->SetTopSpeed(m_topSpeed * m_animController.m_playSpeed);
            mover->SetFlags(MOVE_STATE_TO_TARGET);
        }
    }
    SteerBot(mover, a_dt);
}

// 0x80131304
void IThink_ST_Player::StepScripted(float a_dt) {
    IAnimate* anim = GetPlayerObject()->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
    UpdateTopSpeed(&m_anims[ANIM_RUN]);
    m_animController.BeginUpdate(anim);
    BlendMovementAnims(mover, anim);
    m_animController.EndUpdate();
}

static inline void SetUnitVector(Vector3& a_result, const Vector3& a_vector) {
    a_result = a_vector;
    float len = sqrtf(a_vector.LengthSquared());
    if (len == 0.0f) {
        a_result.x = a_result.y = a_result.z = 0.0f;
    } else {
        a_result *= 1.0f / len;
    }
}

// 0x80131374
// The longer the wind-up, the longer the dash. From a trap bubble it must be long enough to break out
void IThink_ST_Player::StepWindUp(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* anim = object->m_animate;
    IMoveBiPed* mover = GetMover();
    m_dashTimer += a_dt;
    if (m_isFrozen) {
        if (m_windUpFrom == STATE_TRAPPED) {
            IScript* script = object->m_script;
            if (script != 0 &&
                gmCallScript::BeginObject("OnDashBreakoutFail", &script->m_table, script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)object;
                gmCallScript::End();
            }
            m_trapStep = 1;
            m_state = STATE_TRAPPED;
        } else {
            ScriptedStateEnable(STATE_PLAY);
        }
    } else {
        bool release = false;
        Vector3 direction(0.0f, 0.0f, 0.0f);
        if (m_padIndex >= 0) {
            Camera* camera = GetCamera();
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            if (pad != 0) {
                if (pad->JustReleased(ST_ACTION_WIND_UP) || pad->JustReleased(ST_ACTION_WIND_UP_ALT)) {
                    release = true;
                } else {
                    float stickX = GetStickAxis(pad, 0);
                    float stickY = GetStickAxis(pad, 1);
                    if (camera != 0) {
                        const RwMatrixTag* cameraMatrix = RwFrameGetLTM(camera->m_frame);
                        Vector3 forward(cameraMatrix->at);
                        Vector3 right(cameraMatrix->right);
                        Vector3 flat;
                        Vector3 way;
                        flat = forward;
                        flat.y = 0.0f;
                        SetUnitVector(way, flat);
                        way *= -stickY;
                        direction += way;
                        flat = right;
                        flat.y = 0.0f;
                        SetUnitVector(way, flat);
                        way *= -stickX;
                        direction += way;
                    }
                }
            } else {
                mover->SetFlags(0);
            }
        } else if (m_dashTimer > m_windUpTimeMax) {
            release = true;
        } else {
            Vector3 position = PositionOf(object);
            GameObject* target = 0;
            GameObject* manager = GetObject(m_manager);
            if (manager != 0 && manager->GetType() == GOT_ST_BUBBLE_MANAGER) {
                IThink_ST_BubbleManager* part = static_cast<IThink_ST_BubbleManager*>(manager->m_think);
                if (part != 0) {
                    target = part->FindNearestPlayer(position, object->m_handle);
                }
            }
            if (target != 0) {
                direction = PositionOf(target) - position;
            } else {
                direction = FacingOf(object);
            }
        }
        if (release) {
            if (m_dashTimer > m_windUpTimeMax) {
                m_dashTimer = m_windUpTimeMax;
            }
            float fraction = m_dashTimer / m_windUpTimeMax;
            m_dashDuration = fraction * m_dashTimeMax;
            m_dashScale = m_dashSpeedScale;
            if (m_windUpFrom == STATE_TRAPPED) {
                if (fraction < m_breakoutWindUp) {
                    IScript* script = object->m_script;
                    if (script != 0 &&
                        gmCallScript::BeginObject("OnDashBreakoutFail",
                                                  &script->m_table, script->GetUserObject(), true)) {
                        gmCallScript::Thread()->m_user = (int)object;
                        gmCallScript::End();
                    }
                    m_trapStep = 1;
                    m_state = STATE_TRAPPED;
                } else {
                    IScript* script = object->m_script;
                    if (script != 0 &&
                        gmCallScript::BeginObject("OnDashBreakout", &script->m_table, script->GetUserObject(), true)) {
                        gmCallScript::Thread()->m_user = (int)object;
                        gmCallScript::End();
                    }
                    mover->SetGravityEnabled(true);
                    m_isDashing = 1;
                    ScriptedStateEnable(STATE_DASH);
                }
            } else {
                IScript* script = object->m_script;
                if (script != 0 &&
                    gmCallScript::BeginObject("OnDashStart", &script->m_table, script->GetUserObject(), true)) {
                    gmCallScript::Thread()->m_user = (int)object;
                    gmCallScript::End();
                }
                m_isDashing = 1;
                ScriptedStateEnable(STATE_DASH);
            }
        } else {
            float len = Normalize(direction);
            mover->SetTopSpeed(0.0f);
            if (len > 0.000001f) {
                mover->SetTarget(&direction);
                mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
            } else {
                mover->SetFlags(0);
            }
        }
    }
    m_animController.BeginUpdate(anim);
    if (m_isWindUpLooping) {
        m_anims[ANIM_WIND_UP].SetWeight(1.0f);
    } else {
        m_anims[ANIM_WIND_UP_INTRO].SetWeight(1.0f);
        if (GetAnimPhase(ANIM_WIND_UP_INTRO) > 0.9f) {
            m_anims[ANIM_WIND_UP].SetWeight(1.0f);
            m_isWindUpLooping = true;
        }
    }
    m_animController.EndUpdate();
    ApplyKnock();
}

// 0x80132400
void IThink_ST_Player::StepDash(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* anim = object->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
    m_dashTimer += a_dt;
    if (m_dashTimer > m_dashDuration) {
        m_isDashing = 0;
        IScript* script = object->m_script;
        if (script != 0 &&
            gmCallScript::BeginObject("OnDashEnd", &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)object;
            gmCallScript::AddParamInt(0);
            gmCallScript::End();
        }
        ScriptedStateEnable(STATE_PLAY);
    } else {
        float curve = GetDashCurveValue(m_dashTimer / m_dashDuration);
        m_dashScale = curve * (m_dashSpeedScale - 1.0f) + 1.0f;
        Vector3 direction = FacingOf(object) * 10.0f;
        mover->SetTarget(&direction);
        mover->SetSpeed(m_dashScale *
                        (m_anims[ANIM_DASH].m_anim != 0 ? m_anims[ANIM_DASH].m_anim->m_motionSpeed : 0.0f));
        mover->SetFlags(MOVE_STATE_TO_TARGET);
    }
    ChargePlayers();
    ApplyKnock();
    PopBubbles();
    m_animController.BeginUpdate(anim);
    BlendMovementAnims(mover, anim);
    m_animController.EndUpdate();
}

// 0x8013277C
// It waits in the hole for the script to start the recovery (OnHoleFallFinish does). Climbing
// straight out again is for an invincible player, which never happens: the scripts'
// ST_SetInvulnerable calls are commented out
void IThink_ST_Player::StepHoleFall(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* anim = object->m_animate;
    IMoveBiPed* mover = GetMover();
    switch (m_holeStep) {
    case 0: {
        mover->StopPhysics();
        mover->SetSpeed(0.0f);
        m_animController.BeginUpdate(anim);
        m_animController.FadeOutAll(0.01f);
        m_anims[ANIM_HOLE_FALL].SetWeight(1.0f);
        m_animController.EndUpdate();
        m_holeEdgePosition = PositionOf(object);
        mover->SetTarget(&m_holePosition);
        mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
        IScript* script = object->m_script;
        if (script != 0 &&
            gmCallScript::BeginObject("OnHoleFall", &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)object;
            gmCallScript::End();
        }
        m_holeStep++;
        break;
    }
    case 1: {
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_HOLE_FALL].SetWeight(1.0f);
        float phase = GetAnimPhase(ANIM_HOLE_FALL);
        MoveObjectTo(object, LerpVector(m_holeEdgePosition, m_holePosition, phase));
        if (phase > 0.9f) {
            if (IsInvincible()) {
                Vector3 back = m_holeEdgePosition - m_holePosition;
                back.y = 0.0f;
                m_holeEdgePosition += back;
                m_animController.SetPlaySpeed(-1.0f);
                m_holeStep = 4;
                m_hole = 0;
                IScript* script = object->m_script;
                if (script != 0 &&
                    gmCallScript::BeginObject("OnHoleInvincibleRecover",
                                              &script->m_table, script->GetUserObject(), true)) {
                    gmCallScript::Thread()->m_user = (int)object;
                    gmCallScript::End();
                }
            } else {
                m_anims[ANIM_BUBBLE_IDLE].SetWeight(1.0f);
                m_holeTime = 0.0f;
                object->m_collide->Enable(false);
                Vector3 push(0.0f, -5.0f, 0.0f);
                mover->MoveBy(&push, false);
                mover->SetGravityEnabled(false);
                m_holeStep++;
            }
        }
        m_animController.EndUpdate();
        break;
    }
    case 2:
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_BUBBLE_IDLE].SetWeight(1.0f);
        m_animController.EndUpdate();
        m_holeTime += a_dt;
        if (m_holeTime >= m_holeStayTime + m_holeExtraTime) {
            m_holeTime = 0.0f;
            m_holeStep++;
            IScript* script = object->m_script;
            if (script != 0 &&
                gmCallScript::BeginObject("OnHoleFallFinish", &script->m_table, script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)object;
                GameObject* hole = GetObject(m_hole);
                if (hole != 0) {
                    gmCallScript::AddParamString(hole->m_name.CStr());
                } else {
                    gmCallScript::AddParamString("");
                }
                gmCallScript::End();
            }
        }
        break;
    case 3:
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_BUBBLE_IDLE].SetWeight(1.0f);
        m_animController.EndUpdate();
        break;
    case 4: {
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_HOLE_FALL].SetWeight(1.0f);
        float phase = GetAnimPhase(ANIM_HOLE_FALL);
        MoveObjectTo(object, LerpVector(m_holeEdgePosition, m_holePosition, phase));
        if (phase < 0.05f) {
            m_animController.SetPlaySpeed(1.0f);
            m_anims[ANIM_HOLE_FALL].SetWeight(0.0f);
            m_anims[ANIM_IDLE].SetWeight(1.0f);
            ScriptedStateEnable(STATE_PLAY);
            if (m_isFrozen) {
                if (m_effectTime < m_effectDuration) {
                    Freeze(m_effectDuration - m_effectTime);
                }
            }
        }
        m_animController.EndUpdate();
        break;
    }
    }
}

// 0x80133378
// Thrown out of the hole in an arc, it lands trapped in a bubble
void IThink_ST_Player::StepHoleRecover(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* anim = object->m_animate;
    switch (m_holeStep) {
    case 0: {
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_BUBBLE_IDLE].SetWeight(1.0f);
        m_animController.EndUpdate();
        m_holeStep++;
        m_holeTime = 0.0f;
        RenderMatrix matrix = GetRenderMatrix(object);
        m_holePosition.y = m_recoverStartHeight;
        matrix.SetPosition(m_holePosition);
        RwFrameTransform(object->m_frame, &matrix.m_matrix, 0);
        m_holeEdgePosition -= m_holePosition;
        m_holeEdgePosition.y = 0.0f;
        Normalize(m_holeEdgePosition);
        m_holeEdgePosition *= m_recoverDistance;
        m_holeEdgePosition += m_holePosition;
        m_holeEdgePosition.y = m_recoverLandHeight;
        object->m_collide->Enable(true);
        m_hole = 0;
        break;
    }
    case 1: {
        m_holeTime += a_dt;
        RenderMatrix matrix = GetRenderMatrix(object);
        float fraction = m_holeTime / m_recoverTime;
        Vector3 position = m_holePosition * (1.0f - fraction);
        position += m_holeEdgePosition * fraction;
        float height = m_recoverArcHeight * (float)sin(3.1415927f * fraction);
        position.y += height;
        matrix.SetPosition(position);
        RwFrameTransform(object->m_frame, &matrix.m_matrix, 0);
        if (m_holeTime >= m_recoverTime) {
            m_trapTimeMax = m_recoverTrapTime;
            m_strugglesNeeded = m_recoverStruggles * (1.0f + GetDifficultyModifier(1));
            m_trapTime = 0.0f;
            //! @bug: this skips trap step 0, which clears m_struggles: after breaking out of an
            //! earlier bubble by pressing, its presses still count, and one more can pop this one
#if FIX_BUGS
            m_struggles = 0.0f;
#endif
            m_trapStep = 1;
            m_state = STATE_TRAPPED;
        }
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_BUBBLE_IDLE].SetWeight(1.0f);
        m_animController.EndUpdate();
        break;
    }
    }
}

// 0x80133894
// The mine's knock plays its own animation (mines never appear: a leftover)
void IThink_ST_Player::StepKnocked(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* anim = object->m_animate;
    IMoveBiPed* const mover = GetMover();
    switch (m_knockStep) {
    case 0: {
        mover->StopPhysics();
        mover->ApplyPhysicsImpulse(&m_knockImpulse);
        m_animController.BeginUpdate(anim);
        m_animController.FadeOutAll(0.0f);
        anim->IThink::m_updateFlags &= ~UPDATE_IF_DRAWN;
        m_anims[m_isKnockedByMine ? ANIM_KNOCKED_MINE : ANIM_KNOCKED_DASH].SetWeight(1.0f);
        m_animController.EndUpdate();
        if (m_isKnockedByMine) {
            m_knockStep = 1;
        } else {
            m_knockStep = 2;
        }
        Vector3 target = PositionOf(object);
        target += m_knockImpulse;
        mover->SetTarget(&target);
        mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
        break;
    }
    case 1:
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_KNOCKED_MINE].SetWeight(1.0f);
        m_animController.EndUpdate();
        if (GetAnimPhase(ANIM_KNOCKED_MINE) > 0.9f) {
            ScriptedStateEnable(STATE_PLAY);
        }
        break;
    case 2: {
        Vector3 impulse = *mover->GetImpulse();
        float speed = sqrtf(impulse.LengthSquared());
        m_animController.BeginUpdate(anim);
        float weight = speed / (sqrtf(m_knockImpulse.LengthSquared()) / 2.0f);
        if (weight < 1.0f) {
            m_anims[ANIM_KNOCKED_DASH].SetWeight(weight);
            m_anims[ANIM_IDLE].SetWeight(1.0f - weight);
        } else {
            m_anims[ANIM_KNOCKED_DASH].SetWeight(1.0f);
        }
        m_animController.EndUpdate();
        if (speed < m_knockStopSpeed) {
            ScriptedStateEnable(STATE_PLAY);
        }
        break;
    }
    }
    CheckHoles();
}

// 0x80133CE0
// The stick can cut the end of the swipe short
void IThink_ST_Player::StepSwipe(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* anim = object->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
    switch (m_swipeStep) {
    case 0: {
        mover->StopPhysics();
        mover->SetSpeed(0.0f);
        m_animController.BeginUpdate(anim);
        m_animController.FadeOutAll(0.0f);
        anim->IThink::m_updateFlags &= ~UPDATE_IF_DRAWN;
        m_anims[ANIM_SWIPE].SetWeight(1.0f);
        m_animController.EndUpdate();
        IScript* script = object->m_script;
        if (script != 0 &&
            gmCallScript::BeginObject("OnSwipe", &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)object;
            gmCallScript::End();
        }
        m_swipeStep++;
        break;
    }
    case 1:
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_SWIPE].SetWeight(1.0f);
        m_animController.EndUpdate();
        if (GetAnimPhase(ANIM_SWIPE) > 0.1f) {
            PopBubbles();
            m_swipeStep++;
        }
        break;
    case 2: {
        m_animController.BeginUpdate(anim);
        bool moved = false;
        m_anims[ANIM_SWIPE].SetWeight(1.0f);
        if (m_padIndex >= 0) {
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            if (pad != 0) {
                float stickX = pad->GetAxis(0) / 127.0f;
                float stickY = pad->GetAxis(1) / 127.0f;
                if (fabsf(stickX) > 0.25f) {
                    moved = true;
                }
                if (fabsf(stickY) > 0.25f) {
                    moved = true;
                }
            }
        }
        if (GetAnimPhase(ANIM_SWIPE) > 0.9f || moved) {
            m_anims[ANIM_IDLE].SetWeight(1.0f);
            ScriptedStateEnable(STATE_PLAY);
        }
        m_animController.EndUpdate();
        break;
    }
    }
    ApplyKnock();
}

// 0x80134140
// Each press of the swipe button is a struggle; a computer player struggles at a steady rate
void IThink_ST_Player::StepTrapped(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* anim = object->m_animate;
    IMoveBiPed* mover = GetMover();
    switch (m_trapStep) {
    case 0: {
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_BUBBLE_IDLE].SetWeight(1.0f);
        m_animController.EndUpdate();
        Vector3 up(0.0f, 1.0f, 0.0f);
        mover->MoveBy(&up, false);
        mover->SetGravityEnabled(false);
        m_trapTime = 0.0f;
        m_struggles = 0.0f;
        m_botStruggleTime = 0.0f;
        IScript* script = object->m_script;
        if (script != 0 &&
            gmCallScript::BeginObject("OnTrapped", &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)object;
            gmCallScript::End();
        }
        m_trapStep++;
        break;
    }
    case 1: {
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_BUBBLE_IDLE].SetWeight(1.0f);
        m_animController.EndUpdate();
        float rise = 0.2f * (float)sin(m_trapTime);
        m_trapTime += a_dt;
        rise -= 0.2f * (float)sin(m_trapTime);
        Vector3 bob(0.0f, rise, 0.0f);
        mover->MoveBy(&bob, false);
        if (m_trapTime > m_trapTimeMax) {
            mover->SetGravityEnabled(true);
            m_anims[ANIM_IDLE].SetWeight(1.0f);
            m_trapStep = 3;
            IScript* script = object->m_script;
            if (script != 0 &&
                gmCallScript::BeginObject("OnTrapPop", &script->m_table, script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)object;
                gmCallScript::End();
            }
        }
        if (m_padIndex >= 0) {
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            if (pad != 0) {
                if (pad->JustPressed(ST_ACTION_SWIPE)) {
                    m_struggles += 1.0f;
                    m_trapStep = 2;
                }
                if (pad->JustPressed(ST_ACTION_WIND_UP) || pad->JustPressed(ST_ACTION_WIND_UP_ALT)) {
                    StartWindUp();
                }
            }
        } else {
            m_botStruggleTime += a_dt;
            if (m_botStruggleTime > 1.0f / m_botStruggleRate) {
                m_botStruggleTime = 0.0f;
                m_struggles += 1.0f;
                m_trapStep = 2;
            }
        }
        break;
    }
    case 2:
        m_trapTime += a_dt;
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_BUBBLE_STRUGGLE].SetWeight(1.0f);
        if (m_padIndex >= 0) {
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            if (pad != 0) {
                if (pad->JustPressed(ST_ACTION_SWIPE)) {
                    m_struggles += 1.0f;
                }
                if (pad->JustPressed(ST_ACTION_WIND_UP) || pad->JustPressed(ST_ACTION_WIND_UP_ALT)) {
                    StartWindUp();
                }
            }
        } else {
            m_botStruggleTime += a_dt;
            if (m_botStruggleTime > 1.0f / m_botStruggleRate) {
                m_struggles += 1.0f;
                m_botStruggleTime = 0.0f;
            }
        }
        if (m_struggles >= m_strugglesNeeded || m_trapTime > m_trapTimeMax) {
            m_anims[ANIM_BUBBLE_STRUGGLE].SetWeight(0.0f);
            mover->SetGravityEnabled(true);
            m_anims[ANIM_IDLE].SetWeight(1.0f);
            m_trapStep = 3;
            IScript* script = object->m_script;
            if (script != 0 &&
                gmCallScript::BeginObject("OnTrapPop", &script->m_table, script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)object;
                gmCallScript::End();
            }
        } else if (GetAnimPhase(ANIM_BUBBLE_STRUGGLE) > 0.9f) {
            m_trapStep = 1;
        }
        m_animController.EndUpdate();
        break;
    case 3:
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_IDLE].SetWeight(1.0f);
        if (mover->IsOnFloor()) {
            ScriptedStateEnable(STATE_PLAY);
        }
        m_animController.EndUpdate();
        break;
    }
}

// 0x80134C78
void IThink_ST_Player::StepBubbleDrop(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* anim = object->m_animate;
    IMoveBiPed* mover = GetMover();
    switch (m_dropStep) {
    case 0:
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_BUBBLE_IDLE].SetWeight(1.0f);
        if (mover->IsOnFloor()) {
            m_anims[ANIM_BUBBLE_IDLE].SetWeight(0.0f);
            m_anims[ANIM_BUBBLE_DROP].SetWeight(1.0f);
            m_dropStep++;
        }
        m_animController.EndUpdate();
        break;
    case 1:
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_BUBBLE_DROP].SetWeight(1.0f);
        if (GetAnimPhase(ANIM_BUBBLE_DROP) >= 0.9f) {
            m_anims[ANIM_IDLE].SetWeight(1.0f);
            ScriptedStateEnable(STATE_PLAY);
        }
        m_animController.EndUpdate();
        break;
    }
}

// 0x80134D84
void IThink_ST_Player::StepZapped(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* anim = object->m_animate;
    switch (m_zapStep) {
    case 0: {
        m_animController.FadeOutAll(0.01f);
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_ZAP_INTRO].SetWeight(1.0f);
        m_animController.EndUpdate();
        m_zapStep++;
        IScript* script = object->m_script;
        if (script != 0 &&
            gmCallScript::BeginObject("OnZapped", &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)object;
            gmCallScript::End();
        }
        break;
    }
    case 1:
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_ZAP_INTRO].SetWeight(1.0f);
        if (GetAnimPhase(ANIM_ZAP_INTRO) > 0.9f) {
            m_zapTime = 0.0f;
            m_zapStep++;
            m_anims[ANIM_ZAP_LOOP].SetWeight(1.0f);
        }
        m_animController.EndUpdate();
        break;
    case 2:
        m_zapTime += a_dt;
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_ZAP_LOOP].SetWeight(1.0f);
        if (m_zapTime >= m_zapDuration) {
            m_zapStep++;
            m_anims[ANIM_ZAP_OUTRO].SetWeight(1.0f);
        }
        m_animController.EndUpdate();
        break;
    case 3:
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_ZAP_OUTRO].SetWeight(1.0f);
        if (GetAnimPhase(ANIM_ZAP_OUTRO) > 0.9f) {
            m_anims[ANIM_IDLE].SetWeight(1.0f);
            ScriptedStateEnable(STATE_PLAY);
        }
        m_animController.EndUpdate();
        break;
    }
}

// 0x80135138
// Leftover: nothing enters this state
void IThink_ST_Player::StepDirtyStun(float a_dt) {
    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
    m_anims[ANIM_DIRTY_STUN].SetWeight(1.0f);
    m_animController.EndUpdate();
    if (GetAnimPhase(ANIM_DIRTY_STUN) > 0.9f) {
        m_anims[ANIM_IDLE].SetWeight(1.0f);
        ScriptedStateEnable(STATE_PLAY);
    }
}

// 0x801351C4
void IThink_ST_Player::HitByDirtyBubble(Vector3& a_from, float a_push) {
    if (!IsInvincible() && CanBeHit()) {
        GameObject* object = GetPlayerObject();
        if (object != 0) {
            IScript* script = object->m_script;
            if (script != 0 &&
                gmCallScript::BeginObject("OnHitByDirtyBubble", &script->m_table, script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)object;
                gmCallScript::End();
            }
            IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
            if (mover != 0) {
                Vector3 away = PositionOf(object);
                away -= a_from;
                away.y = 0.0f;
                Normalize(away);
                away *= a_push;
                mover->ApplyPhysicsImpulse(&away);
            }
        }
    }
}

// 0x801355E8
void IThink_ST_Player::ChargePlayers() {
    if (m_isDashing != 0) {
        GameObject* object = GetPlayerObject();
        ICollide* collision = object->m_collide;
        if (collision != 0) {
            SBLevel* world = static_cast<SBLevel*>(object->m_world);
            for (int i = 0; i < world->m_playerObjects.m_size; i++) {
                GameObjectHandle handle = world->m_playerObjects[i];
                if (handle.m_value != object->m_handle.m_value) {
                    GameObject* other = LookUpHandle(handle);
                    if (other != 0 && other->m_collide != 0 && IsTouching(collision, other->m_collide)) {
                        Vector3 facing = FacingOf(object);
                        Vector3 direction = PositionOf(other) - PositionOf(object);
                        Normalize(direction);
#if AVOID_UB
                        if (57.295776f * (float)acos(Clamp(Dot(facing, direction), -1.0f, 1.0f)) <
                            m_chargeAngle / 2.0f)
#else
                        if (57.295776f * (float)acos(Dot(facing, direction)) < m_chargeAngle / 2.0f)
#endif
                        {
                            static_cast<IThink_ST_Player*>(other->m_think)->Knock(direction, false);
                            IScript* script = object->m_script;
                            if (script != 0 &&
                                gmCallScript::BeginObject("OnChargePlayer",
                                                          &script->m_table, script->GetUserObject(), true)) {
                                gmCallScript::Thread()->m_user = (int)object;
                                gmCallScript::AddParamUser(other->GetOrCreateScript()->GetUserObject());
                                gmCallScript::End();
                            }
                        }
                    }
                }
            }
        }
    }
}

// 0x80135AC8
// The more players already in the hole, the longer it stays there
void IThink_ST_Player::CheckHoles() {
    if (m_isDashing == 0) {
        GameObject* object = GetPlayerObject();
        Vector3 position = PositionOf(object);
        if (object->m_collide != 0) {
            ObjectGroup* group = object->m_world->FindGroup("HoleGroup");
            if (group != 0) {
                Array<GameObject*> holes = group->m_objects;
                for (unsigned int i = 0; i < holes.m_size; i++) {
                    GameObject* hole = holes.m_data[i];
                    if (hole != 0) {
                        if (sqrtf((PositionOf(hole) - position).LengthSquared()) < m_holeRadius) {
                            m_holePosition = PositionOf(hole);
                            m_hole = hole->m_handle;
                            int count = 0;
                            GameObject* const manager = GetObject(m_manager);
                            if (manager != 0 && manager->GetType() == GOT_ST_BUBBLE_MANAGER) {
                                IThink_ST_BubbleManager* part = static_cast<IThink_ST_BubbleManager*>(manager->m_think);
                                if (part != 0) {
                                    count = part->CountPlayersInHole(m_hole, object->m_handle);
                                }
                            }
                            m_holeExtraTime = (float)count * m_holeStayPerPlayer;
                            ScriptedStateEnable(STATE_HOLE_FALL);
                            return;
                        }
                    }
                }
            }
        }
    }
}

// 0x80135E0C
void IThink_ST_Player::Knock(Vector3& a_direction, bool a_byMine) {
    m_knockImpulse = a_direction * m_knockStrength;
    m_isKnockPending = true;
    m_isKnockedByMine = a_byMine;
}

// 0x80135E44
bool IThink_ST_Player::CanBeHit() {
    bool canBeHit = false;
    if (m_state == STATE_PLAY || m_state == STATE_SWIPE || m_state == STATE_DASH ||
        (m_state == STATE_WIND_UP && m_windUpFrom != STATE_TRAPPED)) {
        canBeHit = true;
    }
    return canBeHit;
}

// 0x80135E84
// The score doesn't go below 0
void IThink_ST_Player::AddToScore(int a_points) {
    m_score += a_points;
    if (m_score < 0) {
        m_score = 0;
    }
    GameObject* object = GetPlayerObject();
    IScript* script = object->m_script;
    if (script != 0 && gmCallScript::BeginObject("OnScore", &script->m_table, script->GetUserObject(), true)) {
        gmCallScript::Thread()->m_user = (int)object;
        gmCallScript::AddParamInt(m_score);
        gmCallScript::End();
    }
}

// 0x801360FC
void IThink_ST_Player::BlendMovementAnims(IMoveBiPed* a_mover, IAnimate* a_anim) {
    float speed = sqrtf(a_mover->GetActualVelocity()->LengthSquared());
    if (m_isDashing != 0) {
        if (m_animController.BlendBySpeed(speed, &m_anims[ANIM_DASH], 0)) {
            a_anim->SetMotionSpeed(speed, BONE_SET_RUN);
        }
    } else if (a_mover->GetFlags() & MOVE_STATE_STOP_TO_TURN) {
        m_anims[ANIM_IDLE].SetWeight(1.0f);
    } else if (m_animController.BlendBySpeed(speed, &m_anims[ANIM_IDLE], &m_anims[ANIM_WALK])) {
        if (speed > 0.001f) {
            m_anims[ANIM_WALK].SetWeight(1.0f);
            m_anims[ANIM_IDLE].SetWeight(-1.0f);
            a_anim->SetMotionSpeed(speed, BONE_SET_WALK);
        }
    } else if (!m_animController.BlendBySpeed(speed, &m_anims[ANIM_WALK], &m_anims[ANIM_RUN]) &&
               m_animController.BlendBySpeed(speed, &m_anims[ANIM_RUN], 0)) {
        a_anim->SetMotionSpeed(speed, BONE_SET_RUN);
    }
}

// 0x80136374
void IThink_ST_Player::NameAnimations() {
    m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_IDLE].m_name = "Idle";
    m_anims[ANIM_WALK].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WALK].m_name = "Walk";
    m_anims[ANIM_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_RUN].m_name = "Run";
    m_anims[ANIM_KNOCKED_MINE].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_KNOCKED_MINE].m_name = "KnockedMine";
    m_anims[ANIM_KNOCKED_MINE].m_blendOutTime = 0.25f;
    m_anims[ANIM_SWIPE].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_SWIPE].m_name = "Swipe";
    m_anims[ANIM_SWIPE].m_blendOutTime = 0.25f;
    m_anims[ANIM_HOLE_FALL].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_HOLE_FALL].m_name = "HoleFall";
    m_anims[ANIM_HOLE_FALL].m_blendOutTime = 0.25f;
    m_anims[ANIM_BUBBLE_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_BUBBLE_IDLE].m_name = "BubbleIdle";
    m_anims[ANIM_BUBBLE_DROP].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_BUBBLE_DROP].m_name = "BubbleDrop";
    m_anims[ANIM_BUBBLE_DROP].m_blendOutTime = 0.25f;
    m_anims[ANIM_DIRTY_STUN].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_DIRTY_STUN].m_name = "DirtyStun";
    m_anims[ANIM_DIRTY_STUN].m_blendOutTime = 0.25f;
    m_anims[ANIM_BUBBLE_STRUGGLE].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_BUBBLE_STRUGGLE].m_name = "BubbleStruggle";
    m_anims[ANIM_BUBBLE_STRUGGLE].m_blendOutTime = 0.25f;
    m_anims[ANIM_WIND_UP_INTRO].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_WIND_UP_INTRO].m_name = "WindUpIntro";
    m_anims[ANIM_WIND_UP_INTRO].m_blendOutTime = 0.05f;
    m_anims[ANIM_WIND_UP].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WIND_UP].m_name = "WindUp";
    m_anims[ANIM_DASH].m_flags = ANIM_CYCLE;
    m_anims[ANIM_DASH].m_name = "Dash";
    m_anims[ANIM_KNOCKED_DASH].m_flags = ANIM_CYCLE;
    m_anims[ANIM_KNOCKED_DASH].m_name = "KnockedDash";
    m_anims[ANIM_ZAP_INTRO].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_ZAP_INTRO].m_name = "ZapIntro";
    m_anims[ANIM_ZAP_INTRO].m_blendOutTime = 0.25f;
    m_anims[ANIM_ZAP_LOOP].m_flags = ANIM_CYCLE;
    m_anims[ANIM_ZAP_LOOP].m_name = "ZapLoop";
    m_anims[ANIM_ZAP_OUTRO].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_ZAP_OUTRO].m_name = "ZapOutro";
    m_anims[ANIM_ZAP_OUTRO].m_blendOutTime = 0.25f;
}

// 0x801365C0
// Walking and running footsteps play four sounds in turn
void IThink_ST_Player::OnAnimationEvent(AnimControllerEntry* a_anim, const char* a_event) {
    IThinkPlayer::OnAnimationEvent(a_anim, a_event);
    if (strcmp(a_event, "footsteps") == 0 && GetMover()->IsOnFloor()) {
        bool play = false;
        if (a_anim == &m_anims[ANIM_WALK]) {
            if (m_anims[ANIM_RUN].m_blend == 0) {
                play = true;
            }
        } else if (a_anim == &m_anims[ANIM_RUN]) {
            play = true;
        }
        if (play) {
            char sound[0x40];
            sprintf(sound, "%s_footstep_%d", m_soundPrefix.CStr(), m_footstep);
            GetPlayerObject()->GetOrCreateSound()->Play(String(sound), false, 0.0f);
            m_footstep++;
            if (m_footstep > 3) {
                m_footstep = 0;
            }
        }
    }
}

static inline IThink_ST_Player* GetThisSTPlayer(gmThread* a_thread) {
    GameObject* object = static_cast<GameObject*>(a_thread->ThisUser_NoChecks());
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_ST_PLAYER) {
        return 0;
    }
    return static_cast<IThink_ST_Player*>(object->m_think);
}

// 0x801366EC
// ST_GetScore()
int gmfST_GetScore(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_ST_Player* player = GetThisSTPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(player->m_score);
    return GM_OK;
}

// 0x801367CC
// ST_AddToScore(points)
int gmfST_AddToScore(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(points, 0);
    IThink_ST_Player* player = GetThisSTPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    player->AddToScore(points);
    return GM_OK;
}

// 0x8013689C
// ST_ScriptedStateEnable(on): the script takes over, or hands back
int gmfST_ScriptedStateEnable(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_ST_Player* player = GetThisSTPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(enable, 0);
    if (enable == 0) {
        player->ScriptedStateEnable(IThink_ST_Player::STATE_PLAY);
    } else {
        player->ScriptedStateEnable(IThink_ST_Player::STATE_SCRIPTED);
    }
    return GM_OK;
}

// 0x8013698C
// ST_SpeedUp(speed, time): a leftover, no script calls it
int gmfST_SpeedUp(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_FLOAT_PARAM(speed, 0);
    GM_CHECK_FLOAT_PARAM(time, 1);
    IThink_ST_Player* player = GetThisSTPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    player->SpeedUp(speed, time);
    return GM_OK;
}

// 0x80136B04
// ST_Freeze(time): no script calls it
int gmfST_Freeze(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(time, 0);
    IThink_ST_Player* player = GetThisSTPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    player->Freeze(time);
    return GM_OK;
}

// 0x80136C14
// ST_SetInvulnerable(time): the scripts' calls are commented out
int gmfST_SetInvulnerable(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(time, 0);
    IThink_ST_Player* player = GetThisSTPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    player->m_invincibleElapsed = 0.0f;
    player->m_invincibleTime = time;
    return GM_OK;
}

// 0x80136D28
// ST_StartHoleRecovery()
int gmfST_StartHoleRecovery(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_ST_Player* player = GetThisSTPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    player->ScriptedStateEnable(IThink_ST_Player::STATE_HOLE_RECOVER);
    return GM_OK;
}

gmFunctionEntry s_ST_PlayerLib[] = {
    {"ST_GetScore", gmfST_GetScore},
    {"ST_AddToScore", gmfST_AddToScore},
    {"ST_ScriptedStateEnable", gmfST_ScriptedStateEnable},
    {"ST_SpeedUp", gmfST_SpeedUp},
    {"ST_Freeze", gmfST_Freeze},
    {"ST_SetInvulnerable", gmfST_SetInvulnerable},
    {"ST_StartHoleRecovery", gmfST_StartHoleRecovery},
};

// 0x80136DD0
void BindSTPlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_ST_PlayerLib, ARRAY_SIZE(s_ST_PlayerLib));
}

// 0x80136E00
void IThink_ST_Player::StartWindUp() {
    m_windUpFrom = m_state;
    GameObject* object = GetPlayerObject();
    IScript* script = object->m_script;
    if (script != 0 &&
        gmCallScript::BeginObject("OnStartWindUp", &script->m_table, script->GetUserObject(), true)) {
        gmCallScript::Thread()->m_user = (int)object;
        gmCallScript::AddParamInt(m_state == STATE_TRAPPED ? 1 : 0);
        gmCallScript::End();
    }
    m_dashTimer = 0.0f;
    m_isWindUpLooping = false;
    ScriptedStateEnable(STATE_WIND_UP);
}

// 0x80137088
// All round it while dashing
void IThink_ST_Player::PopBubbles() {
    GameObject* manager = GetObject(m_manager);
    if (manager != 0 && manager->GetType() == GOT_ST_BUBBLE_MANAGER) {
        IThink_ST_BubbleManager* part = static_cast<IThink_ST_BubbleManager*>(manager->m_think);
        if (part != 0) {
            int points;
            if (m_isDashing != 0) {
                points = part->PopBubbles(GetPlayerObject(), 0.5f, 360.0f, m_swipeHeight);
            } else {
                points = part->PopBubbles(GetPlayerObject(), m_swipeRange, m_swipeAngle, m_swipeHeight);
            }
            if (points > 0) {
                AddToScore(points);
                IScript* script = GetPlayerObject()->m_script;
                if (script != 0 && gmCallScript::BeginObject("OnPop",
                                                             &script->m_table, script->GetUserObject(), true)) {
                    gmCallScript::Thread()->m_user = (int)GetPlayerObject();
                    gmCallScript::End();
                }
            }
        }
    }
}

// 0x8013736C
void IThink_ST_Player::ApplyKnock() {
    if (m_isKnockPending) {
        m_isKnockPending = false;
        if (IsInvincible() || m_isFrozen || !CanBeHit()) {
            return;
        }
        ScriptedStateEnable(STATE_KNOCKED);
        GameObject* object = GetPlayerObject();
        IScript* script = object->m_script;
        if (script != 0 &&
            gmCallScript::BeginObject("OnKnock", &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)object;
            gmCallScript::AddParamInt(m_isKnockedByMine != 0);
            gmCallScript::End();
        }
    }
}

// Dummy, not in the game: the linker stripped whatever used this string. What it did is unknown.
static const char* dummy() {
    return "OnStunned";
}

// 0x80137660
void IThink_ST_Player::Zap(float a_duration) {
    if (IsInvincible() || m_state == STATE_DASH) {
        return;
    }
    if (CanBeHit()) {
        m_zapTime = 0.0f;
        m_zapDuration = a_duration * (1.0f + GetDifficultyModifier(CURVE_HURT_TIME));
        ScriptedStateEnable(STATE_ZAPPED);
    }
}

// 0x8013773C
void IThink_ST_Player::Trap(float a_struggles, float a_duration) {
    if (IsInvincible() || m_state == STATE_DASH) {
        return;
    }
    if (CanBeHit()) {
        m_trapTimeMax = a_duration;
        m_strugglesNeeded = a_struggles * (1.0f + GetDifficultyModifier(CURVE_HURT_TIME));
        ScriptedStateEnable(STATE_TRAPPED);
    }
}

// 0x80137814
void IThink_ST_Player::PopTrapBubble() {
    if (IsTrapped()) {
        ScriptedStateEnable(STATE_BUBBLE_DROP);
    }
}

// 0x80137854
// Winding up inside the bubble counts
bool IThink_ST_Player::IsTrapped() {
    return (m_state == STATE_TRAPPED && m_trapStep != 3) || (m_windUpFrom == STATE_TRAPPED && m_state == STATE_WIND_UP);
}

// 0x80137890
// In a hole it's only marked frozen. Climbing out while invincible would freeze it for the rest,
// but no player here is ever invincible (see StepHoleFall)
void IThink_ST_Player::Freeze(float a_duration) {
    if (m_state == STATE_HOLE_RECOVER || m_state == STATE_HOLE_FALL) {
        m_effectTime = 0.0f;
        m_effectDuration = a_duration;
        m_hasTimedEffect = true;
        m_isFrozen = true;
    } else {
        m_animController.SetPlaySpeed(0.0001f);
        IMoveBiPed* mover = GetMover();
        if (mover != 0) {
            mover->StopPhysics();
            mover->SetSpeed(0.0f);
            mover->SetFlags(0);
        }
        m_hasTimedEffect = true;
        m_isFrozen = true;
        m_effectTime = 0.0f;
        m_effectDuration = a_duration;
    }
}

// 0x8013797C
void IThink_ST_Player::SpeedUp(float a_speed, float a_duration) {
    if (!m_isFrozen) {
        m_animController.SetPlaySpeed(a_speed);
        m_hasTimedEffect = true;
        m_isFrozen = false;
        m_effectTime = 0.0f;
        m_effectDuration = a_duration;
    }
}

// 0x801379E8
float IThink_ST_Player::GetDifficultyModifier(int a_curve) {
    float value = GetCurveValue(a_curve, false, m_difficulty);
    if (!(m_padIndex >= 0)) {
        value *= -1.0f;
    }
    return value;
}

// 0x80137A38
// Takes the clear probe nearest to where it was heading, leaving out those that cross a hole or
// (while after a bubble) hit a wall, and leans away from bad bubbles
void IThink_ST_Player::SteerBot(IMoveBiPed* a_mover, float a_dt) {
    int i;
    bool full = false;
    if (m_botHoleCheckTimer <= 0.0f || m_isNearHole) {
        full = true;
    }
    if (!(a_mover->GetFlags() & MOVE_STATE_TO_TARGET)) {
        return;
    }
    if (a_dt >= 0.0f && m_steer.m_easeTime >= 0.0f) {
        m_steer.m_easeTime -= a_dt;
    }
    ZoneCollisionWorld* world = GetCollisionWorld(GetPlayerObject());
    if (world == 0) {
        return;
    }
    float room = m_steer.m_probeRange - m_steer.m_probeRadius;
    Vector3 position = CopyPositionOf(GetPlayerObject());
    Vector3 direction(*a_mover->GetTarget());
    float length = sqrtf(direction.LengthSquared());
    float ahead =
        m_botHoleLookAhead < length - m_steer.m_probeRadius ? m_botHoleLookAhead : length - m_steer.m_probeRadius;
    if (length - m_steer.m_probeRadius < room) {
        room = length - m_steer.m_probeRadius;
    }
    if (room <= 0.0f) {
        return;
    }
    Normalize(direction);
    GameObject* bubble = 0;
    GameObject* manager = GetObject(m_manager);
    if (manager != 0 && manager->GetType() == GOT_ST_BUBBLE_MANAGER) {
        IThink_ST_BubbleManager* part = static_cast<IThink_ST_BubbleManager*>(manager->m_think);
        if (part != 0) {
            bubble = part->FindNearestBadBubble(position, m_botAvoidDistance);
        }
    }
    if (bubble != 0) {
        Vector3 away = Normalized(position - PositionOf(bubble));
        TurnHalfwayTo(direction, away);
    }
    for (i = 0; i < ARRAY_SIZE(m_probes); i++) {
        m_probes[i].m_isClear = true;
        m_probes[i].m_dot = ProbeDot(m_probes[i], direction);
        m_probes[i].m_clearDistance = room;
    }
    CollisionObject* body = GetPlayerObject()->m_collide->m_object;
    int mask = GetBlockMask(body);
    body->m_blockMask = 0;
    bool allClear = true;
    bool allBlocked = true;
    bool near = false;
    for (i = 0; i < ARRAY_SIZE(m_probes); i++) {
        IThinkPlayerProbe* probe = &m_probes[i];
        float dist = ahead;
        bool clear = true;
        Vector3 sweepFrom(position);
        sweepFrom.y += 0.3f;
        Vector3 sweepTo;
        probe->GetDirection(&sweepTo);
        sweepTo *= room;
        sweepTo += sweepFrom;
        sweepFrom.y += m_steer.m_probeRadius;
        sweepTo.y += m_steer.m_probeRadius;
        Vector3 start(position);
        Vector3 end;
        probe->GetDirection(&end);
        end *= ahead;
        end.x += position.x;
        end.y += position.y;
        end.z += position.z;
        if (full) {
            ObjectGroup* group = GetPlayerObject()->m_world->FindGroup("HoleGroup");
            if (group != 0) {
                Array<GameObject*> others = group->m_objects;
                for (unsigned int k = 0; k < others.m_size; k++) {
                    GameObject* other = others.m_data[k];
                    if (other != 0) {
                        Vector3 centre = PositionOf(other);
                        float fraction;
                        Vector3 closest;
                        if (SegmentHitsSphere(reinterpret_cast<Vector3Inline*>(&centre),
                                              reinterpret_cast<Vector3Inline*>(&start),
                                              reinterpret_cast<Vector3Inline*>(&end), &fraction,
                                              reinterpret_cast<Vector3Inline*>(&closest),
                                              m_holeRadius)) {
                            near = true;
                            clear = false;
                            start -= closest;
                            dist = sqrtf(start.LengthSquared());
                            break;
                        }
                    }
                }
            }
        }
        float free = room;
        bool open = true;
        if (m_botGoal == BOT_BUBBLE) {
            CollisionHit hit;
            if (world->CastSphere(m_steer.m_probeRadius, &sweepFrom, &sweepTo, &hit, GROUP_OBJECT | GROUP_PLAYER,
                                  (unsigned int)GetPlayerObject()->m_zones[0]) &&
                fabsf(hit.m_normal.y) < 0.5f) {
                open = false;
                sweepFrom -= hit.m_point;
                free = sqrtf(sweepFrom.LengthSquared());
            }
        }
        if (full) {
            probe->m_isClear = open && clear;
            probe->m_clearDistance = free < dist ? free : dist;
        } else {
            probe->m_isClear = open;
            probe->m_clearDistance = free;
        }
        allClear &= probe->m_isClear;
        allBlocked &= !probe->m_isClear;
    }
    if (near) {
        m_isNearHole = true;
    } else {
        m_isNearHole = false;
        if (full) {
            m_botHoleCheckTimer = m_botHoleCheckPeriod;
        }
    }
    GetPlayerObject()->m_collide->m_object->m_blockMask = mask;

    if (allClear) {
        if (a_dt >= 0.0f && !m_isNearHole && m_steer.m_easeTime > 0.0f) {
            Vector3 want(*a_mover->GetTarget());
            m_steer.m_savedTarget = want;
            m_steer.m_hasSavedTarget = true;
            Vector3 eased = want - m_steer.m_easedTarget;
            eased *= 2.0f * a_dt;
            eased += m_steer.m_easedTarget;
            a_mover->SetTarget(&eased);
            m_steer.m_easedTarget = eased;
        }
        return;
    }
    int best = -1;
    if (allBlocked) {
        float bestDist = -1.0f;
        for (i = 0; i < ARRAY_SIZE(m_probes); i++) {
            if (m_probes[i].m_clearDistance > bestDist) {
                best = i;
                bestDist = m_probes[i].m_clearDistance;
            }
        }
    } else {
        float bestDot = -1.5f;
        for (i = 0; i < ARRAY_SIZE(m_probes); i++) {
            if (m_probes[i].m_isClear && m_probes[i].m_dot > bestDot) {
                best = i;
                bestDot = m_probes[i].m_dot;
            }
        }
    }
    if (best >= 0) {
        Vector3 way;
        m_probes[best].GetDirection(&way);
        way *= 2.0f * m_steer.m_probeRange;
        m_steer.m_savedTarget = *a_mover->GetTarget();
        m_steer.m_hasSavedTarget = true;
        if (a_dt >= 0.0f && !m_isNearHole) {
            if (m_steer.m_easeTime <= 0.0f) {
                m_steer.m_easedTarget = m_steer.m_savedTarget;
            }
            m_steer.m_easeTime = 0.5f;
            Vector3 eased = way - m_steer.m_easedTarget;
            eased *= 2.0f * a_dt;
            eased += m_steer.m_easedTarget;
            a_mover->SetTarget(&eased);
            m_steer.m_easedTarget = eased;
        } else {
            a_mover->SetTarget(&way);
        }
    }
}

// 0x80138B58
float IThink_ST_Player::GetDashCurveValue(float a_fraction) {
    float value = 1.0f;
    if (m_dashCurve != 0) {
        value = m_dashCurve->GetValue(a_fraction);
    }
    return value;
}
