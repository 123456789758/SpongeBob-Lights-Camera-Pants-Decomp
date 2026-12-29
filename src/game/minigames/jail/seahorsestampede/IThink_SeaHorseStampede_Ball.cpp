// Seahorse Stampede: The ball (IThink_SeaHorseStampede_Ball), the think part of the ball's object:
// it bounces and rolls the ball, lets the players dribble, pass and shoot it, runs the goalies,
// scores goals and calls the object's script functions. Also the scripts' SeaHorseStampede_*
// functions.
// The file name is made up (the original's isn't known). The script functions' names are real; the
// other names are made up.
#include "game/minigames/jail/seahorsestampede/IThink_SeaHorseStampede_Ball.h"
#include "game/minigames/jail/seahorsestampede/IThink_SeaHorseStampede_Player.h"
#include "game/util/RenderMatrix.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/physics/CollisionObject.h"
#include "engine/physics/CollisionWorld.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/World.h"
#include "engine/math/MatrixUtil.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include "gmCallScript.h"
#include "engine/math/VectorSet.h"
#include "game/system/ScriptParams.h"
#include "engine/math/MatrixHelpers.h"
#include <new>

// Vector maths on RenderWare's vectors
static inline Vector3 operator-(const RwV3d& a_left, const Vector3& a_right) {
    return Vector3(a_left.x - a_right.x, a_left.y - a_right.y, a_left.z - a_right.z);
}

inline Vector3::Vector3() {}

static inline void CopyToV3d(RwV3d* a_out, const Vector3& a_vector) {
    a_out->x = a_vector.x;
    a_out->y = a_vector.y;
    a_out->z = a_vector.z;
}

// A point from the matrix's space to the world's
static inline Vector3 ToWorld(const RwMatrixTag& a_mat, const Vector3& a_pt) {
    return Vector3(a_mat.pos.x + (a_pt.x * a_mat.right.x + a_pt.y * a_mat.up.x + a_pt.z * a_mat.at.x),
                   a_mat.pos.y + (a_pt.x * a_mat.right.y + a_pt.y * a_mat.up.y + a_pt.z * a_mat.at.y),
                   a_mat.pos.z + (a_pt.x * a_mat.right.z + a_pt.y * a_mat.up.z + a_pt.z * a_mat.at.z));
}

static inline void MakeRotationZ(RwMatrixTag* a_matrix, float a_angle) {
    SetIdentity(a_matrix);
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    a_matrix->right.x = cosine;
    a_matrix->right.y = sine;
    a_matrix->up.y = cosine;
    a_matrix->up.x = -sine;
}

static inline void MakeRotationX(RwMatrixTag* a_matrix, float a_angle) {
    SetIdentity(a_matrix);
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    a_matrix->up.y = cosine;
    a_matrix->up.z = sine;
    a_matrix->at.z = cosine;
    a_matrix->at.y = -sine;
}

// What the object's collision is stopped by
static inline void SetBlockMask(GameObject* a_object, int a_mask) {
    a_object->m_collide->m_object->m_blockMask = a_mask;
}

// 0x8029A7D0
IThink_SeaHorseStampede_Ball::~IThink_SeaHorseStampede_Ball() {
}

// 0x8029A838
// Makes the ball's think part from the object's data
IThink* CreateIThink_SeaHorseStampede_Ball(GameObject* a_object, IThink_SeaHorseStampede_BallData* a_data) {
    IThink_SeaHorseStampede_Ball* think =
        (IThink_SeaHorseStampede_Ball*)MemAlloc(sizeof(IThink_SeaHorseStampede_Ball), 0);
    new (think) IThink_SeaHorseStampede_Ball;
    think->SetOwner(a_object);
    think->m_maxZ = a_data->m_maxZ;
    think->m_minZ = a_data->m_minZ;
    think->m_radius = a_data->m_radius;
    think->m_gravity = a_data->m_gravity;
    think->m_bounce = a_data->m_bounce;
    think->m_bounceLoss = a_data->m_bounceLoss;
    think->m_friction = a_data->m_friction;
    think->m_teams.m_kickSpeed = a_data->m_kickSpeed;
    think->m_kickUpSpeed = a_data->m_kickUpSpeed;
    think->m_passSpeed = a_data->m_passSpeed;
    think->m_passUpSpeed = a_data->m_passUpSpeed;
    think->m_looseSpeed = a_data->m_looseSpeed;
    think->m_looseUpSpeed = a_data->m_looseUpSpeed;
    think->m_shotSpeed = a_data->m_shotSpeed;
    think->m_shotUpSpeed = a_data->m_shotUpSpeed;
    think->m_team0PostName0 = a_data->m_team0PostName0;
    think->m_team0PostName1 = a_data->m_team0PostName1;
    think->m_team1PostName0 = a_data->m_team1PostName0;
    think->m_team1PostName1 = a_data->m_team1PostName1;
    think->unk1D4 = a_data->unkC4;
    think->m_goalieName0 = a_data->m_goalieName0;
    think->m_goalTriggerName0 = a_data->m_goalTriggerName0;
    think->m_goalieName1 = a_data->m_goalieName1;
    think->m_goalTriggerName1 = a_data->m_goalTriggerName1;
    think->m_goalieWaitTime = a_data->m_goalieWaitTime;
    think->m_teams.m_startPosition = a_object->m_frame->modelling.pos;
    BindSeaHorseStampedeLib(g_scriptMachine);
    return think;
}

// 0x8029AAD8
void IThink_SeaHorseStampede_Ball::Release() {
    this->~IThink_SeaHorseStampede_Ball();
    MemFree(this);
}

