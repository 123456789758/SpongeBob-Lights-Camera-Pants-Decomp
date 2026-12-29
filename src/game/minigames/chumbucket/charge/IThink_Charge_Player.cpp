// Charge!: the think part of the player, who carries a charge from the chargers to the
// checkpoints, steered by a pad or by itself, and its script functions (Charge_*).
// The file name is made up (the original's isn't known). The names after gmf are real (scripts),
// the rest made up.
#include "game/minigames/chumbucket/charge/IThink_Charge_Player.h"
#include "game/rendering/Viewport.h"
#include "game/system/SBLevel.h"
#include "game/minigames/chumbucket/charge/IThink_Charge_Checkpoint.h"
#include "game/minigames/chumbucket/charge/IThink_Charge_Turntable.h"
#include "game/UnlockIds.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/GameObject.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/world/World.h"
#include "engine/math/MatrixUtil.h"
#include "engine/memory/EngineHeap.h"
#include "engine/objects/parts/IPfx.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include "gmCallScript.h"
#include "engine/math/MatrixHelpers.h"
#include <math.h>
#include <stdio.h>

// The vector's default constructor, inline here (the target never calls it)
inline Vector3::Vector3() {}

// Takes a_point from a_object's parent's frame to the world (if it has a parent)
static inline void ToWorld(GameObject* a_object, Vector3& a_point) {
    if (a_object->GetOrCreateHierarchy()->GetParent() != 0) {
        RwMatrixTag* parent = &a_object->GetOrCreateHierarchy()->GetParent()->GetOwner()->m_frame->modelling;
        float x = parent->pos.x + (a_point.z * parent->at.x + (a_point.x * parent->right.x + a_point.y * parent->up.x));
        float y = parent->pos.y + (a_point.z * parent->at.y + (a_point.x * parent->right.y + a_point.y * parent->up.y));
        float z = parent->pos.z + (a_point.z * parent->at.z + (a_point.x * parent->right.z + a_point.y * parent->up.z));
        a_point.x = x;
        a_point.y = y;
        a_point.z = z;
    }
}

// In its parent's frame, if it has one
static inline Vector3 GetLocalPosition(GameObject* a_object) {
    Vector3 position(a_object->m_frame->modelling.pos);
    return position;
}

static inline Vector3 GetWorldPosition(GameObject* a_object) {
    Vector3 position(a_object->m_frame->modelling.pos);
    ToWorld(a_object, position);
    return position;
}

static inline IScript* GetScript(GameObject* a_object) {
    return a_object->m_script;
}

// 0x800DF5FC
IThink_Charge_Player::~IThink_Charge_Player() {
}

// 0x800DF6D0
IThink_Charge_Player* CreateIThink_Charge_Player(GameObject* a_object, IThink_Charge_PlayerData* a_data) {
    IThink_Charge_Player* part = (IThink_Charge_Player*)MemAlloc(sizeof(IThink_Charge_Player), 0);
    new (part) IThink_Charge_Player;
    part->SetOwner(a_object);
    part->SetUp(a_data, true);
    part->m_checkpointCount = a_data->m_checkpointCount;
    part->m_checkpointPrefix = a_data->m_checkpointPrefix;
    part->m_chargers.m_prefix = a_data->m_chargerPrefix;
    part->m_chargers.m_count = a_data->m_chargerCount;
    part->m_useDistance = a_data->m_useDistance;
    part->m_turntableName = a_data->m_turntableName;
    part->m_checkpointWait = a_data->m_checkpointWait;
    if (a_object->m_move != 0 && a_object->m_move->GetType() == 3) {
        a_object->m_move->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
    }
    BindChargePlayerLib(g_scriptMachine);
    return part;
}

// 0x800DF8A4
void IThink_Charge_Player::Release() {
    this->~IThink_Charge_Player();
    MemFree(this);
}

