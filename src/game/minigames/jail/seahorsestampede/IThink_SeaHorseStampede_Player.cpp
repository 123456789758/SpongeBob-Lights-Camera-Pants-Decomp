// Seahorse Stampede: A player's think part (IThink_SeaHorseStampede_Player): steered by the pad or
// played by the computer, it carries, passes, tackles for and shoots the ball, and keeps away from
// the others. Also the scripts' SeaHorseStampePlayer_* functions.
// The file name is made up (the original's isn't known). The script functions' names are real; the
// other names are made up.

#include "game/minigames/jail/seahorsestampede/IThink_SeaHorseStampede_Player.h"
#include "game/rendering/MaterialManager.h"
#include "game/util/MatrixRotate.h"

#include <math.h>
#include <string.h>

#include "engine/system/GameLoop.h"
#include "engine/util/Construct.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/objects/parts/Module.h"
#include "engine/camera/FollowCameraMode.h"
#include "engine/world/World.h"
#include "engine/input/Input.h"
#include "engine/math/MatrixUtil.h"
#include "engine/memory/EngineHeap.h"
#include "engine/physics/CollisionWorld.h"
#include "game/rendering/Viewport.h"
#include "game/UnlockIds.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <new>

inline Vector3::Vector3() {}

// The buttons that pass (or tackle) and shoot
enum {
    BUTTON_PASS = 0x79,     // A
    BUTTON_SHOOT_A = 0x7A,  // X
    BUTTON_SHOOT_B = 0x7B   // B
};

static inline void SetRow(RwV3d* a_row, const Vector3& a_vector) {
    a_row->x = a_vector.x;
    a_row->y = a_vector.y;
    a_row->z = a_vector.z;
}

extern gmFunctionEntry s_seaHorseStampePlayerLib[10];

// 0x802A07D8
//! @bug: m_prevTarget isn't set: a computer player's first update blends whatever the memory held
//! into m_target
IThink_SeaHorseStampede_Player::IThink_SeaHorseStampede_Player() {
    m_driftSide = RandRange(0.0f, 1.0f) > 0.5f ? 1.0f : -1.0f;
    m_driftAngle = RandRange(0.0f, 6.2831855f);
    m_shootTimer = 0.0f;
    m_tackleTimer = 0.0f;
    m_state = STATE_NORMAL;
    m_speed = 0.0f;
    m_shootBufferTime = -1.0f;
    m_shotSide = 0.0f;
#if AVOID_UB || FIX_BUGS
    SetZero(&m_prevTarget);
#endif
}

// 0x802A0988
IThink_SeaHorseStampede_Player::~IThink_SeaHorseStampede_Player() {
}

// 0x802A0A0C
// Makes a player's think part from its object's data
IThink_SeaHorseStampede_Player*
CreateIThink_SeaHorseStampede_Player(GameObject* a_object, IThink_SeaHorseStampede_PlayerData* a_data) {
    IThink_SeaHorseStampede_Player* think =
        static_cast<IThink_SeaHorseStampede_Player*>(MemAlloc(sizeof(IThink_SeaHorseStampede_Player), 0));
    ConstructAt(think);
    think->SetOwner(a_object);
    think->SetUp(a_data, true);
    think->m_settings.m_ballName = a_data->m_ballName;
    think->m_settings.m_team = a_data->m_team;
    think->m_settings.m_radius = a_data->m_radius;
    think->m_settings.m_reach = a_data->m_reach;
    think->m_settings.m_catchCos = cos(0.017453292f * a_data->m_catchAngle);
    think->m_settings.m_carrySpeedFactor = a_data->m_carrySpeedFactor;
    think->m_settings.m_catchDelay = a_data->m_catchDelay;
    think->m_settings.m_passCos = cos(0.017453292f * a_data->m_passAngle);
    think->m_settings.m_tackleRange = a_data->m_tackleRange;
    think->m_settings.m_tackleCos = cos(0.017453292f * a_data->m_tackleAngle);
    think->m_settings.m_shootCos = cos(0.017453292f * a_data->m_shootAngle);
    think->m_laneWidth = a_data->m_laneWidth;
    think->m_minPassDistance = a_data->m_minPassDistance;
    think->m_shootDistance = a_data->m_shootDistance;
    if (a_object->m_move != 0 && static_cast<IMoveBiPed*>(a_object->m_move)->GetType() == 3) {
        IMoveBiPed* mover = static_cast<IMoveBiPed*>(a_object->m_move);
        mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
        think->m_turnSpeed = mover->GetTurnSpeed();
    }
    BindSeaHorseStampePlayerLib(g_scriptMachine);
    return think;
}

// 0x802A0B98
void IThink_SeaHorseStampede_Player::Release() {
    this->~IThink_SeaHorseStampede_Player();
    MemFree(this);
}

// 0x802A0BDC
bool IThink_SeaHorseStampede_Player::Activate() {
    IThinkPlayer::Activate();
    return true;
}

// 0x802A0C00
// Changes the state (State); the scripted state hands the mover to the scripts and back
void IThink_SeaHorseStampede_Player::SetState(int a_state) {
    if (a_state != m_state) {
        switch (m_state) {
        case STATE_SCRIPTED: {
            IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
            mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
            mover->SetTopSpeed(0.0f);
            mover->SetFlags(0);
            m_speed = mover->GetSpeed();
            break;
        }
        }
        switch (a_state) {
        case STATE_NORMAL:
            break;
        case STATE_SCRIPTED: {
            IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
            mover->SetScriptFlags(MOVE_OPT_UNSCALED);
            float speed = m_anims[ANIM_RUN].m_anim != 0 ? m_anims[ANIM_RUN].m_anim->m_motionSpeed : 0.0f;
            mover->SetTopSpeed(speed);
            mover->SetFlags(0);
            mover->SetGripMultiplier(1.0f);
            mover->SetSpeed(m_speed);
            break;
        }
        case STATE_SHOOT:
            m_shot.m_step = 0;
            break;
        }
        m_state = a_state;
    }
}

// 0x802A0D7C
void IThink_SeaHorseStampede_Player::Update(float a_dt) {
}

// 0x802A0D80
// The ball calls this every frame (Update does nothing)
void IThink_SeaHorseStampede_Player::Step(float a_dt) {
    switch (m_state) {
    case STATE_NORMAL:
        UpdateNormal(a_dt);
        break;
    default:
    case STATE_SCRIPTED:
        UpdateScripted(a_dt);
        break;
    case STATE_SHOOT:
        UpdateShot(a_dt);
        break;
    }
    UpdateEffects(a_dt);
}

static inline float GetPlaySpeed(const AnimController& a_controller) {
    return a_controller.m_playSpeed;
}

