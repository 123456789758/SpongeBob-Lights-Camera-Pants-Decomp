// Pedal of Honor: The player's think part: it pedals along a lane, steers itself or by the pad,
// jumps off ramps and does tricks, runs into things, keeps score and tells the scripts.
// The file name is made up (the original's isn't known). The PH_ script functions' names and the
// property m_ObjectType are real; the other names are made up.

#include "engine/physics/CollisionWorld.h"
#include "engine/animation/AnimClip.h"
#include "engine/animation/AnimBlender.h"
#include "engine/objects/parts/Module.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/input/Input.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/sound/SoundManager.h"
#include "engine/world/World.h"
#include "engine/world/Zone.h"
#include "engine/memory/EngineHeap.h"
#include "engine/physics/ZoneCollisionWorld.h"
#include "game/system/SBZone.h"
#include "game/minigames/boatingschool/pedalofhonor/IThink_PH_Player.h"
#include "game/minigames/boatingschool/pedalofhonor/PH_ScriptCall.h"
#include "game/UnlockIds.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include "engine/world/ObjectWorld.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

inline Vector3::Vector3() {}

static void PH_OnPlayerTouch(CollisionObject* a_self, CollisionObject* a_other, int a_touch,
                             CollisionHit* a_hit);

// 0x801D2C88
IThink_PH_Player::IThink_PH_Player() {
    m_score = 0;
    m_velocity.x = m_velocity.y = m_velocity.z = 0.0f;
    m_speedScale = 1.0f;
    m_isOnGround = true;
    m_isSpeedScaled = false;
    m_speedScaleTime = 0.0f;
    m_speedScaleDuration = 0.0f;
    m_speedScaleStart = 1.0f;
    m_speedScaleTarget = 1.0f;
    m_jumpSpeedFraction = 1.0f;
    m_jumpSpeed = 0.0f;
    m_takeOffX = 0.0f;
    m_jumpStage = PH_JUMP_NONE;
    m_rampType = -1;
    m_timeSinceLanding = 100.0f;
    m_isOnSlowTerrain = false;
    m_isTouchingSlowTerrain = false;
    m_slowTerrainName = "";
    m_isHitByTree = false;
    m_hasJustLanded = false;
    m_rampLength = -1.0f;
    m_isPedalling = false;
    m_trick = PH_TRICK_NONE;
    m_hasStacked = false;
    m_inputCutOff = 0.8f;
#if AVOID_UB
    m_state = PH_STATE_RIDING;  // SetState reads it
    m_isScripted = false;       // read before the scripts set it
#endif
}

// 0x801D2DB4
IThink_PH_Player::~IThink_PH_Player() {
    m_isScripted = false;
}

// 0x801D2E4C
IThink* CreateIThink_PH_Player(GameObject* a_object, ObjectData* a_data) {
    IThink_PH_Player* player = (IThink_PH_Player*)MemAlloc(sizeof(IThink_PH_Player), 0);
    new (player) IThink_PH_Player;
    IThink_PH_PlayerData* playerData = static_cast<IThink_PH_PlayerData*>((IThinkPlayerData*)a_data);
    player->SetOwner(a_object);
    player->SetUp(playerData, true);
    player->m_managerName = playerData->m_managerName;
    player->m_lane = playerData->m_lane;
    player->m_cameraTargetName = playerData->m_cameraTargetName;
    player->m_sideSpeed = playerData->m_sideSpeed;
    player->m_maxSpeed = playerData->m_maxSpeed;
    player->m_acceleration = playerData->m_acceleration;
    player->m_friction = playerData->m_friction;
    player->m_slowFriction = playerData->m_slowFriction;
    player->m_slowFactor = playerData->m_slowFactor;
    player->m_treeSpeedScale = playerData->m_treeSpeedScale;
    player->m_treeSlowTime = playerData->m_treeSlowTime;
    player->m_consecutiveJumpTime = playerData->m_consecutiveJumpTime;
    player->m_consecutiveJumpPoints = playerData->m_consecutiveJumpPoints;
    player->m_crashImpulse = playerData->m_crashImpulse;
    player->m_trickAnimSpeedEasy = playerData->m_trickAnimSpeedEasy;
    player->m_trickAnimSpeedMedium = playerData->m_trickAnimSpeedMedium;
    player->m_trickAnimSpeedHard = playerData->m_trickAnimSpeedHard;
    player->SetState(PH_STATE_SCRIPTED);
    BindPHPlayerLib(g_scriptMachine);
    return player;
}

// 0x801D2F78
void IThink_PH_Player::Release() {
    this->~IThink_PH_Player();
    MemFree(this);
}

// 0x801D2FBC
// Finds the ramp manager and the camera target, which it makes its child 5 behind it, and takes
// over the collision callback
bool IThink_PH_Player::Activate() {
    bool result = IThinkPlayer::Activate();
    IThinkPlayerObject* object = GetPlayerObject();
    float speedModifier = GetCurveValue(PH_CURVE_MAX_SPEED_MODIFIER, false, m_difficulty);
    if (m_padIndex >= 0) {
        m_maxSpeed *= 1.0f - speedModifier;
    } else {
        m_maxSpeed *= 1.0f + speedModifier;
    }
    GameObject* manager = object->m_world->FindObject(m_managerName);
    if (manager != 0 && manager->GetType() == GOT_PH_MANAGER && manager->m_think != 0) {
        m_rampManager = manager->GetHandle();
    }
    if (object->m_collide != 0) {
        CollisionObject* body = object->m_collide->m_object;
        if (body != 0 && body->m_onTouch != 0) {
            m_prevOnTouch = body->m_onTouch;
            body->m_onTouch = PH_OnPlayerTouch;
        }
    }
    GameObject* target = object->m_world->FindObject(m_cameraTargetName);
    if (target != 0) {
        m_cameraTarget = target->GetHandle();
        Matrix matrix;
        SetIdentity(&matrix);
        matrix.pos.x = 0.0f;
        matrix.pos.y = 0.0f;
        matrix.pos.z = -5.0f;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(target->m_frame, &matrix, 0);
        object->GetOrCreateHierarchy()->AddChild(target->GetOrCreateHierarchy(), 0);
    }
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    mover->SetScriptFlags(0);
    mover->SetTopSpeed(0.0f);
    mover->SetFlags(0);
    return result;
}