// 0x800DF8E8
// Finds the checkpoints, the chargers and the turntable by name
bool IThink_Charge_Player::Activate() {
    bool result = IThinkPlayer::Activate();
    int i;
    for (i = 1; i <= m_checkpointCount; i++) {
        char name[0x40];
        if (i < 10) {
            sprintf(name, "%s0%d", m_checkpointPrefix, i);
        } else {
            sprintf(name, "%s%d", m_checkpointPrefix, i);
        }
        GameObject* checkpoint = GetOwner()->m_world->FindObject(name);
        if (checkpoint != 0) {
            m_checkpoints.AddNew() = checkpoint;
            m_checkpointWaits.Add(0.0f);
        }
    }
    for (i = 1; i <= m_chargers.m_count; i++) {
        char name[0x40];
        if (i < 10) {
            sprintf(name, "%s0%d", m_chargers.m_prefix, i);
        } else {
            sprintf(name, "%s%d", m_chargers.m_prefix, i);
        }
        GameObject* charger = GetOwner()->m_world->FindObject(name);
        if (charger != 0) {
            m_chargers.m_objects.AddNew() = charger;
        }
    }
    GameObject* turntable = GetOwner()->m_world->FindObject(m_turntableName);
    m_turntable = turntable;
    return result;
}

// 0x800DFB08
void IThink_Charge_Player::Deactivate() {
    IThinkPlayer::Deactivate();
}

// 0x800DFB28
void Charge_PreDrawPlayer(IRender* a_part) {
}

// 0x800DFB2C
void IThink_Charge_Player::NameAnimations() {
    m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_IDLE].m_name = "Idle";
    m_anims[ANIM_WALK].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WALK].m_name = "Walk";
    m_anims[ANIM_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_RUN].m_name = "Run";
    m_anims[ANIM_TURN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_TURN].m_name = "Turn";
    m_anims[ANIM_ATTACK].m_flags = ANIM_CYCLE;
    m_anims[ANIM_ATTACK].m_name = "Attack";
    m_anims[ANIM_GENERATE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_GENERATE].m_name = "Generate";
    m_anims[ANIM_ZAPPED].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_ZAPPED].m_name = "Zapped";
    m_anims[ANIM_ZAPPED].m_fadeOutTime = 1.0f;
    m_anims[ANIM_BIG_ZAPPED].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_BIG_ZAPPED].m_name = "BigZapped";
    m_anims[ANIM_BIG_ZAPPED].m_fadeOutTime = 0.5f;
}

// 0x800DFC44
void IThink_Charge_Player::SetState(int a_state) {
    if (a_state != m_state) {
        switch (m_state) {
        case STATE_CHARGING:
            if (a_state != STATE_SCRIPTED) {
                m_charger.m_object = 0;
            }
            break;
        case STATE_DISCHARGING: {
            if (a_state != STATE_SCRIPTED) {
                m_checkpointTarget.m_object = 0;
            }
            IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetOwner()->m_move);
            mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
            mover->SetTopSpeed(0.0f);
            mover->SetFlags(0);
            break;
        }
        case STATE_SCRIPTED: {
            IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetOwner()->m_move);
            mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
            mover->SetTopSpeed(0.0f);
            mover->SetFlags(0);
            break;
        }
        }
        switch (a_state) {
        case STATE_IDLE:
            break;
        case STATE_SCRIPTED: {
            IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetOwner()->m_move);
            mover->SetScriptFlags(MOVE_OPT_UNSCALED);
            mover->SetTopSpeed(GetAnimMotionSpeed(m_anims[ANIM_RUN]));
            mover->SetFlags(0);
            break;
        }
        case STATE_CHARGING:
            m_charger.m_step = CHARGE_WAITING;
            m_buttonPressed = false;
            break;
        case STATE_DISCHARGING: {
            IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetOwner()->m_move);
            mover->SetScriptFlags(MOVE_OPT_UNSCALED);
            mover->SetTopSpeed(GetAnimMotionSpeed(m_anims[ANIM_RUN]));
            mover->SetFlags(0);
            m_checkpointTarget.m_step = DISCHARGE_START;
            break;
        }
        }
        m_state = a_state;
    }
}