// 0x8029AB1C
// Builds each goal's matrix from its two posts (x scaled to half the gap), and finds the goalies and
// the goal triggers
bool IThink_SeaHorseStampede_Ball::Activate() {
    GameObject* object;
    GameObject* otherPost;
    SetIdentity(&m_teams.m_goals[0]);
    object = IComponent::m_owner->m_world->FindObject(m_team0PostName0);
    otherPost = IComponent::m_owner->m_world->FindObject(m_team0PostName1);
    if (object != 0 && otherPost != 0) {
        m_teams.m_goals[0] = object->GetMatrix();
        Vector3 post0 = object->m_frame->modelling.pos;
        Vector3 post1 = otherPost->m_frame->modelling.pos;
        Vector3 middle = post0 + post1;
        middle *= 0.5f;
        CopyToV3d(&m_teams.m_goals[0].pos, middle);
        post0 -= middle;
        float halfWidth = sqrtf(post0.LengthSquared());
        ScaleAxes(m_teams.m_goals[0], Vector3(halfWidth, 1.0f, 1.0f));
    }
    SetIdentity(&m_teams.m_goals[1]);
    object = IComponent::m_owner->m_world->FindObject(m_team1PostName0);
    otherPost = IComponent::m_owner->m_world->FindObject(m_team1PostName1);
    if (object != 0 && otherPost != 0) {
        m_teams.m_goals[1] = object->GetMatrix();
        Vector3 post0 = object->m_frame->modelling.pos;
        Vector3 post1 = otherPost->m_frame->modelling.pos;
        Vector3 middle = post0 + post1;
        middle *= 0.5f;
        CopyToV3d(&m_teams.m_goals[1].pos, middle);
        post0 -= middle;
        float halfWidth = sqrtf(post0.LengthSquared());
        ScaleAxes(m_teams.m_goals[1], Vector3(halfWidth, 1.0f, 1.0f));
    }
    object = IComponent::m_owner->m_world->FindObject(m_goalieName0);
    m_teams.m_goalies[0] = object;
    if (object != 0) {
        m_teams.m_goalieSpeeds[0] = static_cast<IMoveBiPed*>(object->m_move)->GetTopSpeed();
    }
    object = IComponent::m_owner->m_world->FindObject(m_goalieName1);
    m_teams.m_goalies[1] = object;
    if (object != 0) {
        m_teams.m_goalieSpeeds[1] = static_cast<IMoveBiPed*>(object->m_move)->GetTopSpeed();
    }
    SetIdentity(&m_teams.m_goalAreas[0]);
    object = IComponent::m_owner->m_world->FindObject(m_goalTriggerName0);
    if (object != 0) {
        m_teams.m_goalAreas[0] = object->GetMatrix();
        MatrixInvert(&m_teams.m_goalAreas[0]);
    }
    SetIdentity(&m_teams.m_goalAreas[1]);
    object = IComponent::m_owner->m_world->FindObject(m_goalTriggerName1);
    if (object != 0) {
        m_teams.m_goalAreas[1] = object->GetMatrix();
        MatrixInvert(&m_teams.m_goalAreas[1]);
    }
    return true;
}

// 0x8029B308
// Also steps the players
void IThink_SeaHorseStampede_Ball::Update(float a_dt) {
    for (int i = 0; i < m_teams.m_playerCount; i++) {
        if (m_teams.m_noTouchTimes[i] > 0.0f) {
            m_teams.m_noTouchTimes[i] -= a_dt;
        }
        GameObject* player = GetObject(m_teams.m_players[i]);
        if (player != 0) {
            static_cast<IThink_SeaHorseStampede_Player*>(player->m_think)->Step(a_dt);
        }
    }
    MoveBall(a_dt);
    if (!m_teams.m_isGoalScored) {
        CheckGoals(a_dt);
    }
    UpdateGoalies(a_dt);
}

// 0x8029B41C
void IThink_SeaHorseStampede_Ball::RegisterWithBall(GameObject* a_player, int a_team) {
    if (m_teams.m_playerCount < ARRAY_SIZE(m_teams.m_players)) {
        m_teams.m_players[m_teams.m_playerCount] = a_player;
        m_teams.m_playerTeams[m_teams.m_playerCount] = a_team;
        m_teams.m_hasBall[m_teams.m_playerCount] = false;
        m_teams.m_playerCount++;
    }
}

// 0x8029B498
GameObject* IThink_SeaHorseStampede_Ball::GetTeamMate(GameObject* a_player, int a_team) {
    for (int i = 0; i < m_teams.m_playerCount; i++) {
        if (m_teams.m_playerTeams[i] == a_team) {
            GameObject* mate = GetObject(m_teams.m_players[i]);
            if (mate != a_player) {
                return mate;
            }
        }
    }
    return 0;
}