// 0x801D31D8
inline void IThink_PH_Player::SetState(int a_state) {
    if (a_state == m_state) {
        return;
    }
    switch (a_state) {
    case PH_STATE_RIDING:
        m_isOnGround = true;
        m_jumpStage = PH_JUMP_NONE;
        break;
    case PH_STATE_SCRIPTED:
        break;
    case PH_STATE_CRASHING:
        break;
    }
    m_state = a_state;
}

// 0x801D320C
void IThink_PH_Player::Update(float a_dt) {
    m_timeSinceLanding += a_dt;
    if (m_isSpeedScaled) {
        if (m_speedScaleTarget > 1.0f) {
            if (m_speedScaleTime < 0.2f) {
                float fraction = Clamp(m_speedScaleTime / 0.2f, 0.0f, 1.0f);
                float curve = GetCurveValue(PH_CURVE_BOOST_HARMONIC, false, fraction);
                m_speedScale = curve * (m_speedScaleTarget - m_speedScaleStart) + m_speedScaleStart;
            } else if (m_speedScale != m_speedScaleTarget) {
                m_speedScale = m_speedScaleTarget;
            }
        }
        m_speedScaleTime += a_dt;
        if (m_speedScaleTime >= m_speedScaleDuration) {
            if (m_speedScale > 1.0f) {
                CallScriptFunction(GetPlayerObject(), "OnBoostFinish");
            }
            m_speedScale = 1.0f;
            m_isSpeedScaled = false;
        }
    }
    if (!m_isOnSlowTerrain && m_isTouchingSlowTerrain) {
        m_isOnSlowTerrain = true;
        PH_CallScriptString(GetPlayerObject(), "OnSlowTerrainStart", m_slowTerrainName);
        GameObject* object = GetPlayerObject();
        if (object != 0) {
            Matrix matrix = object->GetMatrix();
            Vector3 position(matrix.pos);
            position.y += 0.2f;
            position.x += 0.1f;
            matrix.pos.x = position.x;
            matrix.pos.y = position.y;
            matrix.pos.z = position.z;
            matrix.flags &= ~MATRIX_IDENTITY;
            RwFrameTransform(object->m_frame, &matrix, 0);
        }
    }
    if (m_isOnSlowTerrain && !m_isTouchingSlowTerrain) {
        m_isOnSlowTerrain = false;
        PH_CallScriptString(GetPlayerObject(), "OnSlowTerrainEnd", m_slowTerrainName);
    }
    switch (m_state) {
    case PH_STATE_RIDING:
        UpdateRiding(a_dt);
        break;
    case PH_STATE_SCRIPTED:
        UpdateScripted(a_dt);
        break;
    case PH_STATE_CRASHING:
        UpdateCrashing(a_dt);
        break;
    }
    UpdateEffects(a_dt);
    m_isTouchingSlowTerrain = false;
}

