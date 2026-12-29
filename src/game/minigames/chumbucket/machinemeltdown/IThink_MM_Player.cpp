// Machine Meltdown: the think part of the player, who moves in front of the machines, steered by a
// pad or by itself, and fixes one by pressing a button, which plays a repair animation; and its script
// functions (MM_Player_*).
// The file name is made up (the original's isn't known). The names after gmf are real (scripts),
// the rest made up.
#include "game/minigames/chumbucket/machinemeltdown/IThink_MM_Player.h"
#include "game/rendering/Viewport.h"
#include "game/minigames/chumbucket/machinemeltdown/IThink_MM_Manager.h"
#include "game/UnlockIds.h"
#include "game/util/RenderMatrix.h"
#include "game/minigames/chumbucket/machinemeltdown/IThink_MM_Machine.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/system/GameLoop.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/math/MatrixUtil.h"
#include "engine/memory/EngineHeap.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/Module.h"
#include "engine/camera/Camera.h"
#include "engine/input/Gamepad.h"
#include "engine/physics/Transform.h"
#include "engine/world/World.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "engine/world/ObjectWorld.h"
#include <string.h>
#include <stdio.h>
#include <new>
#include <math.h>

extern "C" {
RwMatrixTag* RwFrameGetLTM(RwFrame* a_frame);
RwFrame* RwFrameTransform(RwFrame* a_frame, const RwMatrixTag* a_matrix, int a_combine);
int stricmp(const char* a_first, const char* a_second);
}

extern gmFunctionEntry s_MM_PlayerLib[5];

// The vector's default constructor, inline here (the target never calls it)
inline Vector3::Vector3() {}

static inline IThink_MM_Player* GetMMPlayer(GameObject* a_object) {
    if (a_object == 0) {
        return 0;
    }
    if (a_object->GetType() != GOT_MM_PLAYER) {
        return 0;
    }
    return static_cast<IThink_MM_Player*>(a_object->m_think);
}

static inline void CopyFacing(GameObject* a_object, Vector3& a_facing) {
    const RwV3d& at = a_object->m_frame->modelling.at;
    a_facing.x = at.x;
    a_facing.y = at.y;
    a_facing.z = at.z;
}

// 0x80120D98
IThink_MM_Player::~IThink_MM_Player() {
}

// 0x80120E1C
IThink_MM_Player* CreateIThink_MM_Player(GameObject* a_object, ObjectData* a_data) {
    IThink_MM_Player* player = (IThink_MM_Player*)MemAlloc(sizeof(IThink_MM_Player), 0);
    new (player) IThink_MM_Player;
    IThink_MM_PlayerData* data = reinterpret_cast<IThink_MM_PlayerData*>(a_data);
    player->SetOwner(a_object);
    player->SetUp(data, true);
    IMove* mover = a_object->m_move;
    if (mover != 0 && mover->GetType() == 3) {
        a_object->m_move->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
    }
    player->m_settings.m_managerName = data->m_managerName;
    player->m_settings.m_maxDistance = data->m_maxDistance;
    RwFrame* frame = a_object->m_frame;
    player->m_startPos.x = frame->modelling.pos.x;
    player->m_startPos.y = frame->modelling.pos.y;
    player->m_startPos.z = frame->modelling.pos.z;
    player->m_lastPos.x = player->m_startPos.x;
    player->m_lastPos.y = player->m_startPos.y;
    player->m_lastPos.z = player->m_startPos.z;
    BindMMPlayerLib(g_scriptMachine);
    return player;
}

// 0x80121038
void IThink_MM_Player::Release() {
    this->~IThink_MM_Player();
    MemFree(this);
}

// 0x8012107C
// Finds the manager and tells it about this player
bool IThink_MM_Player::Activate() {
    bool result = IThinkPlayer::Activate();
    World* world = GetPlayerObject()->m_world;
    GameObject* manager = world->FindObject(m_settings.m_managerName);
    if (manager != 0 && manager->GetType() == GOT_MM_MANAGER) {
        m_settings.m_manager = manager;
        static_cast<IThink_MM_Manager*>(manager->m_think)->AddPlayer(GetPlayerObject());
    }
    return result;
}

// 0x80121108
void IThink_MM_Player::Deactivate() {
    IThinkPlayer::Deactivate();
}

// 0x80121128
void IThink_MM_Player::NameAnimations() {
    m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_IDLE].m_name = "Idle";
    m_anims[ANIM_WALK].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WALK].m_name = "Walk";
    m_anims[ANIM_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_RUN].m_name = "Run";
    m_anims[ANIM_TURN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_TURN].m_name = "Turn";
    for (int i = ANIM_REPAIR1; i <= ANIM_COUNT - 1; i++) {
        char name[32];
        sprintf(name, "Repair%d", i - (ANIM_REPAIR1 - 1));
        m_anims[i].m_flags = ANIM_CYCLE;
        m_anims[i].m_name = name;
    }
}