// 0x802A0E10
// Steers by the pad (the camera's axes) or as a computer player, and passes, tackles or shoots on the
// buttons; then moves with the ball. While the players go back after a goal, steers to the start
// position.
void IThink_SeaHorseStampede_Player::UpdateNormal(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* animate = object->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    // keeps animating while off screen
    animate->IThink::m_updateFlags &= ~UPDATE_IF_DRAWN;
    UpdateTopSpeed(&m_anims[ANIM_RUN]);
    SetZero(&m_target);
    m_targetSpeed = 0.0f;
    if (m_padIndex >= 0) {
        Viewport* view = ViewportAt(m_viewIndex);
        Camera* camera = view != 0 ? view->GetCamera() : 0;
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            float stickX = pad->GetAxis(0) / 127.0f;
            float stickY = pad->GetAxis(1) / 127.0f;
            if (camera != 0) {
                RwMatrixTag* ltm = RwFrameGetLTM(camera->m_frame);
                Vector3 forward(ltm->at);
                Vector3 right(ltm->right);
                Vector3 direction(0.0f, 0.0f, 0.0f);
                Vector3 flat;
                flat.x = forward.x;
                flat.y = 0.0f;
                flat.z = forward.z;
                NormalizeVector(&flat);
                flat *= -stickY;
                direction += flat;
                flat.x = right.x;
                flat.y = 0.0f;
                flat.z = right.z;
                NormalizeVector(&flat);
                flat *= -stickX;
                direction += flat;
                float playSpeed = GetPlaySpeed(m_animController);
                direction *= m_topSpeed;
                float speed = playSpeed * VectorLength(direction);
                if (speed < m_topSpeed / 10.0f) {
                    speed = 0.0f;
                }
                NormalizeVector(&direction);
                m_target = direction;
                m_targetSpeed = speed;
                if (pad->JustPressed(BUTTON_SHOOT_A) || pad->JustPressed(BUTTON_SHOOT_B)) {
                    m_shootBufferTime = 0.25f;
                    m_shotSide = stickY;
                } else if (pad->JustPressed(BUTTON_PASS)) {
                    if (!PassBall()) {
                        Tackle();
                    }
                }
            }
        }
        if (m_shootBufferTime > 0.0f) {
            m_shootBufferTime -= a_dt;
            GameObject* ball = GetBall();
            if (ball != 0 && ball->GetType() == GOT_SEA_HORSE_STAMPEDE_BALL &&
                static_cast<IThink_SeaHorseStampede_Ball*>(ball->m_think)->HasBall(object)) {
                m_shootBufferTime = -1.0f;
                SetState(STATE_SHOOT);
            }
        }
        m_animController.BeginUpdate(animate);
        UpdateMoveAnims(mover, animate);
        m_animController.EndUpdate();
    } else {
        UpdateComputer(a_dt);
        m_target *= 0.5f;
        m_target += m_prevTarget * 0.5f;
        m_prevTarget = m_target;
        m_animController.BeginUpdate(animate);
        UpdateMoveAnims(mover, animate);
        m_animController.EndUpdate();
    }
    GameObject* ball = GetBall();
    if (ball != 0 && ball->GetType() == GOT_SEA_HORSE_STAMPEDE_BALL) {
        IThink_SeaHorseStampede_Ball* ballThink = static_cast<IThink_SeaHorseStampede_Ball*>(ball->m_think);
        if (ballThink->m_teams.m_isGoalScored) {
            m_targetSpeed = 0.0f;
        }
        if (ballThink->m_teams.m_isResettingPlayers) {
            m_targetSpeed = m_topSpeed;
            CopyVector(&m_target, m_settings.m_startMatrix.m_matrix.pos);
            Vector3 position = object->m_frame->modelling.pos;
            Vector3 toStart = m_target - position;
            if (VectorLength(toStart) < 1.0f) {
                m_targetSpeed = 0.0f;
                m_speed *= 0.5f;
                CopyVector(&m_target, m_settings.m_startMatrix.m_matrix.at);
                if (m_padIndex < 0) {
                    m_target += position;
                }
                mover->SetTarget(&m_target);
                mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
            } else {
                AvoidPlayers();
                if (m_padIndex >= 0) {
                    m_target -= position;
                }
            }
        }
    }
    MoveWithBall(a_dt);
}

static inline void PassAndLetGo(IThink_SeaHorseStampede_Ball* a_ball, GameObject* a_player,
                                IThink_SeaHorseStampede_PlayerSettings& a_settings, float a_unused) {
    a_ball->Pass(a_player, a_settings.m_team, a_settings.m_passCos, a_unused);
    a_settings.StartCatchDelay();
}

// 0x802A19BC
// Passes the ball, if it has it
bool IThink_SeaHorseStampede_Player::PassBall() {
    GameObject* ball = GetBall();
    if (ball != 0 && ball->GetType() == GOT_SEA_HORSE_STAMPEDE_BALL) {
        GameObject* object;
        IThink_SeaHorseStampede_Ball* ballThink = static_cast<IThink_SeaHorseStampede_Ball*>(ball->m_think);
        object = GetPlayerObject();
        if (ballThink->HasBall(object)) {
            PassAndLetGo(ballThink, object, m_settings, 1.0f);
            return true;
        }
    }
    return false;
}