// 0x801D34F8
void IThink_PH_Player::UpdateRiding(float a_dt) {
    IThinkPlayerObject* object = GetPlayerObject();
    IAnimate* animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    float gravity = mover->GetGravityVector()->y;
    animate = object->m_animate;
    UpdateTopSpeed(&m_anims[PH_ANIM_PEDAL_FAST]);
    Matrix matrix = object->m_frame->modelling;
    Vector3 position(matrix.pos);
    if (m_jumpStage == PH_JUMP_NONE && m_rampLength > 0.0f && position.x > m_rampLength + m_rampStartX + 0.8f) {
        m_rampLength = -1.0f;
        CallScriptFunction(GetPlayerObject(), "OnDeactivateRamp");
    }
    if (m_jumpStage == PH_JUMP_APPROACH && position.x >= m_takeOffX) {
        m_hasStacked = false;
        m_velocity.y = m_jumpSpeed;
        float root = sqrtf(2.0f * gravity * -position.y + m_jumpSpeed * m_jumpSpeed);
        m_airTime = 0.0f;
        m_jumpDuration = (-root - m_jumpSpeed) / gravity;
        m_jumpStage = PH_JUMP_TAKE_OFF;
        m_rampLength = -1.0f;
        mover->SetGravityEnabled(false);
        PH_CallScriptInt(GetPlayerObject(), "OnJumpLaunch", m_rampType);
    }
    if (m_jumpStage == PH_JUMP_TAKE_OFF) {
        m_velocity.y += gravity * a_dt;
        m_airTime += a_dt;
        if (!mover->IsOnFloor() || m_rampType == -1) {
            m_jumpStage = PH_JUMP_AIR;
        }
    } else if (m_jumpStage == PH_JUMP_AIR) {
        m_velocity.y += gravity * a_dt;
        m_airTime += a_dt;
        if (mover->IsOnFloor()) {
            if (m_trick >= 0) {
                m_hasStacked = true;
                m_speedScale = 1.0f;
                m_isSpeedScaled = false;
                m_velocity.x = m_velocity.y = m_velocity.z = 0.0f;
                PH_CallScriptInt(GetPlayerObject(), "OnJumpStack", m_rampType);
            } else {
                if (m_rampType >= 0) {
                    m_timeSinceLanding = 0.0f;
                }
                PH_CallScriptInt(GetPlayerObject(), "OnJumpLand", m_rampType);
            }
            m_isOnGround = true;
            mover->SetGravityEnabled(true);
            m_jumpStage = PH_JUMP_NONE;
            m_hasJustLanded = true;
            m_trick = PH_TRICK_NONE;
            m_velocity.y = 0.0f;
        }
    }
    if (m_jumpStage == PH_JUMP_AIR || m_jumpStage == PH_JUMP_TAKE_OFF) {
        int trick = PH_TRICK_NONE;
        if (m_padIndex >= 0) {
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            if (pad != 0) {
                if (pad->JustPressed(PH_ACTION_TRICK_SMALL)) {
                    trick = PH_TRICK_SMALL;
                }
                if (pad->JustPressed(PH_ACTION_TRICK_MEDIUM)) {
                    trick = PH_TRICK_MEDIUM;
                }
                if (pad->JustPressed(PH_ACTION_TRICK_LONG)) {
                    trick = PH_TRICK_LONG;
                }
            }
        } else {
            trick = PickTrick();
        }
        if (trick > PH_TRICK_NONE) {
            if (m_trick == PH_TRICK_NONE) {
                m_trick = trick;
                PH_CallScriptInt(GetPlayerObject(), "OnTrickStart", m_trick);
            } else {
                int anim = -1;
                if (m_trick == PH_TRICK_SMALL) {
                    anim = PH_ANIM_TRICK_SMALL;
                } else if (m_trick == PH_TRICK_MEDIUM) {
                    anim = PH_ANIM_TRICK_MEDIUM;
                } else if (m_trick == PH_TRICK_LONG) {
                    anim = PH_ANIM_TRICK_LONG;
                }
                if (anim != -1 && m_anims[anim].GetPhase() > m_inputCutOff) {
                    PH_CallScriptInt(GetPlayerObject(), "OnTrickComplete", m_trick);
                    if (m_trick == trick && m_anims[anim].m_blend != 0) {
                        m_anims[anim].m_blend->SetPhase(0.0f);
                    }
                    m_trick = trick;
                    PH_CallScriptInt(GetPlayerObject(), "OnTrickStart", m_trick);
                }
            }
        }
    }
    bool pedal = false;
    if (!m_isScripted) {
        if (m_padIndex >= 0) {
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            if (pad != 0) {
                float stick = pad->GetAxis(0) / 127.0f;
                if (fabsf(stick) > 0.1f && m_jumpStage != PH_JUMP_APPROACH) {
                    m_velocity.z = stick * m_sideSpeed;
                } else {
                    m_velocity.z = 0.0f;
                }
                if (m_speedScale <= 1.0f && mover->IsOnFloor() && pad->IsHeld(PH_ACTION_PEDAL)) {
                    pedal = true;
                }
            } else {
                mover->SetFlags(0);
            }
        } else {
            SteerComputer(a_dt, &pedal);
        }
    }
    if (m_isOnSlowTerrain) {
        m_velocity.z *= m_slowFactor;
    }
    if (m_speedScale <= 1.0f) {
        if (mover->IsOnFloor()) {
            if (pedal) {
                float topSpeed = m_speedScale * m_maxSpeed;
                if (m_isOnSlowTerrain) {
                    topSpeed *= m_slowFactor;
                }
                float gain = m_acceleration * a_dt;
                float speed = m_velocity.x + gain;
                if (speed < topSpeed) {
                    m_velocity.x = speed;
                }
                if (!m_isPedalling) {
                    m_isPedalling = true;
                    CallScriptFunction(GetPlayerObject(), "OnPedalPress");
                }
            } else {
                m_isPedalling = false;
                if (m_isOnSlowTerrain) {
                    m_velocity.x -= a_dt * (m_slowFriction * m_velocity.x);
                } else {
                    m_velocity.x -= a_dt * (m_friction * m_velocity.x);
                }
                if (m_velocity.x < 0.1f) {
                    m_velocity.x = 0.0f;
                }
            }
        }
    } else {
        m_velocity.x = m_jumpSpeedFraction * (m_speedScale * m_maxSpeed);
        if (m_isOnSlowTerrain) {
            m_velocity.x *= m_slowFactor;
        }
    }
    Vector3 step = m_velocity * a_dt;
    mover->MoveBy(&step, false);
    m_animController.BeginUpdate(animate);
    UpdateAnimations(mover, animate);
    m_animController.EndUpdate();
}

// 0x801D3E70
void IThink_PH_Player::SteerComputer(float a_dt, bool* a_pedal) {
    bool found = false;
    IThinkPlayerObject* object = GetPlayerObject();
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    const RwV3d& objectPos = object->m_frame->modelling.pos;
    Vector3Inline position;
    position.x = objectPos.x;
    position.y = objectPos.y;
    position.z = objectPos.z;
    if (m_speedScale <= 1.0f && mover->IsOnFloor()) {
        *a_pedal = true;
    }
    m_velocity.z = 0.0f;
    Vector3Inline target;
    IThink_PH_Manager* manager = GetRampManager();
    if (manager != 0) {
        found = manager->FindNextRamp(&position, m_lane, &target);
    }
    if (m_jumpStage != PH_JUMP_APPROACH) {
        if (!found) {
            target = position;
        }
        int side = ChooseSide(&target);
        m_velocity.z = side * m_sideSpeed;
    }
}