// 0x80121220
void IThink_MM_Player::Update(float a_dt) {
    switch (m_state) {
    case STATE_WALKING:
    default:
        StepWalking(a_dt);
        break;
    case STATE_SCRIPTED:
        StepScripted();
        break;
    case STATE_REPAIRING:
        StepRepairing(a_dt);
        break;
    }
    float step = a_dt;
    Vector3 pos = PositionOf(GetPlayerObject());
    m_velocity = pos - m_lastPos;
    m_lastPos = pos;
    if (step < 0.000001f) {
        step = 0.001f;
    }
    m_velocity *= 1.0f / step;
    UpdateEffects(a_dt);
}

// a_unit becomes a_vector at length 1 (a zero one stays zero); returns a_vector's length
static inline float MakeUnit(Vector3& a_unit, const Vector3& a_vector) {
    a_unit = a_vector;
    float length = sqrtf(a_vector.LengthSquared());
    if (length == 0.0f) {
        a_unit.x = a_unit.y = a_unit.z = 0.0f;
    } else {
        a_unit *= 1.0f / length;
    }
    return length;
}

// The same, taking the vector by value
static inline float MakeUnitFrom(Vector3& a_unit, Vector3 a_vector) {
    return MakeUnit(a_unit, a_vector);
}

// a_direction becomes the unit vector from a_from to a_to; returns the distance
static inline float GetDirection(Vector3& a_direction, const Vector3& a_from, const Vector3& a_to) {
    a_direction = a_to;
    a_direction -= a_from;
    return Normalize(a_direction);
}

// 0x80121334
// A pad player walks along the camera's right only. Either kind is drawn back to the z it started at
// (or a unit to the side, to get past the other player), and a pad player can't walk off beyond
// m_maxDistance.
void IThink_MM_Player::StepWalking(float a_dt) {
    GameObject* self = GetPlayerObject();
    IAnimate* anim;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(self->m_move);
    anim = self->m_animate;
    UpdateTopSpeed(&m_anims[ANIM_RUN]);

    if (m_padIndex >= 0) {
        Viewport* view = ViewportAt(m_viewIndex);
        Camera* camera = view != 0 ? view->GetCamera() : 0;
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            float stickX = pad->GetAxis(0) / 127.0f;
            pad->GetAxis(1);  // not used
            if (camera != 0) {
                RwMatrixTag* ltm = RwFrameGetLTM(camera->m_frame);
                Vector3 cameraRight(ltm->right);
                Vector3 direction(0.0f, 0.0f, 0.0f);
                cameraRight.y = 0.0f;
                Vector3 move;
                MakeUnit(move, cameraRight);
                move *= -stickX;
                direction += move;
                direction *= m_topSpeed;
                float playSpeed = m_animController.m_playSpeed;
                float speed = playSpeed * sqrtf(direction.LengthSquared());
                float topSpeed = m_topSpeed * playSpeed;
                if (speed > topSpeed) {
                    speed = topSpeed;
                }
                if (speed < m_topSpeed / 10.0f) {
                    speed = 0.0f;
                }
                Normalize(direction);
                mover->SetTopSpeed(speed);
                if (speed > 0.000001f) {
                    mover->SetTarget(&direction);
                    mover->SetFlags(MOVE_STATE_TO_TARGET);
                    Vector3 start = m_startPos;
                    Vector3 pos = PositionOf(self);
                    GameObject* manager = GetObject(m_settings.m_manager);
                    if (manager->GetType() == GOT_MM_MANAGER) {
                        GameObject* other = static_cast<IThink_MM_Manager*>(manager->m_think)->GetTeammate(self);
                        if (other != 0) {
                            Vector3 otherPos = PositionOf(other);
                            if (fabsf(otherPos.x - pos.x) < 1.0f) {
                                Vector3 facing = FacingOf(self);
                                Vector3 toOther;
                                MakeUnitFrom(toOther, otherPos - pos);
                                if (Dot(toOther, facing) > 0.0f) {
                                    if (other->m_move->GetFlags() != 0) {
                                        if (facing.x > 0.0f) {
                                            start.z += 1.0f;
                                        } else {
                                            start.z -= 1.0f;
                                        }
                                    } else if (otherPos.z < m_startPos.z) {
                                        start.z += 1.0f;
                                    } else {
                                        start.z -= 1.0f;
                                    }
                                }
                            }
                        }
                    }
                    pos -= start;
                    pos.x = 0.0f;
                    pos.y = 0.0f;
                    pos *= -0.25f;
                    mover->MoveBy(&pos, true);
                } else {
                    mover->SetFlags(0);
                }
            }
        } else {
            mover->SetFlags(0);
        }
        if (mover->GetFlags() != 0) {
            GameObject* manager = GetObject(m_settings.m_manager);
            if (manager != 0 && manager->GetType() == GOT_MM_MANAGER) {
                GameObject* other = static_cast<IThink_MM_Manager*>(manager->m_think)->GetTeammate(self);
                if (other != 0) {
                    Vector3 pos = PositionOf(self);
                    Vector3 toOther;
                    float distance = GetDirection(toOther, pos, PositionOf(other));
                    float limit = m_settings.m_maxDistance;
                    if (static_cast<IThink_MM_Player*>(other->m_think)->m_padIndex < 0) {
                        limit += 1.0f;
                    }
                    if (distance > limit) {
                        Vector3 target(*mover->GetTarget());
                        if (Dot(target, toOther) < 0.0f) {
                            mover->SetFlags(0);
                        }
                    }
                }
            }
        }
        m_animController.BeginUpdate(anim);
        BlendWalkAnimations(mover, anim);
        m_animController.EndUpdate();
    } else {
        UpdateComputerPlayer(a_dt);
        m_animController.BeginUpdate(anim);
        BlendWalkAnimations(mover, anim);
        m_animController.EndUpdate();
        if (mover->GetFlags() != 0) {
            Vector3 start = m_startPos;
            Vector3 pos = PositionOf(self);
            GameObject* manager = GetObject(m_settings.m_manager);
            if (manager->GetType() == GOT_MM_MANAGER) {
                GameObject* other = static_cast<IThink_MM_Manager*>(manager->m_think)->GetTeammate(self);
                if (other != 0) {
                    Vector3 otherPos = PositionOf(other);
                    if (fabsf(otherPos.x - pos.x) < 1.0f) {
                        Vector3 facing = FacingOf(self);
                        Vector3 toOther;
                        MakeUnitFrom(toOther, otherPos - pos);
                        if (Dot(toOther, facing) > 0.0f) {
                            if (other->m_move->GetFlags() != 0) {
                                if (facing.x > 0.0f) {
                                    start.z += 1.0f;
                                } else {
                                    start.z -= 1.0f;
                                }
                            } else if (otherPos.z < m_startPos.z) {
                                start.z += 1.0f;
                            } else {
                                start.z -= 1.0f;
                            }
                        }
                    }
                }
            }
            pos -= start;
            pos.x = 0.0f;
            pos.y = 0.0f;
            pos *= -0.25f;
            mover->MoveBy(&pos, true);
        }
    }
    if (CheckRepairGesture(a_dt)) {
        SetState(STATE_REPAIRING);
    }
}