// 0x802A1A90
// Takes the ball from the player holding it if it's in range and in front, and knocks it to this
// player's reach
bool IThink_SeaHorseStampede_Player::Tackle() {
    if (m_settings.m_catchTimer <= 0.0f) {
        GameObject* ball = GetBall();
        if (ball != 0 && ball->GetType() == GOT_SEA_HORSE_STAMPEDE_BALL) {
            GameObject* object = GetPlayerObject();
            IThink_SeaHorseStampede_Ball* ballThink = static_cast<IThink_SeaHorseStampede_Ball*>(ball->m_think);
            Vector3 position = object->m_frame->modelling.pos;
            if (!ballThink->HasBall(object) && ballThink->IsHeld() &&
                ballThink->IsWithinReach(&position, m_settings.m_tackleRange)) {
                Vector3 ballPos = ball->m_frame->modelling.pos;
                Matrix matrix = object->m_frame->modelling;
                Vector3 offset = ballPos - position;
                float distance = VectorLength(offset);
                if (distance > 0.000001f) {
                    offset *= 1.0f / distance;
                    Vector3 facing = matrix.at;
                    NormalizeVector(&facing);
                    if (Dot(offset, facing) > m_settings.m_tackleCos) {
                        offset = facing * m_settings.m_reach;
                        offset += position;
                        offset -= ballPos;
                        offset.y = 0.0f;
                        GameObject* victim = 0;
                        for (int i = 0; i < ARRAY_SIZE(ballThink->m_teams.m_players); i++) {
                            GameObjectHandle handle = ballThink->m_teams.m_players[i];
                            GameObject* player = GetObject(handle);
                            if (player != object && ballThink->HasBall(player)) {
                                victim = player;
                                ballThink->SetHasBall(player, false);
                                IThink_SeaHorseStampede_Player* playerThink =
                                    static_cast<IThink_SeaHorseStampede_Player*>(player->m_think);
                                playerThink->StartCatchDelay();
                            }
                        }
                        ballThink->Push(&offset);
                        ballThink->SetHasBall(object, true);
                        if (victim != 0) {
                            ballThink->CallScriptObjects("OnTackle", object, victim);
                        }
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

// 0x802A1FF4
// Scripted: only the walk and run animations follow the mover
void IThink_SeaHorseStampede_Player::UpdateScripted(float a_dt) {
    IAnimate* animate = GetPlayerObject()->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
    m_animController.BeginUpdate(animate);
    UpdateMoveAnims(mover, animate);
    m_animController.EndUpdate();
}

// 0x802A205C
// Shooting: at once when facing the goal, else the player turns to it while the ball is flicked up in
// front of them, and shoots after m_shotWindUpTime. Stops if the ball is lost.
void IThink_SeaHorseStampede_Player::UpdateShot(float a_dt) {
    GameObject* object = GetPlayerObject();
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    IAnimate* animate = object->m_animate;
    Vector3 position = object->m_frame->modelling.pos;
    GameObject* ball = GetBall();
    IThink_SeaHorseStampede_Ball* ballThink = 0;
    if (ball != 0 && ball->GetType() == GOT_SEA_HORSE_STAMPEDE_BALL) {
        ballThink = static_cast<IThink_SeaHorseStampede_Ball*>(ball->m_think);
        if (m_shot.m_step == 0) {
            if (!ballThink->HasBall(object)) {
                ballThink = 0;
            } else if (ballThink->CountHolders() > 1) {
                ballThink = 0;
            }
        }
    }
    if (ballThink == 0) {
        SetZero(&m_target);
        if (m_padIndex < 0) {
            m_target = position;
        }
        m_targetSpeed = 0.0f;
        MoveWithBall(a_dt);
        SetState(STATE_NORMAL);
        return;
    }
    m_speed = 0.0f;
    StartCatchDelay();
    switch (m_shot.m_step) {
    case 0: {
        ballThink->m_motion.m_isSimulated = false;
        SetZero(&ballThink->m_motion.m_velocity);
        SetZero(&ballThink->m_motion.m_newVelocity);
        SetZero(&ballThink->m_motion.m_pushSum);
        m_shot.m_time = 0.0f;
        CopyVector(&m_shot.m_from, ball->m_frame->modelling.pos);
        Vector3 offset = m_shot.m_from - position;
        float distance = VectorLength(offset);
        ballThink->GetGoalPosition(m_settings.m_team, (RwV3d*)&offset);
        offset -= position;
        NormalizeVector(&offset);
        offset *= distance;
        offset += position;
        m_shot.m_to = offset;
        m_shot.m_to.y = m_shot.m_from.y;
        m_shot.m_height = m_shot.m_from.y;
        m_shot.m_verticalSpeed = 0.5f * (m_settings.m_liftGravity * -m_settings.m_shotWindUpTime);
        ballThink->GetGoalPosition(m_settings.m_team, (RwV3d*)&offset);
        offset -= position;
        NormalizeVector(&offset);
        Vector3 facing = object->m_frame->modelling.at;
        NormalizeVector(&facing);
        if (Dot(facing, offset) > m_settings.m_shootCos) {
            float aim;
            if (m_padIndex >= 0) {
                aim = m_shotSide;
            } else {
                float random = RandRange(0.0f, 1.0f) - RandRange(0.0f, 1.0f);
                if (random < -0.33f) {
                    aim = -1.0f;
                } else if (random > 0.33f) {
                    aim = 1.0f;
                } else {
                    aim = 0.0f;
                }
            }
            ballThink->SetHasBall(object, false);
            ballThink->m_motion.m_isSimulated = true;
            ballThink->Shoot(aim, object, m_settings.m_team);
            SetState(STATE_NORMAL);
            m_animController.BeginUpdate(animate);
            m_animController.FadeOutAll(0.01f);
            m_anims[ANIM_BUMP].m_weight = 1.0f;
            m_animController.EndUpdate();
            return;
        }
        m_shot.m_step = 1;
        break;
    }
    case 1: {
        Vector3 target;
        ballThink->GetGoalPosition(m_settings.m_team, (RwV3d*)&target);
        if (m_padIndex >= 0) {
            target -= position;
        }
        mover->SetTarget(&target);
        mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
        m_shot.m_time += a_dt;
        float progress = m_shot.m_time / m_settings.m_shotWindUpTime;
        if (progress > 1.0f) {
            float aim;
            if (m_padIndex >= 0) {
                aim = m_shotSide;
            } else {
                float random = RandRange(0.0f, 1.0f) - RandRange(0.0f, 1.0f);
                if (random < -0.33f) {
                    aim = -1.0f;
                } else if (random > 0.33f) {
                    aim = 1.0f;
                } else {
                    aim = 0.0f;
                }
            }
            ballThink->m_motion.m_isSimulated = true;
            ballThink->Shoot(aim, object, m_settings.m_team);
            SetState(STATE_NORMAL);
            m_animController.BeginUpdate(animate);
            m_animController.FadeOutAll(0.01f);
            m_anims[ANIM_BUMP].m_weight = 1.0f;
            m_animController.EndUpdate();
            return;
        }
        m_shot.m_verticalSpeed += m_settings.m_liftGravity * a_dt;
        m_shot.m_height += m_shot.m_verticalSpeed * a_dt;
        if (m_shot.m_height < m_shot.m_to.y) {
            m_shot.m_height = m_shot.m_to.y;
        }
        target = m_shot.m_from * (1.0f - progress) + m_shot.m_to * progress;
        target.y = m_shot.m_height;
        RenderMatrix matrix = GetRenderMatrix(ball);
        matrix.SetPosition(target);
        RwFrameTransform(ball->m_frame, &matrix.m_matrix, 0);
        m_animController.BeginUpdate(animate);
        m_anims[ANIM_IDLE].m_weight = 1.0f;
        m_animController.EndUpdate();
        break;
    }
    default:
        ballThink->m_motion.m_isSimulated = true;
        SetState(STATE_NORMAL);
        break;
    }
}

// 0x802A2DFC
// Names the animations
void IThink_SeaHorseStampede_Player::NameAnimations() {
    m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_IDLE].m_name = "Idle";
    m_anims[ANIM_WALK].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WALK].m_name = "Walk";
    m_anims[ANIM_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_RUN].m_name = "Run";
    m_anims[ANIM_TURN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_TURN].m_name = "Turn";
    m_anims[ANIM_BUMP].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_BUMP].m_name = "Bump";
    m_anims[ANIM_BUMP].m_blendOutTime = 0.5f;
    m_anims[ANIM_SCORE_GOAL_0].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_SCORE_GOAL_0].m_name = "ScoreGoal0";
    m_anims[ANIM_SCORE_GOAL_0].m_blendOutTime = 0.5f;
    m_anims[ANIM_SCORE_GOAL_1].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_SCORE_GOAL_1].m_name = "ScoreGoal1";
    m_anims[ANIM_SCORE_GOAL_1].m_blendOutTime = 0.5f;
    m_anims[ANIM_WIN].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_WIN].m_name = "Win";
    m_anims[ANIM_WIN].m_blendOutTime = 0.5f;
    m_anims[ANIM_DISSAPOINTED].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_DISSAPOINTED].m_name = "Dissapointed";
    m_anims[ANIM_DISSAPOINTED].m_blendOutTime = 0.5f;
}