// 0x801D3F94
// The tricks are picked for the whole jump at once: only as many as fit in it, or, the less often
// the higher the difficulty curve is, any ten
int IThink_PH_Player::PickTrick() {
    if (m_needsNewTricks) {
        m_needsNewTricks = false;
        if (RandRange(0.0f, 1.0f) > GetCurveValue(PH_CURVE_BOT_BOOST_INTELLIGENCE, false, m_difficulty)) {
            for (int i = 0; i < ARRAY_SIZE(m_botTricks); i++) {
                m_botTricks[i] = (int)RandRange(0.0f, 3.0f);
#if FIX_BUGS
                if (m_botTricks[i] >= PH_TRICK_COUNT) {
                    m_botTricks[i] = PH_TRICK_COUNT - 1;
                }
#endif
                if (i != 0 && m_botTricks[i] == m_botTricks[i - 1]) {
                    m_botTricks[i] = (m_botTricks[i] + 1) % PH_TRICK_COUNT;
                }
            }
        } else {
            float lengths[PH_TRICK_COUNT];
            lengths[PH_TRICK_SMALL] = GetAnimDuration(m_anims[PH_ANIM_TRICK_SMALL]) / m_trickAnimSpeedMedium;
            lengths[PH_TRICK_MEDIUM] = GetAnimDuration(m_anims[PH_ANIM_TRICK_MEDIUM]) / m_trickAnimSpeedMedium;
            lengths[PH_TRICK_LONG] = GetAnimDuration(m_anims[PH_ANIM_TRICK_LONG]) / m_trickAnimSpeedMedium;
            float used = 0.0f;
            for (int i = 0; i < ARRAY_SIZE(m_botTricks); i++) {
                //! @bug: RandRange includes its maximum (when rand() is 32767), so a pick can be 3. Here
                //! that reads past lengths; in the random picks above it makes a trick of no kind.
                int choice = (int)RandRange(0.0f, 3.0f);
#if AVOID_UB || FIX_BUGS
                if (choice >= PH_TRICK_COUNT) {
                    choice = PH_TRICK_COUNT - 1;
                }
#endif
                if (i != 0 && choice == m_botTricks[i - 1]) {
                    choice = (choice + 1) % PH_TRICK_COUNT;
                }
                if (used + lengths[choice] < m_jumpDuration) {
                    used += lengths[choice];
                    m_botTricks[i] = choice;
                } else {
                    m_botTricks[i] = -1;
                }
            }
        }
        m_botTrickIndex = 0;
    }
    int trick;
    if (m_trick == PH_TRICK_NONE) {
#if AVOID_UB
        // more tricks in one jump than m_botTricks holds would read past it
        if (m_botTrickIndex >= ARRAY_SIZE(m_botTricks)) {
            return PH_TRICK_NONE;
        }
#endif
        trick = m_botTricks[m_botTrickIndex];
        if (trick > PH_TRICK_NONE) {
            m_botTrickIndex++;
        }
    } else {
        trick = PH_TRICK_NONE;
    }
    return trick;
}