// 0x800DFE90
// Steps the state, lets the turntable carry the player and leaks charge when not charging
void IThink_Charge_Player::Update(float a_dt) {
    switch (m_state) {
    default:
    case STATE_IDLE:
        StepIdle(a_dt);
        break;
    case STATE_SCRIPTED:
        StepScripted();
        break;
    case STATE_CHARGING:
        StepCharging(a_dt);
        break;
    case STATE_DISCHARGING:
        StepDischarging();
        break;
    }
    GameObject* turntable = GetObject(m_turntable);
    if (turntable != 0 && turntable->GetType() == GOT_CHARGE_TURNTABLE) {
        Charge_CarryOnTurntable(turntable->m_think, GetOwner(), a_dt);
    }
    if (m_state != STATE_CHARGING && m_charge > 0.000001f) {
        m_charge = -((a_dt * GetCurveValue(CURVE_LEAKAGE, 0, m_difficulty)) - m_charge);
    }
    PushOffCheckpoints();
    UpdateEffects(a_dt);
}

// 0x800DFFE8
// Walks by the pad, relative to the camera (a button uses the checkpoint in reach), or by itself
void IThink_Charge_Player::StepIdle(float a_dt) {
    GameObject* self = GetOwner();
    IAnimate* anim;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(self->m_move);
    anim = self->m_animate;
    UpdateTopSpeed(&m_anims[ANIM_RUN]);
    if (m_padIndex >= 0) {
        Viewport* view = ViewportAt(m_viewIndex);
        Camera* camera = view != 0 ? view->GetCamera() : 0;
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            float side = pad->GetAxis(0) / 127.0f;
            float forward = pad->GetAxis(1) / 127.0f;
            if (camera != 0) {
                RwMatrixTag* ltm = RwFrameGetLTM(camera->m_frame);
                Vector3 at(ltm->at);
                Vector3 right(ltm->right);
                Vector3 direction(0.0f, 0.0f, 0.0f);
                Vector3 flat;
                flat = at;
                flat.y = 0.0f;
                Normalize(flat);
                flat *= -forward;
                direction += flat;
                flat = right;
                flat.y = 0.0f;
                Normalize(flat);
                flat *= -side;
                direction += flat;
                direction *= m_topSpeed;
                float scale = m_animController.m_playSpeed;
                float speed = scale * sqrtf(direction.LengthSquared());
                float top = m_topSpeed * scale;
                if (speed > top) {
                    speed = top;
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
            }
            if (pad->JustPressed(CHARGE_ACTION_USE) && m_state != STATE_CHARGING) {
                UseNearestCheckpoint();
            }
        } else {
            mover->SetFlags(0);
        }
        m_animController.BeginUpdate(anim);
        BlendWalkAnimations(mover, anim);
        m_animController.EndUpdate();
    } else {
        if (m_isWalkingToTarget) {
            RestoreTarget(mover);
        }
        UpdateComputerPlayer(a_dt);
        if (m_isWalkingToTarget) {
            SteerAroundWalls(mover, false, a_dt);
        }
        m_animController.BeginUpdate(anim);
        BlendWalkAnimations(mover, anim);
        m_animController.EndUpdate();
    }
}

// 0x800E07D4
// A script has the mover: only the animations
void IThink_Charge_Player::StepScripted() {
    GameObject* self = GetOwner();
    IAnimate* anim = self->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(self->m_move);
    m_animController.BeginUpdate(anim);
    BlendWalkAnimations(mover, anim);
    m_animController.EndUpdate();
}

// 0x800E083C
void IThink_Charge_Player::CallOnCharge(GameObject* a_charger, GameObject* a_player) {
    if (a_charger != 0) {
        IScript* script = a_charger->m_script;
        IScript* playerScript = a_player->m_script;
        if (script != 0 && playerScript != 0) {
            if (gmCallScript::BeginObject("OnCharge", &script->m_table, script->GetUserObject(),
                                          true)) {
                gmCallScript::Thread()->m_user = (int)a_charger;
                gmCallScript::AddParamUser(playerScript->GetUserObject());
                gmCallScript::End();
            }
        }
    }
}