// 0x802A2F48
// Limits the step towards m_target to two radii and, when another player would be within two radii of
// it, heads away from them instead
void IThink_SeaHorseStampede_Player::AvoidPlayers() {
    GameObject* object = GetPlayerObject();
    Vector3 position = object->m_frame->modelling.pos;
    Vector3 direction(m_target.x - position.x, m_target.y - position.y, m_target.z - position.z);
    if (VectorLength(direction) > 2.0f * m_settings.m_radius) {
        NormalizeVector(&direction);
        direction *= 2.0f * m_settings.m_radius;
    }
    Vector3 target = direction + position;
    GameObject* ball = GetBall();
    // from here on the sum of the ways off the others
    direction = Vector3(0.0f, 0.0f, 0.0f);
    if (ball != 0 && ball->GetType() == GOT_SEA_HORSE_STAMPEDE_BALL) {
        IThink_SeaHorseStampede_Ball* ballThink = static_cast<IThink_SeaHorseStampede_Ball*>(ball->m_think);
        for (int i = 0; i < ARRAY_SIZE(ballThink->m_teams.m_players); i++) {
            GameObjectHandle handle = ballThink->m_teams.m_players[i];
            GameObject* other = GetObject(handle);
            if (other != 0 && other != object) {
                Vector3 otherPosition = other->m_frame->modelling.pos;
                Vector3 offset(target.x - otherPosition.x, 0.0f, target.z - otherPosition.z);
                if (VectorLength(offset) < 2.0f * m_settings.m_radius) {
                    Vector3 apart = position - otherPosition;
                    float distance = VectorLength(apart);
                    if (distance > 0.000001f) {
                        Vector3 push = apart;
                        push *= 1.0f / distance;
                        direction += push;
                    }
                }
            }
        }
    }
    if (VectorLength(direction)) {
        NormalizeVector(&direction);
        m_target = position + direction;
    }
}

// 0x802A3748
// A computer player: goes for the ball when nobody has it, else plays with its teammate
void IThink_SeaHorseStampede_Player::UpdateComputer(float a_dt) {
    GameObject* object = GetPlayerObject();
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    mover->SetTurnSpeed(m_turnSpeed * GetCurveValue(CURVE_RIDE_SKILL, false, m_difficulty));
    m_driftAngle += a_dt;
    m_driftAngle = fmod(m_driftAngle, 6.2831855f);
    if ((float)cos(m_driftAngle) > 0.0f) {
        m_driftSide = 1.0f;
    } else {
        m_driftSide = -1.0f;
    }
    mover->SetScriptFlags(MOVE_OPT_UNSCALED);
    m_targetSpeed = 0.0f;
    if (GoForLooseBall()) {
        AvoidPlayers();
        return;
    }
    GameObject* ball = GetBall();
    if (ball != 0 && ball->GetType() == GOT_SEA_HORSE_STAMPEDE_BALL) {
        GameObject* teamMate =
            static_cast<IThink_SeaHorseStampede_Ball*>(ball->m_think)->GetTeamMate(object, m_settings.m_team);
        if (teamMate != 0) {
            IThink_SeaHorseStampede_Player* teamMateThink =
                static_cast<IThink_SeaHorseStampede_Player*>(teamMate->m_think);
            if (teamMateThink->m_padIndex >= 0) {
                UpdateTeamPlayWithPadPlayer(teamMate, teamMateThink, a_dt);
            } else {
                UpdateTeamPlay(teamMate, teamMateThink, a_dt);
            }
        }
    }
}