// 0x801221E0
// A script has the mover: only the animations
void IThink_MM_Player::StepScripted() {
    GameObject* self = GetPlayerObject();
    IAnimate* anim = self->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(self->m_move);
    m_animController.BeginUpdate(anim);
    BlendWalkAnimations(mover, anim);
    m_animController.EndUpdate();
}

// 0x80122248
// The computer player's delay is longer for the two leftover gestures
bool IThink_MM_Player::CheckRepairGesture(float a_dt) {
    if (m_padIndex >= 0) {
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            switch (m_repair.m_repairType) {
            case REPAIR_TYPE_BUTTON:
                if (pad->JustPressed(MM_ACTION_REPAIR_X) || pad->JustPressed(MM_ACTION_REPAIR_Y) ||
                    pad->JustPressed(MM_ACTION_REPAIR_A) || pad->JustPressed(MM_ACTION_REPAIR_B)) {
                    return true;
                }
                break;
            case REPAIR_TYPE_TWIRL: {
                float stickX = pad->GetAxis(2) / 127.0f;
                float stickY = pad->GetAxis(3) / 127.0f;
                float length = sqrtf(stickX * stickX + stickY * stickY);
                if (length > 0.5f) {
                    float inverse = 1.0f / length;
                    stickX *= inverse;
                    stickY *= inverse;
                    if (stickX * m_repair.m_nextX + stickY * m_repair.m_nextY > 0.707f) {
                        switch (m_repair.m_gestureStep) {
                        case 0:
                            m_repair.m_nextX = 1.0f;
                            m_repair.m_nextY = 0.0f;
                            m_repair.m_gestureStep++;
                            break;
                        case 1:
                            m_repair.m_nextX = 0.0f;
                            m_repair.m_nextY = -1.0f;
                            m_repair.m_gestureStep++;
                            break;
                        case 2:
                            m_repair.m_nextX = -1.0f;
                            m_repair.m_nextY = 0.0f;
                            m_repair.m_gestureStep++;
                            break;
                        default:
                            m_repair.m_nextX = 0.0f;
                            m_repair.m_nextY = 1.0f;
                            m_repair.m_gestureStep = 0;
                            return true;
                        }
                    }
                }
                break;
            }
            case REPAIR_TYPE_PUMP: {
                float flick = pad->GetAxis(3) / 127.0f;
                if (m_repair.m_gestureStep != 0) {
                    if (flick > 0.5f) {
                        m_repair.m_gestureStep = 0;
                        return true;
                    }
                } else if (flick < -0.5f) {
                    m_repair.m_gestureStep = 1;
                }
                break;
            }
            }
        }
    } else if (GetObject(m_goal.m_readyMachine) != 0) {
        m_goal.m_reactionTime += a_dt;
        float delay = 1.0f - GetCurveValue(CURVE_REPAIR_RATE, 0, m_difficulty);
        switch (m_repair.m_repairType) {
        case REPAIR_TYPE_BUTTON:
            break;
        case REPAIR_TYPE_TWIRL:
            delay *= 3.0f;
            break;
        case REPAIR_TYPE_PUMP:
            delay *= 2.0f;
            break;
        default:
            m_goal.m_reactionTime = 0.0f;
            break;
        }
        if (m_goal.m_reactionTime > delay) {
            m_goal.m_reactionTime = 0.0f;
            return true;
        }
    }
    return false;
}