// 0x800E0AB4
// At a charger. A pad player presses the button, is held there until full, then backs off; a
// computer player just fills up.
void IThink_Charge_Player::StepCharging(float a_dt) {
    GameObject* const self = GetOwner();
    IAnimate* anim = self->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(self->m_move);
    GameObject* charger = GetObject(m_charger.m_object);
    switch (m_charger.m_step) {
    case CHARGE_WAITING:
        if (m_padIndex >= 0) {
            if (!m_buttonPressed || m_charge > 0.999999f) {
                if (m_buttonPressed) {
                    // Away from it, backwards
                    Matrix matrix = charger->m_frame->modelling;
                    Vector3 direction(matrix.at);
                    direction *= -1.0f;
                    mover->SetTarget(&direction);
                    mover->SetTopSpeed(m_topSpeed);
                    mover->SetFlags(MOVE_STATE_TO_TARGET);
                } else {
                    StepIdle(a_dt);
                }
            } else {
                mover->SetSpeed(0.0f);
                mover->SetFlags(0);
                mover->StopPhysics();
                if (charger != 0) {
                    // Faces the way it does (keeping its own size), and is pushed to where it is
                    Matrix faced = charger->m_frame->modelling;
                    TransformRemoveScale((Transform*)&faced, 0);
                    Matrix mine = self->m_frame->modelling;
                    Vector3 position(mine.pos);
                    Vector3 push(faced.pos);
                    Vector3 scale;
                    MatrixGetScale(&mine, &scale);
                    faced.pos.x = position.x;
                    faced.pos.y = position.y;
                    faced.pos.z = position.z;
                    ScaleAxes(faced, scale);
                    faced.flags &= ~MATRIX_IDENTITY;
                    RwFrameTransform(self->m_frame, &faced, 0);
                    push -= position;
                    mover->MoveBy(&push, false);
                }
                m_animController.BeginUpdate(anim);
                m_anims[ANIM_IDLE].m_weight = 1.0f;
                m_animController.EndUpdate();
            }
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            if (pad != 0 && pad->IsHeld(CHARGE_ACTION_USE) && !m_buttonPressed) {
                m_buttonPressed = true;
                m_charger.m_step = CHARGE_FILLING;
                m_generateTimeLeft = GetAnimDuration(m_anims[ANIM_GENERATE]);
                CallOnCharge(charger, self);
                ChargeUp(a_dt);
            }
        } else if (m_charge <= 0.999999f) {
            m_charger.m_step = CHARGE_FILLING;
            m_generateTimeLeft = GetAnimDuration(m_anims[ANIM_GENERATE]);
            CallOnCharge(charger, self);
            ChargeUp(a_dt);
            unk58C = 0.0f;
        } else {
            StepIdle(a_dt);
        }
        break;
    case CHARGE_FILLING:
        mover->SetFlags(0);
        mover->StopPhysics();
        mover->SetSpeed(0.0f);
        if (charger != 0) {
            // Faces the way it does (keeping its own size), and is pushed to where it is
            Matrix faced = charger->m_frame->modelling;
            TransformRemoveScale((Transform*)&faced, 0);
            Matrix mine = self->m_frame->modelling;
            Vector3 position(mine.pos);
            Vector3 push(faced.pos);
            Vector3 scale;
            MatrixGetScale(&mine, &scale);
            faced.pos.x = position.x;
            faced.pos.y = position.y;
            faced.pos.z = position.z;
            ScaleAxes(faced, scale);
            faced.flags &= ~MATRIX_IDENTITY;
            RwFrameTransform(self->m_frame, &faced, 0);
            push -= position;
            mover->MoveBy(&push, false);
        }
        m_generateTimeLeft -= a_dt;
        CallOnCharge(charger, self);
        m_charge += a_dt * GetCurveValue(CURVE_CHARGE_RATE, false, m_difficulty);
        if (m_charge > 0.999999f) {
            m_charge = 1.0f;
            m_charger.m_step = CHARGE_WAITING;
        }
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_GENERATE].m_weight = 1.0f;
        m_animController.EndUpdate();
        break;
    default:
        SetState(STATE_IDLE);
        break;
    }
}