// 0x802A3978
// With the ball: heads for the goal or passes to a teammate nearer it; near the goal, takes a place
// beside it and shoots or passes. With the teammate holding it: waits beside the goal, or halfway
// between it and them. Else the one nearer the ball goes for it and tackles, and the other stays 2
// ahead of it towards the goal, or halfway to the goal when the ball is well up.
void IThink_SeaHorseStampede_Player::UpdateTeamPlay(GameObject* a_teamMate,
                                                    IThink_SeaHorseStampede_Player* a_teamMateThink, float a_dt) {
    GameObject* object = GetPlayerObject();
    Vector3 position = object->m_frame->modelling.pos;
    Vector3 teamMatePos = a_teamMate->m_frame->modelling.pos;
    GameObject* ball = GetBall();
    if (ball == 0) {
        return;
    }
    if (ball->GetType() != GOT_SEA_HORSE_STAMPEDE_BALL) {
        return;
    }
    IThink_SeaHorseStampede_Ball* ballThink = static_cast<IThink_SeaHorseStampede_Ball*>(ball->m_think);
    Vector3 goal;
    ballThink->GetGoalPosition(m_settings.m_team, (RwV3d*)&goal);
    float maxZ = ballThink->m_maxZ;
    float minZ = ballThink->m_minZ;
    bool isTeamBall = false;
    bool isMyBall = false;
    if (ballThink->HasBall(object)) {
        isTeamBall = true;
        isMyBall = true;
    }
    if (ballThink->HasBall(a_teamMate)) {
        isTeamBall = true;
    }
    if (isTeamBall) {
        if (isMyBall) {
            Vector3 offset = position - goal;
            if (fabsf(offset.x) > m_shootDistance) {
                m_shootTimer = RandRange(0.0f, 1.5f * GetCurveValue(CURVE_PASS_SKILL, false, m_difficulty));
                offset = goal - position;
                float distance = VectorLength(offset);
                offset = goal - teamMatePos;
                float teamMateDistance = VectorLength(offset);
                bool hasPassed = false;
                if (teamMateDistance < distance) {
                    offset = teamMatePos - position;
                    if ((VectorLength(offset) >
                         m_minPassDistance * GetCurveValue(CURVE_PASS_SKILL, false, m_difficulty) ||
                         teamMateDistance < m_shootDistance * GetCurveValue(CURVE_PASS_SKILL, false, m_difficulty)) &&
                        !ballThink->IsOpponentInWay(
                            m_laneWidth * GetCurveValue(CURVE_PASS_SKILL, false, m_difficulty), m_settings.m_team,
                            &position, &teamMatePos, 0)) {
                        m_targetSpeed = m_topSpeed;
                        m_target = teamMatePos;
                        NormalizeVector(&offset);
                        Vector3 facing = object->m_frame->modelling.at;
                        if (Dot(facing, offset) > 0.707f) {
                            hasPassed = true;
                            PassBall();
                        }
                    }
                }
                if (!hasPassed) {
                    m_targetSpeed = m_topSpeed;
                    Vector3 toGoal = goal - position;
                    NormalizeVector(&toGoal);
                    toGoal *= 0.75f * m_shootDistance * GetCurveValue(CURVE_PASS_SKILL, false, m_difficulty);
                    toGoal += position;
                    if (!ballThink->IsOpponentInWay(2.0f, m_settings.m_team, &position, &toGoal, 0)) {
                        m_target = goal;
                    } else {
                        m_target = position;
                        if (goal.x > position.x) {
                            m_target.x -= 1.0f;
                        } else {
                            m_target.x += 1.0f;
                        }
                        m_target.z += m_driftSide;
                        if (m_driftSide > 0.0f) {
                            if (position.z > 0.8f * maxZ) {
                                m_driftAngle = 1.8849556f;
                            }
                        } else if (position.z < 0.8f * minZ) {
                            m_driftAngle = 5.0265484f;
                        }
                        Vector3 ownGoal;
                        ballThink->GetGoalPosition(m_settings.m_team ^ 1, (RwV3d*)&ownGoal);
                        offset = ownGoal - position;
                        if (VectorLength(offset) < m_shootDistance) {
                            m_target.x = position.x;
                        }
                    }
                    AvoidPlayers();
                }
            } else {
                Vector3 place(goal.x, goal.y, goal.z);
                offset = position - goal;
                if (offset.x > 0.0f) {
                    place.x += 0.75f * m_shootDistance;
                } else {
                    place.x -= 0.75f * m_shootDistance;
                }
                float sideZ = 1.0f;
                sideZ *= m_driftSide;
                if (sideZ > 0.0f) {
                    place.z += 0.5f * maxZ;
                } else {
                    place.z += 0.5f * minZ;
                }
                offset = place - position;
                offset.y = 0.0f;
                m_targetSpeed = m_topSpeed;
                if (VectorLength(offset) > m_laneWidth * GetCurveValue(CURVE_PASS_SKILL, false, m_difficulty)) {
                    m_target = place;
                } else {
                    CopyVector(&m_target, object->m_frame->modelling.at);
                    m_target += position;
                }
                AvoidPlayers();
                bool hasActed = false;
                m_shootTimer += a_dt;
                if (m_shootTimer > 2.0f * GetCurveValue(CURVE_PASS_SKILL, false, m_difficulty)) {
                    Vector3 facing = object->m_frame->modelling.at;
                    offset = goal - position;
                    NormalizeVector(&offset);
                    if (Dot(facing, offset) > m_settings.m_shootCos) {
                        SetState(STATE_SHOOT);
                        hasActed = true;
                    } else {
                        offset = teamMatePos - position;
                        NormalizeVector(&offset);
                        if (Dot(facing, offset) > 0.707f) {
                            PassBall();
                            hasActed = true;
                        }
                    }
                }
                if (!hasActed) {
                    GameObject* goalie = ballThink->GetGoalie(m_settings.m_team ^ 1);
                    if (goalie != 0) {
                        Vector3 goaliePos = goalie->m_frame->modelling.pos;
                        offset = goal - goaliePos;
                        float goalieDistance = VectorLength(offset);
                        offset = goal - position;
                        if (VectorLength(offset) < goalieDistance) {
                            SetState(STATE_SHOOT);
                            return;
                        }
                        offset = goaliePos - position;
                        Vector3 toGoal = goal - position;
                        NormalizeVector(&toGoal);
                        Vector3 up(0.0f, 1.0f, 0.0f);
                        Vector3 right = Cross(toGoal, up);
                        if (fabsf(Dot(right, offset)) > 0.6f) {
                            CopyVector(&offset, object->m_frame->modelling.at);
                            if (Dot(offset, toGoal) > 0.707f) {
                                SetState(STATE_SHOOT);
                            }
                        }
                    }
                }
            }
        } else {
            m_shootTimer = 0.0f;
            Vector3 offset = teamMatePos - goal;
            if (fabsf(offset.x) > m_shootDistance) {
                float sideZ = 1.0f;
                Vector3 place;
                place.x = goal.x;
                place.y = goal.y;
                place.z = goal.z;
                place.x += offset.x / 2.0f;
                sideZ *= -1.0f * a_teamMateThink->m_driftSide;
                if (sideZ > 0.0f) {
                    place.z += 0.5f * maxZ;
                } else {
                    place.z += 0.5f * minZ;
                }
                offset = place - position;
                offset.y = 0.0f;
                m_targetSpeed = m_topSpeed;
                if (VectorLength(offset) > m_laneWidth * GetCurveValue(CURVE_PASS_SKILL, false, m_difficulty)) {
                    m_target = place;
                } else {
                    CopyVector(&m_target, object->m_frame->modelling.at);
                    m_target += position;
                }
                AvoidPlayers();
            } else {
                Vector3 place;
                place.x = goal.x;
                place.y = goal.y;
                place.z = goal.z;
                if (offset.x > 0.0f) {
                    place.x += 0.75f * m_shootDistance;
                } else {
                    place.x -= 0.75f * m_shootDistance;
                }
                float sideZ = 1.0f;
                sideZ *= -1.0f * a_teamMateThink->m_driftSide;
                if (sideZ > 0.0f) {
                    place.z += 0.5f * maxZ;
                } else {
                    place.z += 0.5f * minZ;
                }
                offset = place - position;
                offset.y = 0.0f;
                m_targetSpeed = m_topSpeed;
                if (VectorLength(offset) > m_laneWidth * GetCurveValue(CURVE_PASS_SKILL, false, m_difficulty)) {
                    m_target = place;
                } else {
                    CopyVector(&m_target, object->m_frame->modelling.at);
                    m_target += position;
                }
                AvoidPlayers();
            }
        }
    } else {
        m_targetSpeed = m_topSpeed;
        Vector3 ballPos = ball->m_frame->modelling.pos;
        Vector3 offset = teamMatePos - ballPos;
        offset.y = 0.0f;
        float teamMateDistance = VectorLength(offset);
        offset = position - ballPos;
        offset.y = 0.0f;
        float distance = VectorLength(offset);
        if (distance < teamMateDistance) {
            m_target = ballPos;
            if (distance > 0.000001f) {
                offset *= 1.0f / distance;
                offset *= 0.75f * m_settings.m_reach;
                m_target += offset;
            }
            m_tackleTimer += a_dt * GetCurveValue(CURVE_PASS_SKILL, false, m_difficulty);
            if (m_tackleTimer > 0.5f) {
                m_tackleTimer = 0.0f;
                Tackle();
            }
        } else {
            bool isBetween = false;
            if (goal.x > position.x) {
                if (ballPos.x < 2.0f + position.x) {
                    m_target = position;
                    m_target.x = 2.0f + ballPos.x;
                } else {
                    isBetween = true;
                }
            } else if (ballPos.x > position.x - 2.0f) {
                m_target = position;
                m_target.x = ballPos.x - 2.0f;
            } else {
                isBetween = true;
            }
            if (isBetween) {
                offset = ballPos + goal;
                offset *= 0.5f;
                m_target = offset;
            }
        }
        AvoidPlayers();
    }
}

// 0x802A4820
void IThink_SeaHorseStampede_Player::UpdateTeamPlayWithPadPlayer(GameObject* a_teamMate,
                                                                 IThink_SeaHorseStampede_Player* a_teamMateThink,
                                                                 float a_dt) {
    UpdateTeamPlay(a_teamMate, a_teamMateThink, a_dt);
}

// 0x802A4840
// Lets go of the ball, and can't catch it again for a while
void IThink_SeaHorseStampede_Player::DropBall() {
    GameObject* ball = GetBall();
    if (ball != 0 && ball->GetType() == GOT_SEA_HORSE_STAMPEDE_BALL) {
        static_cast<IThink_SeaHorseStampede_Ball*>(ball->m_think)->SetHasBall(GetPlayerObject(), false);
        StartCatchDelay();
    }
}