// 0x80122758
// OnRepair(player, strength, name of the trigger)
void IThink_MM_Player::CallOnRepair(GameObject* a_self, GameObject* a_target, float a_strength) {
    if (a_target != 0) {
        IScript* targetScript = a_target->m_script;
        IScript* selfScript = a_self->m_script;
        if (targetScript != 0 && selfScript != 0) {
            if (gmCallScript::BeginObject("OnRepair", &targetScript->m_table, targetScript->GetUserObject(),
                                          true)) {
                gmCallScript::Thread()->m_user = (int)a_target;
                gmCallScript::AddParamUser(selfScript->GetUserObject());
                gmCallScript::AddParamFloat(a_strength);
                gmCallScript::AddParamString(m_repair.m_location);
                gmCallScript::End();
            }
        }
    }
}

// 0x80122A70
void IThink_MM_Player::CallRepairEvent(GameObject* a_self, const char* a_name) {
    IScript* script = a_self->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)a_self;
            gmCallScript::AddParamInt(m_repair.m_animIndex);
            gmCallScript::End();
        }
    }
}

// 0x80122CC4
// Faces the way the stand point does and is drawn to it, playing the repair animation until its
// time runs out. Pushing the stick cuts the time short, as does the machine being fully repaired.
void IThink_MM_Player::StepRepairing(float a_dt) {
    GameObject* self = GetPlayerObject();
    IAnimate* anim = self->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(self->m_move);
    GameObject* standPoint = LookUpHandle(m_repair.m_standPoint);
    if (standPoint == 0) {
        if (m_repair.m_step != REPAIR_NONE) {
            CallRepairEvent(self, "OnRepairEnd");
        }
        m_repair.m_step = REPAIR_NONE;
        SetState(STATE_WALKING);
        return;
    }
    mover->SetFlags(0);
    mover->StopPhysics();
    mover->SetSpeed(0.0f);

    // Keeps its own size and place
    RenderMatrix faced = GetRenderMatrix(standPoint);
    TransformRemoveScale(reinterpret_cast<Transform*>(&faced), 0);
    RenderMatrix mine = GetRenderMatrix(self);
    Vector3 pos = mine.m_matrix.pos;
    Vector3 pull = faced.m_matrix.pos;
    Vector3 scale;
    MatrixGetScale(&mine.m_matrix, &scale);
    faced.m_matrix.pos.x = pos.x;
    faced.m_matrix.pos.y = pos.y;
    faced.m_matrix.pos.z = pos.z;
    faced.m_matrix.right.x *= scale.x;
    faced.m_matrix.right.y *= scale.x;
    faced.m_matrix.right.z *= scale.x;
    faced.m_matrix.up.x *= scale.y;
    faced.m_matrix.up.y *= scale.y;
    faced.m_matrix.up.z *= scale.y;
    faced.m_matrix.at.x *= scale.z;
    faced.m_matrix.at.y *= scale.z;
    faced.m_matrix.at.z *= scale.z;
    faced.m_matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(self->m_frame, &faced.m_matrix, 0);
    // A quarter of the way to the stand point each frame
    pull -= pos;
    pull *= 0.25f;
    mover->MoveBy(&pull, false);

    if (m_padIndex >= 0) {
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0 && fabsf(pad->GetAxis(0) / 127.0f) > 0.000001f && m_repair.m_timeLeft > 0.2f) {
            m_repair.m_timeLeft = 0.2f;
        }
    }
    // The delay runs only just after a full repair
    GameObject* machine = GetObject(m_repair.m_target);
    if (machine != 0 && machine->GetType() == GOT_MM_MACHINE &&
        static_cast<IThink_MM_Machine*>(machine->m_think)->m_decayDelay >= 0.0f) {
        if (m_repair.m_step == REPAIR_STARTING) {
            SetState(STATE_WALKING);
            return;
        }
        if (m_repair.m_timeLeft > 0.05f) {
            m_repair.m_timeLeft = 0.05f;
        }
    }
    if (CheckRepairGesture(a_dt) || m_repair.m_step == REPAIR_STARTING) {
        float duration = m_repair.m_anim->m_anim != 0 ? m_repair.m_anim->m_anim->m_duration : 0.0f;
        m_repair.m_timeLeft = m_repair.m_animRepeatCount * duration;
        CallOnRepair(self, machine, GetCurveValue(CURVE_REPAIR_LEVEL, false, m_difficulty));
    } else {
        m_repair.m_timeLeft -= a_dt;
        if (m_repair.m_timeLeft < 0.0f) {
            m_repair.m_step = REPAIR_NONE;
        }
    }
    m_animController.BeginUpdate(anim);
    m_repair.m_anim->m_weight = 1.0f;
    m_animController.EndUpdate();
    switch (m_repair.m_step) {
    case REPAIR_STARTING:
        m_repair.m_step = REPAIR_PLAYING;
        CallRepairEvent(self, "OnRepairStart");
        break;
    case REPAIR_PLAYING: {
        float phase = m_repair.m_anim->m_blend != 0 ? m_repair.m_anim->m_blend->GetPhase() : 0.0f;
#if FIX_BUGS
        // With an early event, only the first half: in the second it waits for the next time round
        if (phase >= m_repair.m_animEventFactor && (m_repair.m_animEventFactor >= 0.5f || phase <= 0.5f))
#else
        if (phase >= m_repair.m_animEventFactor)
#endif
        {
            CallRepairEvent(self, "OnRepairAnimEvent");
            m_repair.m_step = REPAIR_EVENT_SENT;
        }
        break;
    }
    case REPAIR_EVENT_SENT:
        // Waits for the other half of the animation
        //! @bug: with an m_animEventFactor below 0.5 (0 for the generator's crank and starter and the
        //! two valves), REPAIR_PLAYING sends the event again at once: OnRepairAnimEvent comes every
        //! other frame through the second half of the animation, starting the repair sound over and over
        if (m_repair.m_animEventFactor < 0.5f) {
            float phase = m_repair.m_anim->m_blend != 0 ? m_repair.m_anim->m_blend->GetPhase() : 0.0f;
            if (phase > 0.5f) {
                m_repair.m_step = REPAIR_PLAYING;
            }
        } else {
            float phase = m_repair.m_anim->m_blend != 0 ? m_repair.m_anim->m_blend->GetPhase() : 0.0f;
            if (phase < 0.5f) {
                m_repair.m_step = REPAIR_PLAYING;
            }
        }
        break;
    default:
        m_animController.BeginUpdate(anim);
        m_animController.FadeOutAll(0.01f);
        m_anims[ANIM_IDLE].m_weight = 1.0f;
        m_animController.EndUpdate();
        SetState(STATE_WALKING);
        CallRepairEvent(self, "OnRepairEnd");
        break;
    }
    if (m_padIndex < 0) {
        UpdateComputerPlayer(a_dt);
    }
}