// 0x801D4260
void IThink_PH_Player::UpdateScripted(float a_dt) {
    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
    m_anims[PH_ANIM_IDLE].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x801D42A8
void IThink_PH_Player::UpdateCrashing(float a_dt) {
    IThinkPlayerObject* object = GetPlayerObject();
    m_animController.BeginUpdate(object->m_animate);
    m_anims[PH_ANIM_WALL_HIT].m_weight = 1.0f;
    if (m_anims[PH_ANIM_WALL_HIT].GetPhase() > 0.9f) {
        static_cast<IMoveBiPed*>(object->m_move)->StopPhysics();
        m_anims[PH_ANIM_IDLE].m_weight = 1.0f;
        SetState(PH_STATE_RIDING);
    }
    m_animController.EndUpdate();
}

// 0x801D4364
void IThink_PH_Player::AddToScore(int a_points) {
    m_score += a_points;
    m_score = Max(0, m_score);
    PH_CallScriptInts(GetPlayerObject(), "OnScoreUpdate", m_score, a_points);
}

// 0x801D43C4
inline IThink_PH_Manager* IThink_PH_Player::GetRampManager() {
    GameObject* object = GetObject(m_rampManager);
    return object != 0 ? static_cast<IThink_PH_Manager*>(object->m_think) : 0;
}

// 0x801D4410
void IThink_PH_Player::UpdateAnimations(IMoveBiPed* a_mover, IAnimate* a_animate) {
    float speed = sqrtf(m_velocity.LengthSquared());
    m_anims[PH_ANIM_IDLE].m_weight = -1.0f;
    if (speed > 0.001f) {
        if (m_jumpStage == PH_JUMP_TAKE_OFF || m_jumpStage == PH_JUMP_AIR) {
            int anim = PH_ANIM_JUMP_IDLE;
            m_anims[PH_ANIM_JUMP_LAND].m_weight = -1.0f;
            if (m_trick == PH_TRICK_SMALL) {
                anim = PH_ANIM_TRICK_SMALL;
            } else if (m_trick == PH_TRICK_MEDIUM) {
                anim = PH_ANIM_TRICK_MEDIUM;
            } else if (m_trick == PH_TRICK_LONG) {
                anim = PH_ANIM_TRICK_LONG;
            }
            if (m_trick >= 0) {
                if (m_padIndex >= 0) {
                    if (m_difficulty < 0.33f) {
                        m_anims[anim].SetSpeed(m_trickAnimSpeedEasy);
                    } else if (m_difficulty > 0.66f) {
                        m_anims[anim].SetSpeed(m_trickAnimSpeedHard);
                    } else {
                        m_anims[anim].SetSpeed(m_trickAnimSpeedMedium);
                    }
                } else {
                    m_anims[anim].SetSpeed(m_trickAnimSpeedMedium);
                }
            }
            m_anims[anim].m_weight = 1.0f;
            if (m_trick >= 0 && m_anims[anim].GetPhase() > 0.9f) {
                m_anims[PH_ANIM_JUMP_IDLE].m_weight = 1.0f;
                PH_CallScriptInt(GetPlayerObject(), "OnTrickComplete", m_trick);
                m_trick = PH_TRICK_NONE;
            }
        } else if (m_isHitByTree) {
            m_anims[PH_ANIM_TREE_HIT].m_weight = 1.0f;
            if (m_anims[PH_ANIM_TREE_HIT].GetPhase() > 0.9f) {
                m_anims[PH_ANIM_PEDAL_SLOW].m_weight = 1.0f;
                m_isHitByTree = false;
            }
        } else if (m_isOnSlowTerrain) {
            m_anims[PH_ANIM_PEDAL_ROUGH].SetSpeed(Clamp(speed, 0.1f, 1.0f));
            m_anims[PH_ANIM_PEDAL_ROUGH].m_weight = 1.0f;
        } else if (m_hasJustLanded) {
            int anim = PH_ANIM_JUMP_LAND;
            if (m_hasStacked) {
                anim = PH_ANIM_JUMP_STACK;
            }
            m_anims[anim].m_weight = 1.0f;
            if (m_anims[anim].GetPhase() > 0.9f) {
                if (m_hasStacked) {
                    m_anims[PH_ANIM_IDLE].m_weight = 1.0f;
                } else {
                    m_anims[PH_ANIM_PEDAL_FAST].m_weight = 1.0f;
                }
                m_hasJustLanded = false;
                m_hasStacked = false;
            }
        } else if (m_speedScale >= 1.0f && speed >= m_maxSpeed / 2.0f) {
            if (m_velocity.z > 2.0f) {
                m_anims[PH_ANIM_PEDAL_RIGHT_FAST].m_weight = 1.0f;
            } else if (m_velocity.z < -2.0f) {
                m_anims[PH_ANIM_PEDAL_LEFT_FAST].m_weight = 1.0f;
            } else {
                m_anims[PH_ANIM_PEDAL_FAST].m_weight = 1.0f;
            }
        } else {
            float rate = Clamp(speed, 0.1f, 1.0f);
            if (m_velocity.z > 2.0f) {
                m_anims[PH_ANIM_PEDAL_RIGHT_SLOW].SetSpeed(rate);
                m_anims[PH_ANIM_PEDAL_RIGHT_SLOW].m_weight = 1.0f;
            } else if (m_velocity.z < -2.0f) {
                m_anims[PH_ANIM_PEDAL_LEFT_SLOW].SetSpeed(rate);
                m_anims[PH_ANIM_PEDAL_LEFT_SLOW].m_weight = 1.0f;
            } else {
                m_anims[PH_ANIM_PEDAL_SLOW].SetSpeed(rate);
                m_anims[PH_ANIM_PEDAL_SLOW].m_weight = 1.0f;
            }
        }
    } else {
        if (m_anims[PH_ANIM_IDLE].m_blend == 0) {
            m_isPedalling = false;
            // The script calls this a_inScriptedState but gets the opposite; it doesn't use it
            int notScripted = m_isScripted ? 0 : 1;
            PH_CallScriptInt(GetPlayerObject(), "OnIdleAnimStart", notScripted);
            if (m_isScripted) {
                SetState(PH_STATE_SCRIPTED);
            }
        }
        m_anims[PH_ANIM_IDLE].m_weight = 1.0f;
    }
}

// 0x801D4944
void IThink_PH_Player::NameAnimations() {
    m_anims[PH_ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[PH_ANIM_IDLE].m_name = "Idle";
    m_anims[PH_ANIM_PEDAL_SLOW].m_flags = ANIM_CYCLE;
    m_anims[PH_ANIM_PEDAL_SLOW].m_name = "PedalSlow";
    m_anims[PH_ANIM_PEDAL_LEFT_SLOW].m_flags = ANIM_CYCLE;
    m_anims[PH_ANIM_PEDAL_LEFT_SLOW].m_name = "PedalLeftSlow";
    m_anims[PH_ANIM_PEDAL_RIGHT_SLOW].m_flags = ANIM_CYCLE;
    m_anims[PH_ANIM_PEDAL_RIGHT_SLOW].m_name = "PedalRightSlow";
    m_anims[PH_ANIM_PEDAL_FAST].m_flags = ANIM_CYCLE;
    m_anims[PH_ANIM_PEDAL_FAST].m_name = "PedalFast";
    m_anims[PH_ANIM_PEDAL_LEFT_FAST].m_flags = ANIM_CYCLE;
    m_anims[PH_ANIM_PEDAL_LEFT_FAST].m_name = "PedalLeftFast";
    m_anims[PH_ANIM_PEDAL_RIGHT_FAST].m_flags = ANIM_CYCLE;
    m_anims[PH_ANIM_PEDAL_RIGHT_FAST].m_name = "PedalRightFast";
    m_anims[PH_ANIM_PEDAL_ROUGH].m_flags = ANIM_CYCLE;
    m_anims[PH_ANIM_PEDAL_ROUGH].m_name = "PedalRough";
    m_anims[PH_ANIM_TREE_HIT].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[PH_ANIM_TREE_HIT].m_name = "TreeHit";
    m_anims[PH_ANIM_TREE_HIT].m_blendOutTime = 0.1f;
    m_anims[PH_ANIM_WALL_HIT].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[PH_ANIM_WALL_HIT].m_name = "WallHit";
    m_anims[PH_ANIM_WALL_HIT].m_blendOutTime = 0.1f;
    m_anims[PH_ANIM_JUMP_IDLE].m_flags = ANIM_CYCLE;
    m_anims[PH_ANIM_JUMP_IDLE].m_name = "JumpIdle";
    m_anims[PH_ANIM_TRICK_SMALL].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[PH_ANIM_TRICK_SMALL].m_name = "TrickSmall";
    m_anims[PH_ANIM_TRICK_SMALL].m_blendOutTime = 0.1f;
    m_anims[PH_ANIM_TRICK_MEDIUM].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[PH_ANIM_TRICK_MEDIUM].m_name = "TrickMedium";
    m_anims[PH_ANIM_TRICK_MEDIUM].m_blendOutTime = 0.1f;
    m_anims[PH_ANIM_TRICK_LONG].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[PH_ANIM_TRICK_LONG].m_name = "TrickLong";
    m_anims[PH_ANIM_TRICK_LONG].m_blendOutTime = 0.1f;
    m_anims[PH_ANIM_JUMP_LAND].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[PH_ANIM_JUMP_LAND].m_name = "JumpLand";
    m_anims[PH_ANIM_JUMP_LAND].m_blendOutTime = 0.1f;
    m_anims[PH_ANIM_JUMP_STACK].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[PH_ANIM_JUMP_STACK].m_name = "JumpStack";
    m_anims[PH_ANIM_JUMP_STACK].m_blendOutTime = 0.1f;
}

// 0x801D4B64
// The pedal events play their sound while it's on the floor
void IThink_PH_Player::OnAnimationEvent(AnimControllerEntry* a_anim, const char* a_event) {
    IThinkPlayer::OnAnimationEvent(a_anim, a_event);
    String name(a_event);
    name.ToLower();
    if (strcmp(name.CStr(), "pedal_r") == 0 || strcmp(name.CStr(), "pedal_l") == 0) {
        if (static_cast<IMoveBiPed*>(GetPlayerObject()->m_move)->IsOnFloor()) {
            String sound(m_soundPrefix);
            sound += name;
            if (g_world->m_sounds != 0) {
                g_world->m_sounds->PlaySound(sound, false, 0.0f);
            }
        }
    }
}

// The think part of the object a script function was called on (NULL if it isn't a player)
static inline IThink_PH_Player* GetThisPlayer(gmThread* a_thread) {
    GameObject* object = static_cast<GameObject*>(a_thread->ThisUser_NoChecks());
    if (object == 0) {
        return 0;
    }
    return object->GetType() != GOT_PH_PLAYER ? 0 : static_cast<IThink_PH_Player*>(object->m_think);
}

// The script functions, named after their script names (real); the gmf prefix is made up

// 0x801D4C58
// PH_ScriptedStateEnable(on): the scripts take charge of the player, or give it back
static int gmfPH_ScriptedStateEnable(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_PH_Player* player = GetThisPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(on, 0);
    if (!on) {
        player->m_isScripted = false;
        player->SetState(PH_STATE_RIDING);
    } else {
        player->m_isScripted = true;
        player->m_velocity.z = 0.0f;
    }
    return GM_OK;
}

// 0x801D4D6C
// PH_GetScore(): a leftover, no script calls it
static int gmfPH_GetScore(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_PH_Player* player = GetThisPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(player->m_score);
    return GM_OK;
}

// 0x801D4E4C
// PH_AddToScore(points)
static int gmfPH_AddToScore(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_PH_Player* player = GetThisPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(points, 0);
    player->AddToScore(points);
    return GM_OK;
}

// 0x801D4F24
// PH_ActivateRamp(rampLength)
static int gmfPH_ActivateRamp(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_PH_Player* player = GetThisPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(rampLength, 0);
    player->ActivateRamp(rampLength);
    return GM_OK;
}

// 0x801D5034
// PH_GetVelocity()
static int gmfPH_GetVelocity(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_PH_Player* player = GetThisPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    gmVector3_Push(a_thread, &player->m_velocity.x);
    return GM_OK;
}

// 0x801D50EC
// PH_SetFriction(friction): a leftover, no script calls it
static int gmfPH_SetFriction(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_PH_Player* player = GetThisPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(friction, 0);
    player->m_friction = friction;
    return GM_OK;
}

// 0x801D51FC
// PH_SetInputCutOff(cutOff)
static int gmfPH_SetInputCutOff(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_PH_Player* player = GetThisPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(cutOff, 0);
    player->m_inputCutOff = cutOff;
    return GM_OK;
}

static gmFunctionEntry s_PH_PlayerLib[7] = {
    {"PH_ScriptedStateEnable", gmfPH_ScriptedStateEnable},
    {"PH_GetScore", gmfPH_GetScore},
    {"PH_AddToScore", gmfPH_AddToScore},
    {"PH_ActivateRamp", gmfPH_ActivateRamp},
    {"PH_GetVelocity", gmfPH_GetVelocity},
    {"PH_SetFriction", gmfPH_SetFriction},
    {"PH_SetInputCutOff", gmfPH_SetInputCutOff},
};

// 0x801D530C
void BindPHPlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_PH_PlayerLib, ARRAY_SIZE(s_PH_PlayerLib));
}