// 0x802A48DC
// Lets a one-shot animation finish, else plays idle, walk or run by the mover's speed
void IThink_SeaHorseStampede_Player::UpdateMoveAnims(IMoveBiPed* a_mover, IAnimate* a_animate) {
    if (m_anims[ANIM_DISSAPOINTED].m_lastWeight > 0.0f) {
        if (m_anims[ANIM_DISSAPOINTED].GetPhase() < 0.975) {
            m_anims[ANIM_DISSAPOINTED].m_weight = 1.0f;
            return;
        }
    } else if (m_anims[ANIM_SCORE_GOAL_0].m_lastWeight > 0.0f) {
        if (m_anims[ANIM_SCORE_GOAL_0].GetPhase() < 0.975) {
            m_anims[ANIM_SCORE_GOAL_0].m_weight = 1.0f;
            return;
        }
    } else if (m_anims[ANIM_SCORE_GOAL_1].m_lastWeight > 0.0f) {
        if (m_anims[ANIM_SCORE_GOAL_1].GetPhase() < 0.975) {
            m_anims[ANIM_SCORE_GOAL_1].m_weight = 1.0f;
            return;
        }
    } else if (m_anims[ANIM_WIN].m_lastWeight > 0.0f) {
        if (m_anims[ANIM_WIN].GetPhase() < 0.975) {
            m_anims[ANIM_WIN].m_weight = 1.0f;
            return;
        }
    } else if (m_anims[ANIM_BUMP].m_lastWeight > 0.0f) {
        if (m_anims[ANIM_BUMP].GetPhase() < 0.975) {
            m_anims[ANIM_BUMP].m_weight = 1.0f;
            return;
        }
    }
    float runSpeed = 1.0f;
    float walkSpeed = 0.1f;
    //! @bug: BeginUpdate has just set every m_weight to -1, so neither test is ever true (m_lastWeight
    //! was meant, and the second of the walk): the thresholds are never lowered for the animation
    //! already playing, and at speeds near them the two can swap every frame
#if FIX_BUGS
    if (m_anims[ANIM_RUN].m_lastWeight > 0.0f) {
        runSpeed -= 0.1f;
    } else if (m_anims[ANIM_WALK].m_lastWeight > 0.0f)
#else
    if (m_anims[ANIM_RUN].m_weight > 0.0f) {
        runSpeed -= 0.1f;
    } else if (m_anims[ANIM_RUN].m_weight > 0.0f)
#endif
    {
        walkSpeed -= 0.05f;
    }
    Vector3 velocity = *a_mover->GetActualVelocity();
    float speed = VectorLength(velocity);
    if (speed > runSpeed) {
        m_anims[ANIM_RUN].m_weight = 1.0f;
    } else if (speed > walkSpeed) {
        m_anims[ANIM_WALK].m_weight = 1.0f;
    } else {
        m_anims[ANIM_IDLE].m_weight = 1.0f;
    }
}

// The angle about the y axis, from z
static inline float GetHeading(const Vector3& a_direction) {
    return atan2(a_direction.x, a_direction.z);
}

static inline GameObject* GetObjectOf(IThinkPlayer* a_think) {
    return a_think->GetPlayerObject();
}