// 0x80123548
// Walks to the trigger of the worst machine, staying near the other player when it isn't the
// first. It's also run while repairing, to leave once the machine is good enough.
void IThink_MM_Player::UpdateComputerPlayer(float a_dt) {
    GameObject* other;
    GameObject* self = GetPlayerObject();
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(self->m_move);
    mover->SetTurnSpeed(720.0f);
    GameObject* manager = GetObject(m_settings.m_manager);
    mover->SetScriptFlags(MOVE_OPT_UNSCALED);
    GameObject* machine = GetObject(m_repair.m_target);
    mover->SetTopSpeed(m_topSpeed);
    GameObject* readyMachine = GetObject(m_goal.m_readyMachine);
    if (readyMachine != 0 && readyMachine->GetType() == GOT_MM_MACHINE) {
        IThink_MM_Machine* readyPart = static_cast<IThink_MM_Machine*>(readyMachine->m_think);
        GameObject* trigger = LookUpHandle(m_goal.m_trigger);
        if (trigger == GetObject(readyPart->m_trigger)) {
            if (readyPart->m_efficiency < GetCurveValue(CURVE_REPAIR_END, 0, m_difficulty)) {
                // Not repaired enough yet: stays, unless the other player has gone too far off
                mover->SetFlags(0);
                bool stay = true;
                if (manager != 0 && manager->GetType() == GOT_MM_MANAGER) {
                    IThink_MM_Manager* managerPart = static_cast<IThink_MM_Manager*>(manager->m_think);
                    GameObject* other = managerPart->GetTeammate(self);
                    if (other != 0) {
                        IThink_MM_Player* otherPart = static_cast<IThink_MM_Player*>(other->m_think);
                        Vector3 otherPos = PositionOf(other);
                        Vector3 offset = PositionOf(self);
                        offset -= otherPos;
                        float distance = sqrtf(offset.LengthSquared());
                        if (distance >= 0.25f + m_settings.m_maxDistance &&
                            (otherPart->m_padIndex >= 0 || !managerPart->IsLeader(self))) {
                            if (m_state == STATE_REPAIRING) {
                                m_animController.BeginUpdate(self->m_animate);
                                m_animController.FadeOutAll(0.01f);
                                m_anims[ANIM_IDLE].m_weight = 1.0f;
                                m_animController.EndUpdate();
                                CallRepairEvent(self, "OnRepairEnd");
                            }
                            stay = false;
                            SetState(STATE_WALKING);
                        }
                    }
                }
                if (stay) {
                    if (m_state != STATE_REPAIRING) {
                        stay = false;
                    }
                    if (stay) {
                        return;
                    }
                }
            } else {
                if (m_state == STATE_REPAIRING) {
                    m_animController.BeginUpdate(self->m_animate);
                    m_animController.FadeOutAll(0.01f);
                    m_anims[ANIM_IDLE].m_weight = 1.0f;
                    m_animController.EndUpdate();
                    CallRepairEvent(self, "OnRepairEnd");
                }
                SetState(STATE_WALKING);
            }
        }
    }

    m_goal.m_readyMachine = 0;
    m_goal.m_targetMachine = 0;
    if (manager == 0) {
        return;
    }
    if (manager->GetType() != GOT_MM_MANAGER) {
        return;
    }
    IThink_MM_Manager* managerPart = static_cast<IThink_MM_Manager*>(manager->m_think);
    float startLevel = GetCurveValue(CURVE_REPAIR_START, 0, m_difficulty);
    bool staysNear = false;
    other = managerPart->GetTeammate(self);
    if (other != 0) {
        IThink_MM_Player* otherPart = static_cast<IThink_MM_Player*>(other->m_think);
        managerPart->IsLeader(self);
        if (!managerPart->IsLeader(self) || otherPart->m_padIndex >= 0) {
            staysNear = true;
        }
    }
    GameObject* worst;
    if (staysNear) {
        worst = managerPart->FindWorstMachineNear(other, startLevel, -1.0f, m_settings.m_maxDistance - 0.05f);
    } else {
        worst = managerPart->FindWorstMachine(startLevel, -1.0f);
    }
    if (worst != 0 && other != 0) {
        IThink_MM_Player* otherPart = static_cast<IThink_MM_Player*>(other->m_think);
        bool givesWay = !managerPart->IsLeader(self);
        if (otherPart->m_padIndex < 0 && givesWay) {
            GameObject* otherWorst = LookUpHandle(otherPart->m_goal.m_targetMachine);
            if (otherWorst == worst && GetObject(otherPart->m_goal.m_readyMachine) != otherWorst &&
                GetObject(static_cast<IThink_MM_Machine*>(worst->m_think)->m_generator) == 0) {
                // Follows the other player, who is heading there
                Vector3 behind = PositionOf(other);
                Vector3 facing = FacingOf(other);
                facing *= -2.0f;
                behind += facing;
                if (fabsf(self->m_frame->modelling.pos.x - behind.x) > 0.25f) {
                    mover->SetTarget(&behind);
                    mover->SetFlags(MOVE_STATE_TO_TARGET);
                    return;
                }
                mover->SetFlags(0);
                return;
            }
        }
    }
    if (worst != 0) {
        if (machine != worst) {
            if (worst->GetType() == GOT_MM_MACHINE) {
                IThink_MM_Machine* worstPart = static_cast<IThink_MM_Machine*>(worst->m_think);
                GameObject* standTrigger = GetObject(worstPart->m_trigger);
                if (other != 0) {
                    IThink_MM_Player* otherPart = static_cast<IThink_MM_Player*>(other->m_think);
                    GameObject* otherTrigger = GetObject(otherPart->m_goal.m_trigger);
                    bool givesWay = !managerPart->IsLeader(self);
                    if (otherPart->m_padIndex >= 0 && GetObject(otherPart->m_repair.m_target) == worst) {
                        otherTrigger = other->m_world->FindObject(otherPart->m_repair.m_location);
                        givesWay = true;
                    }
                    // Taken: the second trigger, or else a worse machine
                    if (otherTrigger == standTrigger && givesWay) {
                        standTrigger = GetObject(worstPart->m_secondTrigger);
                        if (standTrigger == 0) {
                            worst = managerPart->FindWorstMachine(worstPart->m_efficiency, -1.0f);
                            if (worst != 0 && worst->GetType() == GOT_MM_MACHINE) {
                                standTrigger = GetObject(static_cast<IThink_MM_Machine*>(worst->m_think)->m_trigger);
                            }
                        }
                    }
                }
                m_goal.m_trigger = standTrigger;
                if (standTrigger == 0) {
                    mover->SetFlags(0);
                } else {
                    m_goal.m_targetMachine = worst;
                    Vector3 target = standTrigger->m_frame->modelling.pos;
                    mover->SetTarget(&target);
                    mover->SetFlags(MOVE_STATE_TO_TARGET);
                }
            }
        } else {
            // The player is in a trigger of that machine already
            m_goal.m_targetMachine = worst;
            Vector3 target = self->m_frame->modelling.pos;
            bool walks = false;
            GameObject* standTrigger = GetObject(m_goal.m_trigger);
            if (standTrigger != 0) {
                CopyPosition(standTrigger, target);
                walks = true;
                if (m_repair.m_repairType != REPAIR_TYPE_NONE) {
                    if (stricmp(m_repair.m_location, standTrigger->m_name.CStr()) == 0) {
                        walks = false;
                    } else {
                        GameObject* teammate = managerPart->GetTeammate(self);
                        if (teammate != 0) {
                            IThink_MM_Player* teammatePart = static_cast<IThink_MM_Player*>(teammate->m_think);
                            if (teammatePart->m_padIndex >= 0 &&
                                GetObject(teammatePart->m_repair.m_target) == worst &&
                                teammate->m_world->FindObject(teammatePart->m_repair.m_location) == standTrigger &&
                                worst->GetType() == GOT_MM_MACHINE) {
                                IThink_MM_Machine* worstPart = static_cast<IThink_MM_Machine*>(worst->m_think);
                                if (GetObject(worstPart->m_trigger) == standTrigger) {
                                    if (worstPart->m_efficiency <= 0.000001f) {
                                        m_goal.m_trigger = worstPart->m_secondTrigger;
                                    } else {
                                        walks = false;
                                    }
                                    if (GetObject(m_goal.m_trigger) == 0) {
                                        walks = false;
                                    }
                                }
                            }
                        }
                    }
                }
            }
            if (walks) {
                mover->SetTarget(&target);
                mover->SetFlags(MOVE_STATE_TO_TARGET);
            } else {
                m_goal.m_readyMachine = machine;
                mover->SetFlags(0);
                if (GetObject(m_goal.m_trigger) == 0) {
                    m_goal.m_readyMachine = 0;
                }
            }
            GameObject* teammate = managerPart->GetTeammate(self);
            if (teammate != 0) {
                IThink_MM_Player* teammatePart = static_cast<IThink_MM_Player*>(teammate->m_think);
                if (machine->GetType() == GOT_MM_MACHINE) {
                    IThink_MM_Machine* machinePart = static_cast<IThink_MM_Machine*>(machine->m_think);
                    // Gives up the second trigger once the first is free
                    if ((managerPart->IsLeader(self) || teammatePart->m_padIndex >= 0) &&
                        standTrigger == GetObject(machinePart->m_secondTrigger) &&
                        GetObject(teammatePart->m_repair.m_target) != machine) {
                        m_goal.m_trigger = machinePart->m_trigger;
                        m_goal.m_readyMachine = 0;
                    }
                }
            }
        }
    } else {
        m_goal.m_trigger = 0;
        mover->SetFlags(0);
    }

    // Stays within m_maxDistance of the other player, and a unit away from them
    GameObject* teammate = managerPart->GetTeammate(self);
    if (teammate != 0) {
        IThink_MM_Player* teammatePart = static_cast<IThink_MM_Player*>(teammate->m_think);
        bool isWalking = mover->GetFlags() != 0;
        Vector3 otherPos = PositionOf(teammate);
        Vector3 pos = PositionOf(self);
        pos -= otherPos;
        float distance = sqrtf(pos.LengthSquared());
        if (distance >= m_settings.m_maxDistance) {
            if (teammatePart->m_padIndex >= 0 || !managerPart->IsLeader(self)) {
                if (!isWalking) {
                    mover->SetTarget(&otherPos);
                    mover->SetFlags(MOVE_STATE_TO_TARGET);
                    return;
                }
                float targetX = mover->GetTarget()->x;
                pos += otherPos;
                // The target is further off still: goes to the other player instead
                if ((pos.x < otherPos.x && targetX < pos.x) || (pos.x > otherPos.x && targetX > pos.x)) {
                    bool isComingThisWay = false;
                    Vector3* velocity = static_cast<IMoveBiPed*>(teammate->m_move)->GetActualVelocity();
                    float speed = sqrtf(velocity->x * velocity->x + velocity->y * velocity->y
                                        + velocity->z * velocity->z);
                    if (teammatePart->m_state == STATE_WALKING) {
                        speed = fabsf(teammatePart->m_velocity.x);
                    }
                    if (speed > 0.000001f) {
                        pos -= otherPos;
                        Normalize(pos);
                        CopyFacing(teammate, otherPos);
                        if (Dot(otherPos, pos) < -0.5f) {
                            isComingThisWay = true;
                        }
                    }
                    CopyPosition(teammate, otherPos);
                    mover->SetTarget(&otherPos);
                    if (isComingThisWay) {
                        mover->SetFlags(MOVE_STATE_TO_TARGET);
                    } else {
                        mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
                    }
                }
            }
        } else if (distance < 1.0f && !isWalking && m_state != STATE_REPAIRING &&
                   (teammatePart->m_padIndex >= 0 || !managerPart->IsLeader(self))) {
            Vector3 stepAway = pos * (1.0f / distance);
            pos += otherPos;
            stepAway += pos;
            mover->SetTarget(&stepAway);
            mover->SetFlags(MOVE_STATE_TO_TARGET);
        }
    }
}