// 0x800E13B4
// Turns to the checkpoint and zaps it (the Attack animation); half way through, the checkpoint
// turns to its color
void IThink_Charge_Player::StepDischarging() {
    GameObject* self = GetOwner();
    IAnimate* anim = self->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(self->m_move);
    GameObject* target = LookUpHandle(m_checkpointTarget.m_object);
    if (target == 0) {
        m_checkpointTarget.m_step = DISCHARGE_DONE;
    }
    switch (m_checkpointTarget.m_step) {
    case DISCHARGE_START: {
        mover->SetFlags(0);
        mover->StopPhysics();
        mover->SetSpeed(0.0f);
        m_checkpointTarget.m_step = DISCHARGE_TURN;
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_TURN].m_weight = 1.0f;
        m_animController.EndUpdate();
        // (The original stores the offset twice)
        Vector3 position(target->m_frame->modelling.pos);
        position = target->m_frame->modelling.pos;
        ToWorld(target, position);
        mover->SetTarget(&position);
        mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
        break;
    }
    case DISCHARGE_TURN: {
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_TURN].m_weight = 1.0f;
        m_animController.EndUpdate();
        if (mover->GetFlags() == 0) {
            m_checkpointTarget.m_step = DISCHARGE_ATTACK;
        } else {
            Vector3 position(target->m_frame->modelling.pos);
            ToWorld(target, position);
            mover->SetTarget(&position);
            mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
        }
        break;
    }
    case DISCHARGE_ATTACK:
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_ATTACK].m_weight = 1.0f;
        m_animController.EndUpdate();
        if (m_anims[ANIM_ATTACK].GetPhase() > 0.5f) {
            m_checkpointTarget.m_step = DISCHARGE_FINISH;
            IScript* script = GetScript(target);
            IScript* selfScript = GetScript(self);
            if (script != 0 && selfScript != 0) {
                if (gmCallScript::BeginObject("OnDischarge", &script->m_table, script->GetUserObject(),
                                              false)) {
                    gmCallScript::Thread()->m_user = (int)target;
                    gmCallScript::AddParamUser(selfScript->GetUserObject());
                    gmCallScript::End();
                }
            }
            if (target->GetType() == GOT_CHARGE_CHECKPOINT) {
                Charge_TakeCheckpoint(target->m_think, self);
                // The computer player leaves it alone for a while
                for (unsigned int i = 0; i < m_checkpoints.m_size; i++) {
                    if (GetObject(m_checkpoints.m_data[i]) == target) {
                        float& wait = m_checkpointWaits.m_data[i];
                        wait = m_checkpointWait * GetCurveValue(CURVE_LIKE_OPPONENT_TAGGED, false, m_difficulty);
                        break;
                    }
                }
            }
        }
        break;
    case DISCHARGE_FINISH:
        // Done once the animation is at its end, or has started again
        if (m_anims[ANIM_ATTACK].GetPhase() > 0.9f || m_anims[ANIM_ATTACK].GetPhase() <= 0.5f) {
            m_checkpointTarget.m_step = DISCHARGE_DONE;
            m_animController.BeginUpdate(anim);
            m_anims[ANIM_IDLE].m_weight = 1.0f;
            m_animController.EndUpdate();
        } else {
            m_animController.BeginUpdate(anim);
            m_anims[ANIM_ATTACK].m_weight = 1.0f;
            m_animController.EndUpdate();
        }
        break;
    default:
        SetState(STATE_IDLE);
        break;
    }
}

static inline const char* GetName(const GameObject* a_object) {
    return a_object->m_name.m_chars;
}

// a_speed, scaled by the computer player's speed curve
static inline float ScaleByDifficulty(IThinkPlayer* a_part, float a_speed, float a_difficulty) {
    return a_speed * a_part->GetCurveValue(IThink_Charge_Player::CURVE_BOT_SPEED, false, a_difficulty);
}