// 0x802A4BC8
// Moves the player (round the goalies and walls), and takes, carries, catches or bumps the ball
void IThink_SeaHorseStampede_Player::MoveWithBall(float a_dt) {
    if (m_anims[ANIM_BUMP].m_lastWeight > 0.0f) {
        if (m_anims[ANIM_BUMP].GetPhase() < 0.975) {
            m_speed = 0.0f;
            return;
        }
    }
    GameObject* object = GetObjectOf(this);
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    bool hasBall = false;
    Vector3 position = object->m_frame->modelling.pos;
    Vector3 start = position;
    start.y += 0.05f + m_settings.m_radius;
    GameObject* ball = GetBall();
    if (ball == 0) {
        return;
    }
    if (ball->GetType() != GOT_SEA_HORSE_STAMPEDE_BALL) {
        return;
    }
    IThink_SeaHorseStampede_Ball* ballThink = static_cast<IThink_SeaHorseStampede_Ball*>(ball->m_think);
    if (ballThink->IsWithinReach(&position, m_settings.m_radius) && ballThink->CanTouchBall(object)) {
        ballThink->KickAway(&position, m_speed);
    }
    float speed = m_targetSpeed;
    if (ballThink->IsPassTarget(object)) {
        speed = 0.0f;
        CopyVector(&m_target, ball->m_frame->modelling.pos);
        Vector3 offset = m_target - position;
        offset.y = 0.0f;
        float distance = VectorLength(offset);
        if (distance < 2.0f) {
            m_speed = 0.0f;
            if (distance > 0.000001f) {
                offset *= 1.0f / distance;
                Vector3 up(0.0f, 1.0f, 0.0f);
                Vector3 right = Cross(up, offset);
                RenderMatrix matrix = GetRenderMatrix(object);
                NormalizeVector(&right);
                SetRow(&matrix.m_matrix.right, right);
                NormalizeVector(&up);
                SetRow(&matrix.m_matrix.up, up);
                NormalizeVector(&offset);
                SetRow(&matrix.m_matrix.at, offset);
                matrix.m_matrix.flags &= ~MATRIX_IDENTITY;
                RwFrameTransform(object->m_frame, &matrix.m_matrix, 0);
            }
        } else {
            if (m_padIndex >= 0) {
                m_target -= position;
            }
            mover->SetTarget(&m_target);
            mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
            m_speed *= 0.75f;
        }
    }
    if (m_settings.m_catchTimer > 0.0f || ballThink->m_teams.m_isResettingPlayers) {
        ballThink->SetHasBall(object, false);
        m_settings.m_catchTimer -= a_dt;
        if (ballThink->CountHolders() != 0) {
            m_settings.m_catchTimer = -1.0f;
        }
    } else if ((ballThink->HasBall(object) || !ballThink->IsHeld()) &&
               ballThink->IsWithinReach(&position, m_settings.m_reach) && !ballThink->m_teams.m_isGoalScored) {
        Matrix matrix = object->m_frame->modelling;
        Vector3 ballPos = ball->m_frame->modelling.pos;
        Vector3 offset = ballPos - position;
        offset.y = 0.0f;
        float distance = VectorLength(offset);
        if (distance > 0.000001f) {
            offset *= 1.0f / distance;
            Vector3 facing = matrix.at;
            NormalizeVector(&facing);
            if (Dot(offset, facing) > m_settings.m_catchCos || ballThink->HasBall(object)) {
                if (ballThink->HasBall(object)) {
                    hasBall = true;
                    Vector3 direction = m_target;
                    if (m_padIndex < 0) {
                        direction -= position;
                        direction.y = 0.0f;
                    }
                    RenderMatrix turned = GetRenderMatrix(object);
                    turned.m_matrix.pos.x = 0.0f;
                    turned.m_matrix.pos.y = 0.0f;
                    turned.m_matrix.pos.z = 0.0f;
                    MatrixInvert(&turned.m_matrix);
                    LocalToWorld(&turned.m_matrix, &direction);
                    direction.y = 0.0f;
                    if (fabsf(direction.z) <= 0.000001f) {
                        direction.z = 0.000002f;
                    }
                    NormalizeVector(&direction);
                    float angle = GetHeading(direction);
                    float maxTurn = a_dt * (0.017453292f * mover->GetTurnSpeed());
                    float carryTurn = a_dt * (m_topSpeed / m_settings.m_reach);
                    if (carryTurn < maxTurn) {
                        maxTurn = carryTurn;
                    }
                    if (angle > maxTurn) {
                        angle = maxTurn;
                    } else if (angle < -maxTurn) {
                        angle = -maxTurn;
                    }
                    turned = GetRenderMatrix(object);
                    RotateAboutUp(&turned.m_matrix, angle);
                    Vector3 up(0.0f, 1.0f, 0.0f);
                    Vector3 newFacing = turned.m_matrix.at;
                    newFacing.y = 0.0f;
                    NormalizeVector(&newFacing);
                    Vector3 right = Cross(up, newFacing);
                    NormalizeVector(&right);
                    SetRow(&turned.m_matrix.right, right);
                    NormalizeVector(&up);
                    SetRow(&turned.m_matrix.up, up);
                    NormalizeVector(&newFacing);
                    SetRow(&turned.m_matrix.at, newFacing);
                    turned.m_matrix.flags &= ~MATRIX_IDENTITY;
                    RwFrameTransform(object->m_frame, &turned.m_matrix, 0);
                }
                offset = facing * m_settings.m_reach;
                offset += position;
                offset -= ballPos;
                offset.y = 0.0f;
                if (!ballThink->IsHeld()) {
                    SetZero(&ballThink->m_motion.m_velocity);
                    SetZero(&ballThink->m_motion.m_newVelocity);
                    SetZero(&ballThink->m_motion.m_pushSum);
                    if (m_padIndex < 0 && ballThink->IsPassTarget(object)) {
                        Vector3 current = object->m_frame->modelling.pos;
                        Vector3 goalPosition;
                        ballThink->GetGoalPosition(m_settings.m_team, (RwV3d*)&goalPosition);
                        Vector3 toGoal = goalPosition - current;
                        if (VectorLength(toGoal) < m_shootDistance) {
                            SetState(STATE_SHOOT);
                        }
                    }
                }
                if (!hasBall) {
                    Vector3 movement = object->m_frame->modelling.at;
                    movement *= m_speed * a_dt;
                    offset += movement;
                    ballThink->Push(&offset);
                }
                speed *= m_settings.m_carrySpeedFactor;
                ballThink->SetHasBall(object, true);
            } else {
                ballThink->SetHasBall(object, false);
            }
        } else {
            ballThink->SetHasBall(object, false);
        }
    } else {
        ballThink->SetHasBall(object, false);
    }
    if (speed > 0.000001f) {
        if (!hasBall) {
            mover->SetTarget(&m_target);
            mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
        }
        if (m_speed < speed) {
            m_speed += a_dt * mover->GetAcceleration();
        } else {
            m_speed -= a_dt * mover->GetDeceleration();
        }
    } else if (m_speed > 0.000001f) {
        m_speed -= a_dt * mover->GetDeceleration();
        if (m_speed < 0.000001f) {
            m_speed = 0.0f;
        }
    }
    Vector3 move = object->m_frame->modelling.at;
    NormalizeVector(&move);
    move *= m_speed * a_dt;
    move.y = 0.0f;
    Vector3 target = start + move;
    if (hasBall) {
        Vector3 armReach = object->m_frame->modelling.at;
        NormalizeVector(&armReach);
        armReach *= m_settings.m_reach;
        Vector3 ballPos = ball->m_frame->modelling.pos;
        target = ballPos - armReach;
        target.y = start.y;
        target += move;
    }
    Vector3 current = object->m_frame->modelling.pos;
    for (int i = 0; i < ARRAY_SIZE(ballThink->m_teams.m_goalies); i++) {
        GameObject* goalie = ballThink->GetGoalie(i);
        if (goalie != 0) {
            Vector3 offset = current - Vector3(goalie->m_frame->modelling.pos);
            offset.y = 0.0f;
            float distance = VectorLength(offset);
            if (distance > 0.000001f) {
                float minDistance = 0.25f + m_settings.m_radius;
                if (distance < minDistance) {
                    offset *= 1.0f / distance;
                    offset *= minDistance - distance;
                    target += offset;
                }
            }
        }
    }
    CollisionWorld* collision = object->m_world->m_collisionWorld;
    CollisionHit hit;
    if (collision != 0 && collision->CastSphere(m_settings.m_radius, &start, &target, &hit, GROUP_OBJECT | GROUP_PLAYER,
                                                (unsigned int)GetPlayerObject()->m_zones[0])) {
        hit.m_fraction *= 0.9f;
        target = target * hit.m_fraction + start * (1.0f - hit.m_fraction);
        target += hit.m_normal * 0.01f;
    }
    if (hasBall) {
        CopyVector(&move, object->m_frame->modelling.at);
        NormalizeVector(&move);
        move *= m_settings.m_reach;
        move += target;
        Vector3 push = move - Vector3(ball->m_frame->modelling.pos);
        ballThink->Push(&push);
    }
    target -= start;
    mover->MoveBy(&target, true);
}

// The think part of the object, or NULL if the script's object isn't a player of this minigame
inline IThink_SeaHorseStampede_Player* GetThisPlayerThink(gmThread* a_thread) {
    GameObject* object = GetThisObject(a_thread);
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_SEA_HORSE_STAMPEDE_PLAYER) {
        return 0;
    }
    return static_cast<IThink_SeaHorseStampede_Player*>(object->m_think);
}

// 0x802A5C00
// SeaHorseStampePlayer_SetScriptedState(on): hands the player to the scripts, or back
static int gmfSeaHorseStampePlayer_SetScriptedState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    IThink_SeaHorseStampede_Player* think = GetThisPlayerThink(a_thread);
    if (think == 0) {
        return GM_EXCEPTION;
    }
    if (on) {
        think->SetState(IThink_SeaHorseStampede_Player::STATE_SCRIPTED);
    } else {
        think->SetState(IThink_SeaHorseStampede_Player::STATE_NORMAL);
    }
    return GM_OK;
}

// 0x802A5E74
// SeaHorseStampePlayer_SetTeam(team)
static int gmfSeaHorseStampePlayer_SetTeam(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(team, 0);
    IThink_SeaHorseStampede_Player* think = GetThisPlayerThink(a_thread);
    if (think == 0) {
        return GM_EXCEPTION;
    }
    GameObject* ball = think->GetBall();
    if (ball != 0 && ball->GetType() == GOT_SEA_HORSE_STAMPEDE_BALL) {
        static_cast<IThink_SeaHorseStampede_Ball*>(ball->m_think)->SetTeam(think->GetPlayerObject(), team);
        think->m_settings.m_team = team;
    }
    return GM_OK;
}

// 0x802A5FB0
// SeaHorseStampePlayer_GetTeam()
static int gmfSeaHorseStampePlayer_GetTeam(gmThread* a_thread) {
    IThink_SeaHorseStampede_Player* think = GetThisPlayerThink(a_thread);
    if (think == 0) {
        return GM_EXCEPTION;
    }
    GameObject* ball = think->GetBall();
    if (ball != 0) {
        if (ball->GetType() == GOT_SEA_HORSE_STAMPEDE_BALL) {
            a_thread->PushInt(static_cast<IThink_SeaHorseStampede_Ball*>(ball->m_think)->GetTeam(
                              think->GetPlayerObject()));
        } else {
            a_thread->PushInt(-1);
        }
    } else {
        a_thread->PushInt(-1);
    }
    return GM_OK;
}