// For steering: a ramp's score; what the distance to something solid, a coral tree and slow terrain
// is multiplied by; and what a clear way's score is multiplied by
static float s_steerWeights[5] = {100.0f, 1.0f, 2.0f, 5.0f, 10.0f};

// 0x801D533C
void IThink_PH_Player::HandleCollision(GameObject* a_other, CollisionHit* a_hit) {
    if (a_other != 0 && a_other->m_script != 0) {
        const char* none = "";
        String type(a_other->m_script->GetString("m_ObjectType", none));
        if (type.Length() > 0) {
            if (strcmp(type.CStr(), "Solid") == 0) {
                IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
                const Vector3* current = mover->GetImpulse();
                float speed = sqrtf(current->x * current->x + current->y * current->y + current->z * current->z);
                if (speed < 0.1f) {
                    if (a_hit->m_normal.DominantAxis() == 2) {
                        if (m_jumpStage == PH_JUMP_NONE) {
                            m_speedScale = 1.0f;
                            m_isSpeedScaled = false;
                            PH_CallScriptObject(GetPlayerObject(), "OnCollideSolidSide", a_other->GetHandle());
                            Vector3 impulse(m_crashImpulse);
                            impulse.x = 0.0f;
                            impulse.z *= a_hit->m_normal.z < 0.0f ? -1.0f : 1.0f;
                            mover->ApplyPhysicsImpulse(&impulse);
                            m_hasJustLanded = false;
                            m_rampLength = -1.0f;
                        }
                    } else {
                        m_trick = PH_TRICK_NONE;
                        float side = m_velocity.z < 0.0f ? -1.0f : 1.0f;
                        m_velocity.x = m_velocity.y = m_velocity.z = 0.0f;
                        m_speedScale = 1.0f;
                        m_isSpeedScaled = false;
                        PH_CallScriptObject(GetPlayerObject(), "OnCollideSolid", a_other->GetHandle());
                        Vector3 impulse(m_crashImpulse);
                        impulse.z *= side;
                        mover->ApplyPhysicsImpulse(&impulse);
                        if (m_jumpStage != PH_JUMP_NONE) {
                            mover->SetGravityEnabled(true);
                            m_jumpStage = PH_JUMP_NONE;
                        }
                        m_hasJustLanded = false;
                        m_rampLength = -1.0f;
                        SetState(PH_STATE_CRASHING);
                    }
                }
            } else if (strcmp(type.CStr(), "CoralTree") == 0) {
                m_isSpeedScaled = true;
                m_speedScale = m_treeSpeedScale;
                m_speedScaleTarget = m_treeSpeedScale;
                m_speedScaleDuration = m_treeSlowTime;
                m_jumpSpeedFraction = 1.0f;
                m_speedScaleTime = 0.0f;
                m_isHitByTree = true;
                m_hasJustLanded = false;
                Vector3 pos(a_other->m_frame->modelling.pos);
                PH_CallScriptVector(GetPlayerObject(), "OnCollideCoralTree", pos, a_other->m_name);
                World* world = GetPlayerObject()->m_world;
                GameObjectHandle handle(a_other);
                if (world->m_destroyQueue.Find(handle) == -1) {
                    world->m_destroyQueue.Add(handle);
                }
            } else if (strcmp(type.CStr(), "SlowTerrain") == 0) {
                m_slowTerrainName = a_other->m_name;
                m_isTouchingSlowTerrain = true;
                m_hasJustLanded = false;
            }
        }
    }
}