// 0x8029B504
// Moves the ball: towards the player a pass is going to, falling, bouncing off walls and the ground,
// rolling, then by this frame's pushes. Goalies block it while active; players don't while they can't
// touch it.
void IThink_SeaHorseStampede_Ball::MoveBall(float a_dt) {
    int i;
    if (m_motion.m_isSimulated) {
        m_motion.m_velocity.y += m_gravity * a_dt;
        GameObject* ballObject = IComponent::m_owner;
        Matrix matrix = ballObject->GetMatrix();
        GameObject* receiver = GetObject(m_motion.m_passTarget);
        if (receiver != 0) {
            Vector3 from = matrix.pos;
            Vector3 groundVelocity(m_motion.m_velocity.x, 0.0f, m_motion.m_velocity.z);
            float speed = Length(groundVelocity);
            if (speed < 0.1f) {
                m_motion.m_passTarget = 0;
            } else {
                Vector3 toReceiver = receiver->m_frame->modelling.pos;
                toReceiver -= from;
                float distance = Length(toReceiver);
                if (distance > 1e-6f) {
                    toReceiver *= 1.0f / distance;
                    toReceiver *= speed;
                    m_motion.m_velocity.x = toReceiver.x;
                    m_motion.m_velocity.z = toReceiver.z;
                } else {
                    m_motion.m_passTarget = 0;
                }
            }
        }
        Vector3 step = m_motion.m_velocity * a_dt;
        Vector3 newPos(matrix.pos.x + step.x, matrix.pos.y + step.y, matrix.pos.z + step.z);
        Vector3 pos = matrix.pos;
        CollisionWorld* collision = ballObject->m_world->m_collisionWorld;
        if (m_teams.m_isGoalieActive[0]) {
            GameObject* goalie = GetObject(m_teams.m_goalies[0]);
            if (goalie != 0) {
                SetBlockMask(goalie, GROUP_PLAYER);
            }
        }
        if (m_teams.m_isGoalieActive[1]) {
            GameObject* goalie = GetObject(m_teams.m_goalies[1]);
            if (goalie != 0) {
                SetBlockMask(goalie, GROUP_PLAYER);
            }
        }
        for (i = 0; i < m_teams.m_playerCount; i++) {
            if (m_teams.m_noTouchTimes[i] > 0.0f) {
                GameObject* player = GetObject(m_teams.m_players[i]);
                if (player != 0) {
                    SetBlockMask(player, 0);
                }
            }
        }
        CollisionHit hit;
        if (collision != 0) {
            Vector3 from = pos;
            Vector3 to = newPos;
            from.y += 0.05f;
            //! @bug: adds from's height (already raised) where the same 0.05f lift was meant: every
            //! frame the sweep for walls ends too high, by the ball's y
#if FIX_BUGS
            to.y += 0.05f;
#else
            to.y += from.y;
#endif
            if (collision->CastSphere(m_radius, &from, &to, &hit, GROUP_PLAYER,
                                      (unsigned int)IComponent::m_owner->m_zones[0])) {
                if (CountHolders() < 1) {
                    CallScriptFloat("OnWallBounce", Length(m_motion.m_velocity));
                }
                m_motion.m_passTarget = 0;
                m_motion.m_isShot = false;
                float speed = Length(m_motion.m_velocity);
                float bounceSpeed = speed;
                if (speed < 0.01f) {
                    bounceSpeed = 0.01f;
                }
                m_motion.m_velocity *= 1.0f / bounceSpeed;
                bounceSpeed -= m_bounceLoss;
                if (bounceSpeed < 0.0f) {
                    bounceSpeed = 0.0f;
                }
                bounceSpeed *= m_bounce;
                if (m_teams.m_isGoalScored) {
                    bounceSpeed *= 0.125f;
                }
                float intoWall = Dot(m_motion.m_velocity, hit.m_normal);
                float twice = 2.0f * intoWall;
                Vector3 reflection = hit.m_normal;
                reflection *= twice;
                m_motion.m_velocity -= reflection;
                m_motion.m_velocity *= bounceSpeed;
                m_motion.m_velocity += hit.m_normal * 0.05f;
                newPos = pos + hit.m_normal * 0.01f;
            }
            from = pos;
            to = pos;
            to.y = newPos.y;
            if (collision->CastSphere(m_radius, &from, &to, &hit, GROUP_PLAYER,
                                      (unsigned int)IComponent::m_owner->m_zones[0])) {
                if (m_motion.m_velocity.y < 0.1f * m_gravity) {
                    CallScriptFloat("OnGroundBounce", fabsf(m_motion.m_velocity.y));
                }
                hit.m_fraction *= 0.9f;
                newPos.y = pos.y * (1.0f - hit.m_fraction) + newPos.y * hit.m_fraction;
                m_motion.m_velocity.y = fabsf(m_motion.m_velocity.y);
                m_motion.m_velocity.y -= m_bounceLoss;
                if (m_motion.m_velocity.y < 0.0f) {
                    m_motion.m_velocity.y = 0.0f;
                }
                m_motion.m_velocity.y *= m_bounce;
                Vector3 groundVelocity(m_motion.m_velocity);
                groundVelocity.y = 0.0f;
                float speed = Length(groundVelocity);
                if (speed > 1e-6f) {
                    Vector3 friction = groundVelocity * -1.0f;
                    friction *= 1.0f / speed;
                    friction *= m_friction * a_dt;
                    if (Length(friction) > speed) {
                        groundVelocity.z = groundVelocity.x = 0.0f;
                    } else {
                        groundVelocity += friction;
                    }
                    m_motion.m_velocity.x = groundVelocity.x;
                    m_motion.m_velocity.z = groundVelocity.z;
                }
            }
        }
        RenderMatrix spin;
        float spinZ = m_motion.m_velocity.x / (2.0f * m_radius);
        MakeRotationZ(&spin.m_matrix, -spinZ * a_dt);
        MatrixAppend(&matrix, &spin.m_matrix);
        float spinX = m_motion.m_velocity.z / (2.0f * m_radius);
        MakeRotationX(&spin.m_matrix, spinX * a_dt);
        MatrixAppend(&matrix, &spin.m_matrix);
        CopyToV3d(&matrix.pos, newPos);
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(ballObject->m_frame, &matrix, 0);
        if (Length(m_motion.m_newVelocity) > 1e-6f) {
            m_motion.m_velocity = m_motion.m_newVelocity;
        }
        m_motion.m_pushSum.y = 0.0f;
        for (int k = 0; k < 2; k++) {
            GameObject* goalie = GetObject(m_teams.m_goalies[k]);
            if (goalie != 0) {
                SetBlockMask(goalie, 0);
            }
        }
        if (Length(m_motion.m_pushSum) > 1e-6f) {
            for (i = 0; i < m_teams.m_playerCount; i++) {
                GameObject* player = GetObject(m_teams.m_players[i]);
                if (player != 0) {
                    SetBlockMask(player, 0);
                }
            }
            if (collision != 0) {
                Vector3 push = m_motion.m_pushSum * (1.0f / m_motion.m_pushCount);
                pos = newPos;
                SetVector(newPos, pos.x + push.x, pos.y + push.y, pos.z + push.z);
                Vector3 from = pos;
                Vector3 to = newPos;
                from.y += 0.05f;
                to.y += 0.05f;
                if (collision->CastSphere(m_radius, &from, &to, &hit, GROUP_PLAYER,
                                          (unsigned int)IComponent::m_owner->m_zones[0])) {
                    hit.m_fraction *= 0.9f;
                    newPos = newPos * hit.m_fraction + pos * (1.0f - hit.m_fraction);
                }
                float rollZ = (pos.x - newPos.x) / (2.0f * m_radius);
                MakeRotationZ(&spin.m_matrix, rollZ);
                MatrixAppend(&matrix, &spin.m_matrix);
                float rollX = (pos.z - newPos.z) / (2.0f * m_radius);
                MakeRotationX(&spin.m_matrix, -rollX);
                MatrixAppend(&matrix, &spin.m_matrix);
                CopyToV3d(&matrix.pos, newPos);
                matrix.flags &= ~MATRIX_IDENTITY;
                RwFrameTransform(ballObject->m_frame, &matrix, 0);
            }
            for (i = 0; i < m_teams.m_playerCount; i++) {
                GameObject* player = GetObject(m_teams.m_players[i]);
                if (player != 0) {
                    SetBlockMask(player, GROUP_PLAYER);
                }
            }
        }
        for (i = 0; i < m_teams.m_playerCount; i++) {
            if (m_teams.m_noTouchTimes[i] > 0.0f) {
                GameObject* player = GetObject(m_teams.m_players[i]);
                if (player != 0) {
                    SetBlockMask(player, GROUP_PLAYER);
                }
            }
        }
    }
    m_motion.m_newVelocity = Vector3(0.0f, 0.0f, 0.0f);
    m_motion.m_pushSum = Vector3(0.0f, 0.0f, 0.0f);
    m_motion.m_pushCount = 0.0f;
    m_motion.m_isJustKicked = false;
}