// 0x800E1B34
// With charge it goes to the best checkpoint that isn't its color, preferring ones near the middle
// of its own, ones with no color and ones it hasn't just used. Without, to the nearest free charger.
void IThink_Charge_Player::UpdateComputerPlayer(float a_dt) {
    GameObject* self = GetOwner();
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(self->m_move);
    const char* name = GetName(self);
    Vector3 position(self->m_frame->modelling.pos);
    mover->SetScriptFlags(MOVE_OPT_UNSCALED);
    mover->SetTopSpeed(ScaleByDifficulty(this, GetAnimMotionSpeed(m_anims[ANIM_RUN]), m_difficulty));
    if (m_charge > 0.000001f) {
        if (m_checkpoints.m_size != 0) {
            // The middle of the checkpoints of its color (or where it is)
            Vector3 middle(0.0f, 0.0f, 0.0f);
            int count = 0;
            for (unsigned int i = 0; i < m_checkpoints.m_size; i++) {
                GameObject* checkpoint = GetObject(m_checkpoints.m_data[i]);
                if (checkpoint != 0 && checkpoint->GetType() == GOT_CHARGE_CHECKPOINT
                    && strcmp(Charge_GetCheckpointOwner(checkpoint->m_think), name) == 0) {
                    Vector3 at = GetWorldPosition(checkpoint);
                    middle.x += at.x;
                    middle.z += at.z;
                    count++;
                }
            }
            if (count != 0) {
                float scale = 1.0f / (float)count;
                middle.x *= scale;
                middle.z *= scale;
            } else {
                middle.x = self->m_frame->modelling.pos.x;
                middle.z = self->m_frame->modelling.pos.z;
            }
            // The cheapest of the others
            GameObject* found = 0;
            float best = 1000.0f;
            float distance;
            Vector3 target;
            for (unsigned int i = 0; i < m_checkpoints.m_size; i++) {
                m_checkpointWaits.m_data[i] -= a_dt;
                GameObject* checkpoint = LookUpHandle(m_checkpoints.m_data[i]);
                if (checkpoint != 0 && checkpoint->GetType() == GOT_CHARGE_CHECKPOINT) {
                    IThink* checkpointPart = checkpoint->m_think;
                    if (strcmp(Charge_GetCheckpointOwner(checkpointPart), name) != 0) {
                        Vector3 at = GetWorldPosition(checkpoint);
                        Vector3 fromMiddle = at - middle;
                        fromMiddle.y = 0.0f;
                        float cost = sqrtf(fromMiddle.LengthSquared());
                        if (*Charge_GetCheckpointOwner(checkpointPart) != 0) {
                            cost += 100.0f * (1.0f - GetCurveValue(CURVE_LIKE_OPPONENT_TAGGED, false, m_difficulty));
                            World* world = self->m_world;
                            GameObject* owner =
                                world->FindObject(Charge_GetCheckpointOwner(checkpointPart));
                            if (owner != 0
                                && static_cast<IThinkPlayer*>(owner->m_think)->m_padIndex >= 0) {
                                cost += 5.0f * (1.0f - GetCurveValue(CURVE_LIKE_OPPONENT_TAGGED, false, m_difficulty));
                            }
                        }
                        if (m_checkpointWaits.m_data[i] > 0.0f) {
                            cost += 100.0f;
                        }
                        if (cost < best) {
                            best = cost;
                            found = checkpoint;
                            target = at;
                            Vector3 offset = at - position;
                            distance = sqrtf(offset.LengthSquared());
                        }
                    }
                }
            }
            if (found != 0) {
                m_isWalkingToTarget = distance > m_useDistance;
                target.y = position.y;
                mover->SetTarget(&target);
                mover->SetFlags(MOVE_STATE_TO_TARGET);
                if (!m_isWalkingToTarget) {
                    UseNearestCheckpoint();
                }
            }
        } else {
            mover->SetFlags(0);
        }
    } else if (m_checkpoints.m_size != 0) {
        // The nearest charger no other player is using
        GameObject* found = 0;
        float best = 1000.0f;
        Vector3 target;
        for (unsigned int i = 0; i < m_chargers.m_objects.m_size; i++) {
            GameObject* charger = LookUpHandle(m_chargers.m_objects.m_data[i]);
            if (charger != 0) {
                Vector3 at(charger->m_frame->modelling.pos);
                Vector3 offset = position - at;
                float distance = sqrtf(offset.LengthSquared());
                if (distance < best) {
                    SBLevel* world = static_cast<SBLevel*>(self->m_world);
                    int j;
                    unsigned int players = world->GetPlayerObjects().Size();
                    for (j = 0; j < players; j++) {
                        GameObjectHandle handle = world->GetPlayerObjects()[j];
                        GameObject* other = GetObject(handle);
                        if (other != 0 && other != self && other->GetType() == GOT_CHARGE_PLAYER) {
                            IThink_Charge_Player* part = static_cast<IThink_Charge_Player*>(other->m_think);
                            if (part != 0 && GetObject(part->m_charger.m_object) == charger) {
                                break;
                            }
                        }
                    }
                    if (j >= players) {
                        best = distance;
                        found = charger;
                        target = at;
                    }
                }
            }
        }
        if (found != 0) {
            m_isWalkingToTarget = true;
            target.y = position.y;
            mover->SetTarget(&target);
            mover->SetFlags(MOVE_STATE_TO_TARGET);
        } else {
            mover->SetFlags(0);
        }
    } else {
        mover->SetFlags(0);
    }
}