// 0x801D5874
// The collision callback: calls the replaced one, then deals with what the player touched
static void PH_OnPlayerTouch(CollisionObject* a_self, CollisionObject* a_other, int a_touch,
                             CollisionHit* a_hit) {
    if (a_self->m_collide != 0 && a_self->m_collide->m_isGMEnabled &&
        (a_other->m_collide == 0 || a_other->m_collide->m_isGMEnabled)) {
        ICollide* collide = a_self->m_collide;
        GameObject* object = collide->m_owner;
        if (object != 0 && object->GetType() == GOT_PH_PLAYER) {
            IThink_PH_Player* player = static_cast<IThink_PH_Player*>(object->m_think);
            if (player != 0) {
                player->m_prevOnTouch(a_self, a_other, a_touch, a_hit);
                if (a_touch == 1) {
                    player->HandleCollision(a_other->m_collide->m_owner, a_hit);
                }
            }
        }
    }
}

// The script's m_ObjectType property (real), "" if it has none
static inline const char* GetTypeString(GameObject* object) {
    const char* none = "";
    return object->m_script->GetString("m_ObjectType", none);
}

// 0x801D5944
// Casts spheres ahead from 16 places across the clear width of the track, and picks the best
int IThink_PH_Player::ChooseSide(Vector3Inline* a_target) {
    ZoneCollisionWorld* world = GetCollisionWorld(GetPlayerObject());
    if (world != 0) {
        CollisionHit hit;
        Matrix matrix = GetPlayerObject()->m_frame->modelling;
        Vector3 position(matrix.pos);
        float scores[16];
        float positions[16];
        bool isClear[16];
        int i;
        for (i = 0; i < ARRAY_SIZE(scores); i++) {
            isClear[i] = true;
            positions[i] = position.z;
            scores[i] = m_steer.m_probeRange;
        }
        CollisionObject* body = GetPlayerObject()->m_collide->m_object;
        int targetPlace = 0;
        int savedMask = body->m_blockMask;
        body->m_blockMask = 0;
        Vector3 from(position);
        from.y += 0.05f + m_steer.m_probeRadius;
        Vector3 left(from);
        left.z -= 100.0f;
        Vector3 right(from);
        right.z += 100.0f;
        // Not used (it's worked out again below). It stands in for an unused computation of the
        // original's; that this is the computation is a guess.
        float width = fabsf(right.z - left.z) / ARRAY_SIZE(scores);
        if (world->CastSegment(&from, &left, &hit, GROUP_OBJECT | GROUP_PLAYER,
                               (unsigned int)GetPlayerObject()->m_zones[0])) {
            left = hit.m_point;
        }
        if (world->CastSegment(&from, &right, &hit, GROUP_OBJECT | GROUP_PLAYER,
                               (unsigned int)GetPlayerObject()->m_zones[0])) {
            right = hit.m_point;
        }
        for (i = 0; i < ARRAY_SIZE(scores); i++) {
            from = left;
            width = (right.z - from.z) / ARRAY_SIZE(scores);
            from.z = (0.5f + i) * width + from.z;
            positions[i] = from.z;
            if (from.z < a_target->z) {
                targetPlace = i;
            }
            Vector3 to(from);
            to.x += m_steer.m_probeRange;
            to.y = 0.01f + m_steer.m_probeRadius;
            if (world->CastSphere(m_steer.m_probeRadius, &from, &to, &hit, GROUP_OBJECT | GROUP_PLAYER,
                                  (unsigned int)GetPlayerObject()->m_zones[0])) {
                ICollide* collide = hit.m_object->m_collide;
                if (collide != 0) {
                    GameObject* object = collide->m_owner;
                    if (object != 0 && object->m_script != 0) {
                        String type(GetTypeString(object));
                        if (type.Length() > 0) {
                            if (strcmp(type.CStr(), "Solid") == 0) {
                                isClear[i] = false;
                                from -= hit.m_point;
                                scores[i] = s_steerWeights[1] * sqrtf(from.LengthSquared());
                            } else if (strcmp(type.CStr(), "CoralTree") == 0) {
                                isClear[i] = false;
                                from -= hit.m_point;
                                scores[i] = s_steerWeights[2] * sqrtf(from.LengthSquared());
                            } else if (strcmp(type.CStr(), "SlowTerrain") == 0) {
                                isClear[i] = false;
                                from -= hit.m_point;
                                scores[i] = s_steerWeights[3] * sqrtf(from.LengthSquared());
                            } else if (strcmp(type.CStr(), "Ramp") == 0) {
                                scores[i] = s_steerWeights[0];
                            } else {
                                from -= hit.m_point;
                                scores[i] = sqrtf(from.LengthSquared());
                            }
                        } else {
                            from -= hit.m_point;
                            scores[i] = sqrtf(from.LengthSquared());
                        }
                    } else {
                        isClear[i] = false;
                        from -= hit.m_point;
                        scores[i] = sqrtf(from.LengthSquared());
                    }
                } else {
                    isClear[i] = false;
                    from -= hit.m_point;
                    scores[i] = sqrtf(from.LengthSquared());
                }
            }
            if (isClear[i]) {
                scores[i] *= s_steerWeights[4];
            }
        }
        GetPlayerObject()->m_collide->m_object->m_blockMask = savedMask;
        float bestScore = -1.0f;
        int bestPlace = 0;
        for (i = 0; i < ARRAY_SIZE(scores); i++) {
            if (i == targetPlace && isClear[i]) {
                scores[i] *= 2.0f;
            }
            if (scores[i] > bestScore) {
                bestScore = scores[i];
                bestPlace = i;
            } else if (bestScore == scores[i]) {
                if (fabsf(positions[i] - position.z) < fabsf(positions[bestPlace] - position.z)) {
                    bestPlace = i;
                    bestScore = scores[i];
                }
            }
        }
        if (fabsf(positions[bestPlace] - position.z) < width / 3.0f) {
            return 0;
        }
        if (positions[bestPlace] < position.z) {
            return -1;
        }
        return 1;
    }
    return 0;
}