// 0x8029C910
// A goal is scored when the ball crosses a goal's line; goal k is team k's to score in
void IThink_SeaHorseStampede_Ball::CheckGoals(float a_dt) {
    for (int k = 0; k < 2; k++) {
        RenderMatrix goalMatrix = ToRenderMatrix(m_teams.m_goals[k]);
        Vector3 ballPosition = IComponent::m_owner->m_frame->modelling.pos;
        MatrixInvert(&goalMatrix.m_matrix);
        if (ballPosition.x * goalMatrix.m_matrix.right.z + ballPosition.y * goalMatrix.m_matrix.up.z +
            ballPosition.z * goalMatrix.m_matrix.at.z + goalMatrix.m_matrix.pos.z <
            0.0f) {
            m_teams.m_isGoalScored = true;
            // m_willBeScored is never set true, so this is only called as the ball goes in
            if (!m_motion.m_willBeScored) {
                if (k != m_motion.m_lastTeam) {
                    m_motion.m_lastTeam ^= 1;
                }
                CallScriptInt("OnGoalWillBeScored", m_motion.m_lastTeam);
            }
            //! @bug: m_lastPlayer is 0 if no player has held, passed or shot this ball (a new one
            //! only bumped into the goal), and CallScriptObjectInt then reads through a null pointer
#if FIX_BUGS
            // The script needs a player: if none has had the ball, one of the team that scores
            GameObject* scorer = GetObject(m_teams.m_lastPlayer);
            for (int i = 0; scorer == 0 && i < m_teams.m_playerCount; i++) {
                GameObject* player = GetObject(m_teams.m_players[i]);
                if (player != 0 && GetTeam(player) == k) {
                    scorer = player;
                }
            }
            if (scorer != 0) {
                CallScriptObjectInt("OnGoalScored", scorer, k);
            }
#else
            CallScriptObjectInt("OnGoalScored", GetObject(m_teams.m_lastPlayer), k);
#endif
        }
    }
    if (m_motion.m_isShot) {
        m_motion.m_willBeScored = false;
        Vector3 direction(m_motion.m_velocity);
        direction.y = 0.0f;
        float lenSq = direction.LengthSquared();
        if (sqrtf(lenSq) < 0.1f) {
            m_motion.m_isShot = false;
            return;
        }
        Normalize(direction);
        // leftover: the loop's result isn't used
        Vector3 ballPos = IComponent::m_owner->m_frame->modelling.pos;
        for (int i = 0; i < m_teams.m_playerCount; i++) {
            GameObject* player = GetObject(m_teams.m_players[i]);
            if (player != 0) {
                Vector3 toPlayer = player->m_frame->modelling.pos;
                toPlayer -= ballPos;
                if (Dot(toPlayer, direction) > -unk1D4) {
                    break;
                }
            }
        }
    }
}

static inline void TransformPoint(Vector3* a_out, float a_x, float a_y, float a_z, const RwMatrixTag& a_matrix) {
    float worldX = a_x * a_matrix.right.x + a_y * a_matrix.up.x + a_z * a_matrix.at.x + a_matrix.pos.x;
    float worldY = a_x * a_matrix.right.y + a_y * a_matrix.up.y + a_z * a_matrix.at.y + a_matrix.pos.y;
    float worldZ = a_x * a_matrix.right.z + a_y * a_matrix.up.z + a_z * a_matrix.at.z + a_matrix.pos.z;
    a_out->x = worldX;
    a_out->y = worldY;
    a_out->z = worldZ;
}