// 0x802A6154
// SeaHorseStampePlayer_SetTeamColours()
static int gmfSeaHorseStampePlayer_SetTeamColours(gmThread* a_thread) {
    IThink_SeaHorseStampede_Player* think = GetThisPlayerThink(a_thread);
    if (think == 0) {
        return GM_EXCEPTION;
    }
    float team = think->m_settings.m_team;
    IRender* model = think->GetPlayerObject()->m_render;
    SetUVAnimTime(model->GetClump(), "mx8_0045_seahorse_map128", team);
    model = think->GetPlayerObject()->m_render;
    SetUVAnimTime(model->GetClump(), "mx8_0045_seahorse_body", team);
    return GM_OK;
}

// 0x802A6268
// SeaHorseStampePlayer_SetStartPos([name]): the start position it goes back to after a goal: the
// named object's, or where it is now
static int gmfSeaHorseStampePlayer_SetStartPos(gmThread* a_thread) {
    IThink_SeaHorseStampede_Player* think = GetThisPlayerThink(a_thread);
    if (think == 0) {
        return GM_EXCEPTION;
    }
    GM_STRING_PARAM(name, 0, 0);
    if (name != 0) {
        GameObject* object = think->GetPlayerObject()->m_world->FindObject(name);
        if (object != 0) {
            think->m_settings.m_startMatrix = GetRenderMatrix(object);
        } else {
            return GM_EXCEPTION;
        }
    } else {
        think->m_settings.m_startMatrix = GetRenderMatrix(think->GetPlayerObject());
    }
    return GM_OK;
}

// 0x802A6474
// SeaHorseStampePlayer_RegisterWithBall()
static int gmfSeaHorseStampePlayer_RegisterWithBall(gmThread* a_thread) {
    IThink_SeaHorseStampede_Player* think = GetThisPlayerThink(a_thread);
    if (think == 0) {
        return GM_EXCEPTION;
    }
    GameObject* ball = think->GetPlayerObject()->m_world->FindObject(think->m_settings.m_ballName);
    if (ball != 0) {
        think->m_settings.m_ball = ball;
        if (ball->GetType() == GOT_SEA_HORSE_STAMPEDE_BALL) {
            static_cast<IThink_SeaHorseStampede_Ball*>(ball->m_think)->RegisterWithBall(think->GetPlayerObject(),
                                                                                        think->m_settings.m_team);
        }
    }
    return GM_OK;
}

// 0x802A6558
// SeaHorseStampePlayer_GetSpeed(); no script calls it
static int gmfSeaHorseStampePlayer_GetSpeed(gmThread* a_thread) {
    IThink_SeaHorseStampede_Player* think = GetThisPlayerThink(a_thread);
    if (think == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(think->m_speed);
    return GM_OK;
}

// 0x802A6624
// SeaHorseStampePlayer_GetTopSpeed(); no script calls it
static int gmfSeaHorseStampePlayer_GetTopSpeed(gmThread* a_thread) {
    IThink_SeaHorseStampede_Player* think = GetThisPlayerThink(a_thread);
    if (think == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(think->m_topSpeed);
    return GM_OK;
}

// 0x802A66F0
// SeaHorseStampePlayer_GetAnimPlaying(): 0 idle, 1 walking, 2 running, 3 bumping, 4 the others, -1
// none
static int gmfSeaHorseStampePlayer_GetAnimPlaying(gmThread* a_thread) {
    typedef IThink_SeaHorseStampede_Player Think;
    Think* think = GetThisPlayerThink(a_thread);
    if (think == 0) {
        return GM_EXCEPTION;
    }
    int anim = -1;
    if (think->m_anims[Think::ANIM_BUMP].m_lastWeight > 0.0f) {
        anim = 3;
    } else if (think->m_anims[Think::ANIM_RUN].m_lastWeight > 0.0f) {
        anim = 2;
    } else if (think->m_anims[Think::ANIM_WALK].m_lastWeight > 0.0f) {
        anim = 1;
    } else if (think->m_anims[Think::ANIM_IDLE].m_lastWeight > 0.0f) {
        anim = 0;
    } else if (think->m_anims[Think::ANIM_SCORE_GOAL_0].m_lastWeight > 0.0f ||
               think->m_anims[Think::ANIM_SCORE_GOAL_1].m_lastWeight > 0.0f ||
               think->m_anims[Think::ANIM_WIN].m_lastWeight > 0.0f ||
               think->m_anims[Think::ANIM_DISSAPOINTED].m_lastWeight > 0.0f) {
        anim = 4;
    }
    a_thread->PushInt(anim);
    return GM_OK;
}

// 0x802A6844
// SeaHorseStampePlayer_PlayVictoryAnim(name): plays ScoreGoal0, ScoreGoal1, Win or Dissapointed
static int gmfSeaHorseStampePlayer_PlayVictoryAnim(gmThread* a_thread) {
    IThink_SeaHorseStampede_Player* think = GetThisPlayerThink(a_thread);
    if (think == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(name, 0);
    AnimControllerEntry* anim = 0;
    for (int i = IThink_SeaHorseStampede_Player::ANIM_SCORE_GOAL_0; i < IThink_SeaHorseStampede_Player::ANIM_COUNT;
         i++) {
        if (strcmp(think->m_anims[i].m_name.m_chars, name) == 0) {
            anim = &think->m_anims[i];
        }
    }
    if (anim != 0) {
        IAnimate* animate = think->GetPlayerObject()->m_animate;
        if (animate != 0) {
            think->m_animController.BeginUpdate(animate);
            think->m_animController.FadeOutAll(0.01f);
            anim->m_weight = 1.0f;
            think->m_animController.EndUpdate();
        }
    } else {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x802A697C
// Registers the script functions
void BindSeaHorseStampePlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_seaHorseStampePlayerLib, ARRAY_SIZE(s_seaHorseStampePlayerLib));
}

gmFunctionEntry s_seaHorseStampePlayerLib[10] = {
    {"SeaHorseStampePlayer_SetScriptedState", gmfSeaHorseStampePlayer_SetScriptedState},
    {"SeaHorseStampePlayer_SetTeam", gmfSeaHorseStampePlayer_SetTeam},
    {"SeaHorseStampePlayer_GetTeam", gmfSeaHorseStampePlayer_GetTeam},
    {"SeaHorseStampePlayer_SetTeamColours", gmfSeaHorseStampePlayer_SetTeamColours},
    {"SeaHorseStampePlayer_SetStartPos", gmfSeaHorseStampePlayer_SetStartPos},
    {"SeaHorseStampePlayer_RegisterWithBall", gmfSeaHorseStampePlayer_RegisterWithBall},
    {"SeaHorseStampePlayer_GetSpeed", gmfSeaHorseStampePlayer_GetSpeed},
    {"SeaHorseStampePlayer_GetTopSpeed", gmfSeaHorseStampePlayer_GetTopSpeed},
    {"SeaHorseStampePlayer_GetAnimPlaying", gmfSeaHorseStampePlayer_GetAnimPlaying},
    {"SeaHorseStampePlayer_PlayVictoryAnim", gmfSeaHorseStampePlayer_PlayVictoryAnim},
};