// 0x801248E4
// The turn animation while turning, else idle, walk or run by the speed (only the speed along x
// when walking about)
void IThink_MM_Player::BlendWalkAnimations(IMoveBiPed* a_mover, IAnimate* a_anim) {
    Vector3* velocity = a_mover->GetActualVelocity();
    float speed = sqrtf(velocity->x * velocity->x + velocity->y * velocity->y + velocity->z * velocity->z);
    if (m_state == STATE_WALKING) {
        speed = fabsf(m_velocity.x);
    }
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
    } else if (!m_animController.BlendBySpeed(speed, &m_anims[ANIM_WALK], &m_anims[ANIM_RUN]) &&
               m_animController.BlendBySpeed(speed, &m_anims[ANIM_RUN], 0)) {
        a_anim->SetMotionSpeed(speed, BONE_SET_RUN);
    }
}

// 0x80124B30
// A non-zero parameter hands the player to a script; zero gives it back
int gmfMM_Player_SetScriptedState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(isScripted, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_MM_Player* player = GetMMPlayer(object);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    if (isScripted != 0) {
        player->SetState(IThink_MM_Player::STATE_SCRIPTED);
    } else {
        player->SetState(IThink_MM_Player::STATE_WALKING);
    }
    return GM_OK;
}

// 0x80124D78
// (machine name, stand point name, animation 1 to 11, event factor, repair type, repeat count)
int gmfMM_Player_SetRepairTarget(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(6);
    GM_CHECK_STRING_PARAM(targetName, 0);
    GM_CHECK_STRING_PARAM(standPointName, 1);
    GM_CHECK_INT_PARAM(repairAnimIndex, 2);
    GM_CHECK_FLOAT_PARAM(animEventFactor, 3);
    GM_CHECK_INT_PARAM(repairType, 4);
    GM_CHECK_INT_PARAM(animRepeatCount, 5);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_MM_Player* player = GetMMPlayer(object);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    player->ClearRepair();
    if (targetName[0] != 0) {
        player->m_repair.m_target = player->GetPlayerObject()->m_world->FindObject(targetName);
        if (GetObject(player->m_repair.m_target) == 0) {
            player->ClearRepair();
            return GM_EXCEPTION;
        }
    } else {
        player->ClearRepair();
        return GM_EXCEPTION;
    }
    if (standPointName[0] != 0) {
        player->m_repair.m_standPoint = player->GetPlayerObject()->m_world->FindObject(standPointName);
        if (GetObject(player->m_repair.m_standPoint) == 0) {
            player->ClearRepair();
            return GM_EXCEPTION;
        }
    } else {
        player->ClearRepair();
        return GM_EXCEPTION;
    }
    int slot = repairAnimIndex + (IThink_MM_Player::ANIM_REPAIR1 - 1);
    if (slot < IThink_MM_Player::ANIM_REPAIR1 || slot > IThink_MM_Player::ANIM_COUNT - 1) {
        player->ClearRepair();
        return GM_EXCEPTION;
    }
    player->m_repair.m_animIndex = repairAnimIndex;
    player->m_repair.m_anim = &player->m_anims[slot];
    if (animEventFactor >= 0.0f && animEventFactor <= 1.0f) {
        player->m_repair.m_animEventFactor = animEventFactor;
    } else {
        player->ClearRepair();
        return GM_EXCEPTION;
    }
    if (repairType >= IThink_MM_Player::REPAIR_TYPE_BUTTON && repairType <= IThink_MM_Player::REPAIR_TYPE_PUMP) {
        player->m_repair.m_repairType = repairType;
    } else {
        player->ClearRepair();
        return GM_EXCEPTION;
    }
    if (animRepeatCount > 0) {
        player->m_repair.m_animRepeatCount = animRepeatCount;
    } else {
        player->ClearRepair();
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x80125330
int gmfMM_Player_ClearRepairTarget(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_MM_Player* player = GetMMPlayer(object);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    player->ClearRepair();
    return GM_OK;
}

// 0x80125408
// Remembers the name of the trigger the player is in
int gmfMM_Player_SetRepairLocation(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_MM_Player* player = GetMMPlayer(object);
    if (player == 0) {
        return GM_EXCEPTION;
    }
#if AVOID_UB
    // the script's name may not fit
    strncpy(player->m_repair.m_location, name, ARRAY_SIZE(player->m_repair.m_location) - 1);
    player->m_repair.m_location[ARRAY_SIZE(player->m_repair.m_location) - 1] = 0;
#else
    strcpy(player->m_repair.m_location, name);
#endif
    return GM_OK;
}

// 0x801254E0
int gmfMM_Player_GetManagerObject(gmThread* a_thread) {
    IThink_MM_Player* player = GetMMPlayer((GameObject*)a_thread->ThisUser_NoChecks());
    if (player == 0) {
        return GM_EXCEPTION;
    }
    GameObject* manager = GetObject(player->m_settings.m_manager);
    if (manager != 0) {
        IScript* script = manager->m_script;
        if (script != 0) {
            a_thread->PushUser(script->GetUserObject());
        }
    }
    return GM_OK;
}

// 0x80125604
void BindMMPlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_MM_PlayerLib, ARRAY_SIZE(s_MM_PlayerLib));
}

gmFunctionEntry s_MM_PlayerLib[] = {
    {"MM_Player_SetScriptedState", gmfMM_Player_SetScriptedState},
    {"MM_Player_SetRepairTarget", gmfMM_Player_SetRepairTarget},
    {"MM_Player_ClearRepairTarget", gmfMM_Player_ClearRepairTarget},
    {"MM_Player_SetRepairLocation", gmfMM_Player_SetRepairLocation},
    {"MM_Player_GetManagerObject", gmfMM_Player_GetManagerObject},
};