// 0x8029CDC8
// The goalies (goalie k is team k's, guarding goal k ^ 1): go for a ball near their goal, clear it
// to a teammate, then stand between the ball and the goal
void IThink_SeaHorseStampede_Ball::UpdateGoalies(float a_dt) {
    m_teams.m_goalieTimer += a_dt;
    if (m_motion.m_isShot) {
        m_teams.m_goalieTimer = 1.0f + m_goalieWaitTime;
    } else {
        Vector3 ball = IComponent::m_owner->m_frame->modelling.pos;
        for (int k = 0; k < 2; k++) {
            GameObject* goalie = GetObject(m_teams.m_goalies[k]);
            if (goalie != 0 && m_teams.m_isGoalieActive[k]) {
                IMoveBiPed* mover = static_cast<IMoveBiPed*>(goalie->m_move);
                mover->SetTopSpeed(m_teams.m_goalieSpeeds[k]);
                bool isGoingForBall = false;
                // the goal's position, then the ball in the trigger's space, then the goalie's position
                Vector3 point = m_teams.m_goals[k ^ 1].pos;
                Vector3 offset(ball.x - point.x, ball.y - point.y, ball.z - point.z);
                if (sqrtf(offset.LengthSquared()) < 4.0f && CountHolders() != 0) {
                    for (int i = 0; i < m_teams.m_playerCount; i++) {
                        if (m_teams.m_hasBall[i] && m_teams.m_playerTeams[i] != k) {
                            isGoingForBall = true;
                        }
                    }
                    mover->SetTopSpeed(2.0f * m_teams.m_goalieSpeeds[k]);
                }
                ClearedMatrix* area = &m_teams.m_goalAreas[k ^ 1];
                if (!isGoingForBall) {
                    TransformPoint(&point, ball.x, ball.y, ball.z, *area);
                    if (fabsf(point.x) <= 0.5f && fabsf(point.z) <= 0.5f) {
                        if (CountHolders() > 0) {
                            for (int i = 0; i < m_teams.m_playerCount; i++) {
                                if (m_teams.m_hasBall[i] && m_teams.m_playerTeams[i] != k) {
                                    isGoingForBall = true;
                                }
                            }
                        } else {
                            isGoingForBall = true;
                        }
                    }
                }
                if (m_teams.m_isGoalScored) {
                    mover->SetFlags(0);
                } else if (isGoingForBall) {
                    mover->SetTarget(&ball);
                    mover->ClearScriptFlags(MOVE_OPT_STOP_AT_TARGET);
                    mover->SetFlags(MOVE_STATE_TO_TARGET);
                    m_teams.m_goalieTimer = 0.0f;
                    point = goalie->m_frame->modelling.pos;
                    Vector3 offset = ball - point;
                    float dy = offset.y;
                    offset.y = 0.0f;
                    if (sqrtf(offset.LengthSquared()) < 0.35f + m_radius && dy < 2.0f) {
                        for (int i = 0; i < m_teams.m_playerCount; i++) {
                            if (m_teams.m_playerTeams[i] == (k ^ 1)) {
                                GameObject* player = GetObject(m_teams.m_players[i]);
                                if (player != 0) {
                                    m_teams.m_noTouchTimes[i] = 0.5f;
                                    static_cast<IThink_SeaHorseStampede_Player*>(player->m_think)->DropBall();
                                }
                            }
                        }
                        float nearest = 1000.0f;
                        GameObject* receiver = 0;
                        for (int i = 0; i < m_teams.m_playerCount; i++) {
                            if (m_teams.m_playerTeams[i] == k) {
                                GameObject* player = GetObject(m_teams.m_players[i]);
                                if (player != 0) {
                                    Vector3 toMate = player->m_frame->modelling.pos;
                                    toMate -= point;
                                    float distance = sqrtf(toMate.LengthSquared());
                                    if (distance < nearest && distance > 4.0f) {
                                        nearest = distance;
                                        receiver = player;
                                        ball = toMate;
                                    }
                                }
                            }
                        }
                        // (from here on ball is the velocity it's cleared with)
                        if (receiver != 0) {
                            ball.y = 0.0f;
                            if (sqrtf(ball.LengthSquared()) < 0.01f) {
                                ball.x = 0.01f;
                            }
                            SetUnitLength(ball);
                            ball *= m_passSpeed;
                            ball.y = m_passUpSpeed;
                            m_motion.m_velocity = ball;
                        } else {
                            ball = m_teams.m_goals[k].pos;
                            ball -= point;
                            ball.y = 0.0f;
                            SetUnitLength(ball);
                            ball *= m_passSpeed;
                            ball.y = m_passUpSpeed;
                            m_motion.m_velocity = ball;
                        }
                        m_teams.m_isGoalieActive[k] = false;
                        m_motion.m_passTarget = receiver;
                        m_teams.m_goalieTimer = 0.0f;
                    }
                }
            }
        }
    }
    if (m_teams.m_goalieTimer > m_goalieWaitTime && !m_teams.m_isGoalScored) {
        m_teams.m_goalieTimer = 0.0f;
        Vector3 ball = IComponent::m_owner->m_frame->modelling.pos;
        for (int k = 0; k < 2; k++) {
            m_teams.m_isGoalieActive[k] = true;
            GameObject* goalie = GetObject(m_teams.m_goalies[k]);
            if (goalie != 0) {
                IMoveBiPed* mover = static_cast<IMoveBiPed*>(goalie->m_move);
                mover->SetTopSpeed(m_teams.m_goalieSpeeds[k]);
                Vector3 guardFrom = m_teams.m_goals[k ^ 1].pos;
                Vector3 goalCenter = guardFrom;
                if (ball.x > guardFrom.x) {
                    guardFrom.x -= 1.0f;
                } else {
                    guardFrom.x += 1.0f;
                }
                Vector3 spot = ball - guardFrom;
                if (Length(spot) > 1e-6f) {
                    SetUnitLength(spot);
                    spot *= 2.0f;
                    spot += goalCenter;
                    if (m_motion.m_isShot && k != m_motion.m_lastTeam) {
                        spot = ball;
                    }
                    Vector3 toSpot(spot.x - goalie->m_frame->modelling.pos.x, 0.0f,
                                   spot.z - goalie->m_frame->modelling.pos.z);
                    if (Length(toSpot) > 0.25f) {
                        mover->SetTarget(&spot);
                        mover->AddScriptFlags(MOVE_OPT_STOP_AT_TARGET);
                        mover->SetFlags(MOVE_STATE_TO_TARGET);
                    }
                }
            }
        }
    } else {
        Vector3 ball = IComponent::m_owner->m_frame->modelling.pos;
        for (int k = 0; k < 2; k++) {
            GameObject* goalie = GetObject(m_teams.m_goalies[k]);
            if (goalie != 0) {
                IMoveBiPed* mover = static_cast<IMoveBiPed*>(goalie->m_move);
                if (mover->GetFlags() == 0) {
                    mover->SetTarget(&ball);
                    mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
                }
            }
        }
    }
}