// 0x800E25B0
// The turn animation while turning, else idle, walk or run by the speed
void IThink_Charge_Player::BlendWalkAnimations(IMoveBiPed* a_mover, IAnimate* a_anim) {
    float speed = a_mover->GetSpeed();
    if (a_mover->GetFlags() & MOVE_STATE_STOP_TO_TURN) {
        m_anims[ANIM_TURN].m_weight = 1.0f;
        return;
    }
    if (m_animController.BlendBySpeed(speed, &m_anims[ANIM_IDLE], &m_anims[ANIM_WALK])) {
        if (speed > 0.001f) {
            m_anims[ANIM_WALK].m_weight = 1.0f;
            m_anims[ANIM_IDLE].m_weight = -1.0f;
            a_anim->SetMotionSpeed(speed, BONE_SET_WALK);
        }
    } else if (!m_animController.BlendBySpeed(speed, &m_anims[ANIM_WALK], &m_anims[ANIM_RUN])
               && m_animController.BlendBySpeed(speed, &m_anims[ANIM_RUN], 0)) {
        a_anim->SetMotionSpeed(speed, BONE_SET_RUN);
    }
}

// 0x800E26EC
void IThink_Charge_Player::UseNearestCheckpoint() {
    if (m_charge > 0.000001f) {
        GameObject* found = 0;
        Vector3 position = GetLocalPosition(GetOwner());
        float nearest = m_useDistance;
        for (unsigned int i = 0; i < m_checkpoints.m_size; i++) {
            GameObject* checkpoint = LookUpHandle(m_checkpoints.m_data[i]);
            if (checkpoint != 0) {
                Vector3 offset(checkpoint->m_frame->modelling.pos);
                ToWorld(checkpoint, offset);
                offset -= position;
                offset.y = 0.0f;
                float distance = offset.Magnitude();
                if (distance < nearest) {
                    nearest = distance;
                    found = checkpoint;
                }
            }
        }
        if (found != 0) {
            IScript* script = GetScript(found);
            IScript* selfScript = GetScript(GetOwner());
            if (script != 0 && selfScript != 0) {
                if (gmCallScript::BeginObject("OnInteract", &script->m_table, script->GetUserObject(),
                                              true)) {
                    gmCallScript::Thread()->m_user = (int)found;
                    gmCallScript::AddParamUser(selfScript->GetUserObject());
                    gmCallScript::End();
                }
            }
        }
    }
}

// 0x800E2BE0
// Keeps the player 0.4 away from the checkpoints
void IThink_Charge_Player::PushOffCheckpoints() {
    GameObject* self = GetOwner();
    Matrix matrix = self->m_frame->modelling;
    Vector3 position(matrix.pos);
    for (unsigned int i = 0; i < m_checkpoints.m_size; i++) {
        GameObject* checkpoint = GetObject(m_checkpoints.m_data[i]);
        if (checkpoint != 0) {
            Vector3 at = GetWorldPosition(checkpoint);
            Vector3 offset = at - position;
            offset.y = 0.0f;
            Vector3 direction = offset;
            float distance = sqrtf(offset.LengthSquared());
            if (distance < 0.4f && distance > 0.000001f) {
                float inverse = 1.0f / distance;
                direction *= inverse;
                Vector3 push = direction * -(0.4f - distance);
                static_cast<IMoveBiPed*>(self->m_move)->MoveBy(&push, false);
                return;
            }
        }
    }
}

static inline IThink_Charge_Player* GetChargePlayer(GameObject* a_object) {
    if (a_object == 0) {
        return 0;
    }
    if (a_object->GetType() != GOT_CHARGE_PLAYER) {
        return 0;
    }
    return static_cast<IThink_Charge_Player*>(a_object->m_think);
}