// 0x801D67B0
void IThink_PH_Player::ActivateRamp(float a_rampLength) {
    IThink_PH_Manager* manager = GetRampManager();
    if (manager == 0) {
        return;
    }
    const RwV3d& objectPos = GetPlayerObject()->m_frame->modelling.pos;
    Vector3Inline position;
    position.x = objectPos.x;
    position.y = objectPos.y;
    position.z = objectPos.z;
    PH_RampHit hit;
    if (manager->FindRampAt(&position, m_lane, &hit)) {
        m_rampLength = a_rampLength;
        m_rampStartX = GetPlayerObject()->m_frame->modelling.pos.x;
        m_rampType = hit.m_type;
        if (m_timeSinceLanding <= m_consecutiveJumpTime) {
            AddToScore(m_consecutiveJumpPoints);
            CallScriptFunction(GetPlayerObject(), "OnConsecutiveJumps");
        }
        m_isOnGround = false;
        m_isSpeedScaled = true;
        m_speedScaleStart = m_speedScale;
        m_jumpSpeedFraction = Clamp(m_velocity.x / (m_speedScale * m_maxSpeed), 0.1f, 1.0f);
        m_speedScaleTarget = hit.m_boostScale;
        m_speedScaleDuration = hit.m_boostTime;
        m_speedScaleTime = 0.0f;
        m_needsNewTricks = true;
        m_jumpSpeed = hit.m_jumpSpeed * Lerp(0.25f, 1.0f, m_jumpSpeedFraction);
        m_takeOffX = hit.m_takeOffX;
        m_jumpStage = PH_JUMP_APPROACH;
        m_hasJustLanded = false;
        CallScriptFunction(GetPlayerObject(), "OnAutoBoost");
        AddToScore(hit.m_points);
    }
}