// 0x8029DF30
// A player bumping into the loose ball knocks it away from a_from
void IThink_SeaHorseStampede_Ball::KickAway(Vector3* a_from, float a_speed) {
    if (CountHolders() <= 0) {
        m_motion.m_passTarget = 0;
        m_motion.m_isShot = false;
        m_motion.m_willBeScored = false;
        Vector3 direction = IComponent::m_owner->m_frame->modelling.pos;
        direction -= *a_from;
        float length = Length(direction);
        if (length < 1e-6f) {
            direction.x = 0.0f;
            direction.y = 0.0f;
            direction.z = 1.0f;
            length = 1.0f;
        }
        direction *= 1.0f / length;
        m_motion.m_newVelocity += direction * m_teams.m_kickSpeed;
        m_motion.m_newVelocity.y = m_kickUpSpeed;
    }
}

// 0x8029E108
void IThink_SeaHorseStampede_Ball::Push(Vector3* a_push) {
    if (!m_motion.m_isJustKicked && !m_teams.m_isGoalScored) {
        m_motion.m_pushSum += *a_push;
        m_motion.m_pushCount += 1.0f;
    }
}

// 0x8029E164
bool IThink_SeaHorseStampede_Ball::IsWithinReach(Vector3* a_position, float a_radius) {
    Vector3 offset = IComponent::m_owner->m_frame->modelling.pos;
    offset -= *a_position;
    return Length(offset) < m_radius + a_radius;
}

// 0x8029E294
// Passes to the teammate if a_player faces them (within a_minCos), else knocks the ball away from
// a_player
void IThink_SeaHorseStampede_Ball::Pass(GameObject* a_player, int a_team, float a_minCos, float) {
    m_motion.m_passTarget = 0;
    m_motion.m_isShot = false;
    m_motion.m_newVelocity = Vector3(0.0f, 0.0f, 0.0f);
    m_motion.m_pushSum = Vector3(0.0f, 0.0f, 0.0f);
    m_motion.m_pushCount = 0.0f;
    m_motion.m_isJustKicked = true;
    bool isKickedAway = true;
    Vector3 from = a_player->m_frame->modelling.pos;
    GameObject* mate = GetTeamMate(a_player, a_team);
    if (mate != 0) {
        Vector3 to = mate->m_frame->modelling.pos;
        Vector3 heading = mate->m_frame->modelling.at;
        IThink_SeaHorseStampede_Player* mateThink = static_cast<IThink_SeaHorseStampede_Player*>(mate->m_think);
        SetUnitLength(heading);
        to += heading * mateThink->m_settings.m_reach;
        Vector3 direction(to.x - from.x, 0.0f, to.z - from.z);
        float distance = Length(direction);
        float scale = 1.0f / distance;
        direction *= scale;
        Vector3 facing = a_player->m_frame->modelling.at;
        SetUnitLength(facing);
        if (Dot(facing, direction) > a_minCos) {
            isKickedAway = false;
            if (distance > 1e-6f) {
                direction *= scale;
                direction.y = 0.0f;
                SetUnitLength(direction);
                direction *= m_passSpeed;
                direction.y = m_passUpSpeed;
                m_motion.m_velocity = direction;
                m_motion.m_passTarget = mate;
            } else {
                isKickedAway = true;
            }
        }
    }
    if (isKickedAway) {
        Vector3 ballPos = IComponent::m_owner->m_frame->modelling.pos;
        Vector3 direction = ballPos;
        direction -= from;
        direction.y = 0.0f;
        SetUnitLength(direction);
        direction *= m_looseSpeed;
        direction.y = m_looseUpSpeed;
        m_motion.m_velocity = direction;
    }
    m_teams.m_lastPlayer = a_player;
    m_motion.m_lastTeam = GetTeam(a_player);
    CallScriptObjectInt("OnPass", a_player, isKickedAway ? 0 : 1);
}

// 0x8029EA0C
// Shoots at goal a_team, at a_side (-1 to 1) across its mouth
void IThink_SeaHorseStampede_Ball::Shoot(float a_side, GameObject* a_player, int a_team) {
    m_motion.m_passTarget = 0;
    m_motion.m_isShot = true;
    m_motion.m_newVelocity = Vector3(0.0f, 0.0f, 0.0f);
    m_motion.m_pushSum = Vector3(0.0f, 0.0f, 0.0f);
    m_motion.m_pushCount = 0.0f;
    m_motion.m_isJustKicked = true;
    Vector3 from = a_player->m_frame->modelling.pos;
    float offset = (1.0f - m_radius) * a_side;
    if (from.x > m_teams.m_goals[a_team].pos.x) {
        offset *= -1.0f;
    }
    Vector3 target = ToWorld(m_teams.m_goals[a_team], Vector3(offset, 0.0f, 0.0f));
    Vector3 velocity = target;
    velocity -= from;
    velocity.y = 0.0f;
    Normalize(velocity);
    velocity *= m_shotSpeed;
    velocity.y = m_shotUpSpeed;
    m_motion.m_velocity = velocity;
    m_motion.m_lastTeam = a_team;
    m_teams.m_goalieTimer = 1.0f + m_goalieWaitTime;
    m_teams.m_lastPlayer = a_player;
    CallScriptObject("OnGoalShot", a_player);
}