// 0x800E2F40
// Sets the charger the player is at, by name ("" for none)
int gmfCharge_SetChargerObject(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    IThink_Charge_Player* part = GetChargePlayer((GameObject*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (*name != 0) {
        part->m_charger.m_object = part->GetOwner()->m_world->FindObject(name);
        if (GetObject(part->m_charger.m_object) != 0) {
            part->SetState(IThink_Charge_Player::STATE_CHARGING);
        } else {
            return GM_EXCEPTION;
        }
    } else {
        part->m_charger.m_object = 0;
        if (part->m_state == IThink_Charge_Player::STATE_CHARGING) {
            part->SetState(IThink_Charge_Player::STATE_IDLE);
        }
    }
    return GM_OK;
}

// 0x800E30AC
// Adds to the charge, which stays between 0 and 1. A leftover, no script calls it
int gmfCharge_ModifyCharge(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(amount, 0);
    IThink_Charge_Player* part = GetChargePlayer((GameObject*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->m_charge += amount;
    if (part->m_charge > 1.0f) {
        part->m_charge = 1.0f;
    } else if (part->m_charge < 0.0f) {
        part->m_charge = 0.0f;
    }
    return GM_OK;
}

// 0x800E31E8
int gmfCharge_GetCharge(gmThread* a_thread) {
    IThink_Charge_Player* part = GetChargePlayer((GameObject*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(part->m_charge);
    return GM_OK;
}

// 0x800E32B4
// Discharges at the named checkpoint
int gmfCharge_StartDischarge(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    IThink_Charge_Player* part = GetChargePlayer((GameObject*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (*name != 0) {
        part->m_checkpointTarget.m_object = part->GetOwner()->m_world->FindObject(name);
        if (GetObject(part->m_checkpointTarget.m_object) != 0) {
            part->SetState(IThink_Charge_Player::STATE_DISCHARGING);
        } else {
            return GM_EXCEPTION;
        }
    } else {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x800E3404
// Takes the named object out of the player's checkpoints
int gmfCharge_RemoveCheckpoint(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    IThink_Charge_Player* part = GetChargePlayer((GameObject*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (*name != 0) {
        GameObject* checkpoint = part->GetOwner()->m_world->FindObject(name);
        if (checkpoint != 0) {
            for (unsigned int i = 0; i < part->m_checkpoints.m_size; i++) {
                if (GetObject(part->m_checkpoints.m_data[i]) == checkpoint) {
                    if (i < part->m_checkpoints.m_size) {
                        //! @bug: m_checkpointWaits keeps its entry, so the checkpoints after this one
                        //! get each other's waits. Nothing uses this: no script calls it.
                        part->m_checkpoints.Erase(i);
#if FIX_BUGS
                        part->m_checkpointWaits.Erase(i);
#endif
                    }
                    break;
                }
            }
        } else {
            return GM_EXCEPTION;
        }
    } else {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x800E35A4
// A non-zero parameter hands the player to a script; zero gives it back, to the charger or
// checkpoint it was at if there is one
int gmfCharge_SetScriptedState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(isScripted, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_Charge_Player* part = GetChargePlayer(object);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (isScripted != 0) {
        part->SetState(IThink_Charge_Player::STATE_SCRIPTED);
    } else if (GetObject(part->m_charger.m_object) != 0) {
        part->SetState(IThink_Charge_Player::STATE_CHARGING);
    } else if (GetObject(part->m_checkpointTarget.m_object) != 0) {
        part->SetState(IThink_Charge_Player::STATE_DISCHARGING);
    } else {
        part->SetState(IThink_Charge_Player::STATE_IDLE);
    }
    return GM_OK;
}

gmFunctionEntry s_charge_PlayerLib[] = {
    {"Charge_SetChargerObject", gmfCharge_SetChargerObject},
    {"Charge_ModifyCharge", gmfCharge_ModifyCharge},
    {"Charge_GetCharge", gmfCharge_GetCharge},
    {"Charge_StartDischarge", gmfCharge_StartDischarge},
    {"Charge_RemoveCheckpoint", gmfCharge_RemoveCheckpoint},
    {"Charge_SetScriptedState", gmfCharge_SetScriptedState},
};

// 0x800E3708
void BindChargePlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_charge_PlayerLib, ARRAY_SIZE(s_charge_PlayerLib));
}