// 0x8029EC74
// Gives a_player the ball or takes it away; getting it calls OnCatchPass, OnInterceptPass and
// OnDribbleStart
void IThink_SeaHorseStampede_Ball::SetHasBall(GameObject* a_player, bool a_hasBall) {
    bool hadBall = false;
    bool isCaught = false;
    bool isIntercepted = false;
    if (a_hasBall) {
        GameObject* receiver = GetObject(m_motion.m_passTarget);
        if (receiver != 0) {
            if (a_player == receiver) {
                isCaught = true;
            } else {
                isIntercepted = true;
            }
        }
        m_motion.m_passTarget = 0;
        m_motion.m_isShot = false;
        m_motion.m_willBeScored = false;
        hadBall = HasBall(a_player);
    }
    for (int i = 0; i < m_teams.m_playerCount; i++) {
        if (GetObject(m_teams.m_players[i]) == a_player) {
            m_teams.m_hasBall[i] = a_hasBall;
        }
    }
    if (a_hasBall) {
        m_teams.m_lastPlayer = a_player;
        m_motion.m_lastTeam = GetTeam(a_player);
        if (!hadBall) {
            if (isCaught) {
                CallScriptObject("OnCatchPass", a_player);
                CallScriptObject("OnDribbleStart", a_player);
            } else if (isIntercepted) {
                CallScriptObject("OnInterceptPass", a_player);
                CallScriptObject("OnDribbleStart", a_player);
            } else {
                CallScriptObject("OnDribbleStart", a_player);
            }
        }
    }
}

// 0x8029EE50
bool IThink_SeaHorseStampede_Ball::HasBall(GameObject* a_player) {
    for (int i = 0; i < m_teams.m_playerCount; i++) {
        if (GetObject(m_teams.m_players[i]) == a_player) {
            return m_teams.m_hasBall[i];
        }
    }
    return false;
}

// 0x8029EEC0
bool IThink_SeaHorseStampede_Ball::CanTouchBall(GameObject* a_player) {
    for (int i = 0; i < m_teams.m_playerCount; i++) {
        if (GetObject(m_teams.m_players[i]) == a_player) {
            return m_teams.m_noTouchTimes[i] <= 0.0f;
        }
    }
    return true;
}

// 0x8029EF48
int IThink_SeaHorseStampede_Ball::CountHolders() {
    int count = 0;
    for (int i = 0; i < m_teams.m_playerCount; i++) {
        if (m_teams.m_hasBall[i]) {
            count++;
        }
    }
    return count;
}

// 0x8029EF84
bool IThink_SeaHorseStampede_Ball::IsHeld() {
    for (int i = 0; i < m_teams.m_playerCount; i++) {
        if (GetObject(m_teams.m_players[i]) != 0 && m_teams.m_hasBall[i]) {
            return true;
        }
    }
    return false;
}

// 0x8029F000
void IThink_SeaHorseStampede_Ball::SetTeam(GameObject* a_player, int a_team) {
    for (int i = 0; i < m_teams.m_playerCount; i++) {
        if (GetObject(m_teams.m_players[i]) == a_player) {
            m_teams.m_playerTeams[i] = a_team;
        }
    }
}

// 0x8029F064
int IThink_SeaHorseStampede_Ball::GetTeam(GameObject* a_player) {
    for (int i = 0; i < m_teams.m_playerCount; i++) {
        if (GetObject(m_teams.m_players[i]) == a_player) {
            return m_teams.m_playerTeams[i];
        }
    }
    return 0;
}

// 0x8029F0D8
bool IThink_SeaHorseStampede_Ball::IsPassTarget(GameObject* a_player) {
    return GetObject(m_motion.m_passTarget) == a_player;
}

// 0x8029F11C
void IThink_SeaHorseStampede_Ball::GetGoalPosition(int a_goal, RwV3d* a_position) {
    *a_position = m_teams.m_goals[a_goal].pos;
}

static inline void GetOffset(Vector3& a_offset, const Vector3& a_from, const Vector3& a_to) {
    SetDifference(a_offset, a_to, a_from);
}

// 0x8029F140
// Whether an opponent of a_team is within a_width of the line from a_from to a_to; a_sideSum gets
// the sum of how far to its side they are
bool IThink_SeaHorseStampede_Ball::IsOpponentInWay(float a_width, int a_team, const Vector3* a_from,
                                                   const Vector3* a_to, float* a_sideSum) {
    bool isInWay = false;
    float sum = 0.0f;
    Vector3 direction = Normalized(*a_to - *a_from);
    Vector3 up(0.0f, 1.0f, 0.0f);
    Vector3 right = Cross(direction, up);
    for (int i = 0; i < m_teams.m_playerCount; i++) {
        if (m_teams.m_playerTeams[i] != a_team) {
            GameObject* player = GetObject(m_teams.m_players[i]);
            if (player != 0) {
                Vector3 position = player->m_frame->modelling.pos;
                if (Dot(direction, position - *a_to) < 0.0f) {
                    Vector3 offset;
                    GetOffset(offset, *a_from, position);
                    if (Dot(direction, offset) > 0.0f) {
                        float side = Dot(right, offset);
                        if (fabsf(side) < a_width) {
                            sum += side;
                            isInWay = true;
                        }
                    }
                }
            }
        }
    }
    if (a_sideSum != 0) {
        *a_sideSum = sum;
    }
    return isInWay;
}

// 0x8029F3B8
void IThink_SeaHorseStampede_Ball::CallScriptInt(const char* a_name, int a_value) {
    IScript* script = IComponent::m_owner->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
            gmCallScript::AddParamInt(a_value);
            gmCallScript::End();
        }
    }
}

// 0x8029F610
void IThink_SeaHorseStampede_Ball::CallScriptFloat(const char* a_name, float a_value) {
    IScript* script = IComponent::m_owner->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
            gmCallScript::AddParamFloat(a_value);
            gmCallScript::End();
        }
    }
}

// 0x8029F888
void IThink_SeaHorseStampede_Ball::CallScriptObject(const char* a_name, GameObject* a_other) {
    IScript* otherScript = a_other->m_script;
    IScript* script = IComponent::m_owner->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
            AddScriptParam(otherScript);
            gmCallScript::End();
        }
    }
}

// 0x8029FB48
void IThink_SeaHorseStampede_Ball::CallScriptObjectInt(const char* a_name, GameObject* a_other, int a_value) {
    IScript* otherScript = a_other->m_script;
    IScript* script = IComponent::m_owner->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
            AddScriptParam(otherScript);
            gmCallScript::AddParamInt(a_value);
            gmCallScript::End();
        }
    }
}

// 0x8029FE48
void IThink_SeaHorseStampede_Ball::CallScriptObjects(const char* a_name, GameObject* a_first, GameObject* a_second) {
    IScript* firstScript = a_first->m_script;
    IScript* script = IComponent::m_owner->m_script;
    IScript* secondScript = a_second->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
            AddScriptParam(firstScript);
            AddScriptParam(secondScript);
            gmCallScript::End();
        }
    }
}

// The think part of the object, or NULL if the script's object isn't a ball
static inline IThink_SeaHorseStampede_Ball* GetThisBallThink(gmThread* a_thread) {
    GameObject* object = GetThisObject(a_thread);
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_SEA_HORSE_STAMPEDE_BALL) {
        return 0;
    }
    return static_cast<IThink_SeaHorseStampede_Ball*>(object->m_think);
}

// 0x802A01B0
// SeaHorseStampede_ResetBall(): stops the ball and puts it back where it started
int gmfSeaHorseStampede_ResetBall(gmThread* a_thread) {
    IThink_SeaHorseStampede_Ball* ball = GetThisBallThink(a_thread);
    if (ball == 0) {
        return GM_EXCEPTION;
    }
    ball->StopBall();
    Matrix matrix = ball->IComponent::m_owner->GetMatrix();
    CopyToV3d(&matrix.pos, ball->m_teams.m_startPosition);
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(ball->IComponent::m_owner->m_frame, &matrix, 0);
    ball->m_teams.m_isGoalScored = false;
    return GM_OK;
}

// 0x802A0350
// SeaHorseStampede_StartPlayerReset(): the players go back to their start positions
int gmfSeaHorseStampede_StartPlayerReset(gmThread* a_thread) {
    IThink_SeaHorseStampede_Ball* ball = GetThisBallThink(a_thread);
    if (ball == 0) {
        return GM_EXCEPTION;
    }
    ball->m_teams.m_isResettingPlayers = true;
    return GM_OK;
}

// 0x802A03E4
// SeaHorseStampede_EndPlayerReset()
int gmfSeaHorseStampede_EndPlayerReset(gmThread* a_thread) {
    IThink_SeaHorseStampede_Ball* ball = GetThisBallThink(a_thread);
    if (ball == 0) {
        return GM_EXCEPTION;
    }
    ball->m_teams.m_isResettingPlayers = false;
    return GM_OK;
}

// 0x802A0478
// SeaHorseStampede_TipBall(team, power, up): sends the ball towards the goal team defends
int gmfSeaHorseStampede_TipBall(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(3);
    GM_CHECK_INT_PARAM(team, 0);
    GM_CHECK_FLOAT_PARAM(power, 1);
    GM_CHECK_FLOAT_PARAM(up, 2);
    IThink_SeaHorseStampede_Ball* ball = GetThisBallThink(a_thread);
    if (ball == 0) {
        return GM_EXCEPTION;
    }
    Vector3 toGoal = ball->m_teams.m_goals[team ^ 1].pos - ball->IComponent::m_owner->m_frame->modelling.pos;
    ball->m_motion.m_velocity = toGoal * power;
    ball->m_motion.m_velocity.y = up;
    return GM_OK;
}

// 0x802A0658
// SeaHorseStampede_SuspendPhysics(suspend): stops the ball, and stops simulating it if suspend is 1
int gmfSeaHorseStampede_SuspendPhysics(gmThread* a_thread) {
    IThink_SeaHorseStampede_Ball* ball = GetThisBallThink(a_thread);
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(suspend, 0);
    if (ball == 0) {
        return GM_EXCEPTION;
    }
    ball->StopBall();
    ball->m_motion.m_isSimulated = suspend != 1;
    return GM_OK;
}

gmFunctionEntry s_seaHorseStampedeLib[] = {
    {"SeaHorseStampede_ResetBall", gmfSeaHorseStampede_ResetBall},
    {"SeaHorseStampede_StartPlayerReset", gmfSeaHorseStampede_StartPlayerReset},
    {"SeaHorseStampede_EndPlayerReset", gmfSeaHorseStampede_EndPlayerReset},
    {"SeaHorseStampede_TipBall", gmfSeaHorseStampede_TipBall},
    {"SeaHorseStampede_SuspendPhysics", gmfSeaHorseStampede_SuspendPhysics},
};

// 0x802A0784
void BindSeaHorseStampedeLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_seaHorseStampedeLib, ARRAY_SIZE(s_seaHorseStampedeLib));
}

// 0x802A07B4
// Only the base's clearing of the flags
SeaHorseStampedeMatrix::SeaHorseStampedeMatrix() {
}
