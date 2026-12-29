// Goo-ladiators: the computer player. Each frame it picks a state (escape the edge, go around a
// pinball, chase a rider, fetch a power-up (leftover, never made) or wander), steers, and decides
// when to fire and brake.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/boatingschool/gooladiators/GL_ComputerPlayer.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Manager.h"
#include "game/minigames/boatingschool/gooladiators/GLPlayer.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Player.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Stream.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Launcher.h"
#include "game/minigames/boatingschool/gooladiators/GL_Util.h"
#include "game/util/Geometry2D.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "game/util/MotionUtil.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/physics/CollisionObject.h"
#include "engine/math/Origin.h"
#include "game/system/GameObjectType.h"
#include "engine/math/VectorSet.h"
#include "engine/math/FlatDistance.h"
#include <math.h>
#include <stdlib.h>

#pragma explicit_zero_data on
float g_glArenaRadius = 5.5f;  // set from the manager's data
float g_glMaxTurnFraction = 1.0f;
float g_glMaxEdgeTurn = 1.5707964f;
float g_glMaxPauseFraction = 1.0f;
float g_glMinTurnRate = -6.2831855f;
float g_glDefaultMinFireDelay = 0.2f;
float g_glDefaultMaxFireDelay = 0.8f;
float g_glMinSkill = 0.0f;
float g_glMaxSkill = 1.0f;
#pragma explicit_zero_data off
static const float s_maxQuickTurnFraction = 0.7f;
static const float s_maxTurnRate = 6.2831855f;

Vector3 g_glArenaCentre(0.0f, 0.0f, 0.0f);

inline Vector3::Vector3() {}

static inline void ScaleVector(Vector3* a_vector, float a_scale) {
    a_vector->x *= a_scale;
    a_vector->y *= a_scale;
    a_vector->z *= a_scale;
}

// A zero vector stays zero
static inline void NormalizeVector(Vector3* a_vector) {
    float length = sqrtf(a_vector->LengthSquared());
    if (length == 0.0f) {
        a_vector->x = a_vector->y = a_vector->z = 0.0f;
    } else {
        ScaleVector(a_vector, 1.0f / length);
    }
}

static inline Vector3 NormalizedVector(Vector3 a_vector) {
    NormalizeVector(&a_vector);
    return a_vector;
}

// The direction on the floor at an angle
static inline Vector3 HeadingVector(float a_angle) {
    return Vector3((float)cos(a_angle), 0.0f, (float)sin(a_angle));
}

// The sum of two angles, between -pi and pi
static inline float WrapAngle(float a_angle, float a_delta) {
    a_angle += a_delta;
    while (a_angle > 3.1415927f) {
        a_angle -= 6.2831855f;
    }
    while (a_angle < -3.1415927f) {
        a_angle += 6.2831855f;
    }
    return a_angle;
}

// 0x8016D018
GL_PeriodicChoice::GL_PeriodicChoice() {
    m_lastOnTime = -100.0f;
    m_half = -1;
    m_isOn = true;
}

// 0x8016D034
GL_ComputerPlayer::GL_ComputerPlayer() {
    m_lastChangeTime = -100.0f;
    m_state = GL_COMPUTER_NONE;
    m_wantsToThrow = false;
    m_wantsToBrake = false;
    m_wantsToCharge = 0;
    m_aimOffset = 0.0f;
    m_goal.x = 0.0f;
    m_goal.y = 0.0f;
    m_goal.z = 0.0f;
    m_target.m_value = 0;
    m_rememberedTarget.m_value = 0;
    m_searchTime = 0.0f;
    m_object.m_value = 0;
    m_turnBalance = 0;
    unk58 = 0.0f;
    unk5C.m_value = 0;
    m_heading.x = 0.0f;
    m_heading.y = 1.0f;
    m_heading.z = 0.0f;
    StopTurn();
    m_pauseLeft = 0.0f;
    m_pauseLength = 0.0f;
    m_pauseDelay = 0.0f;
    m_time = 0.0f;
    m_stateTime = 0.0f;
    m_avoidSide = 0;
    m_avoidTime = 0.0f;
#if AVOID_UB
    m_chaseTime = 0.0f;  // added to every frame, only set when a new target is taken
#endif
}

// 0x8016D12C
void GL_SetArena(GLManagerData* a_data) {
    if (a_data == 0) {
        return;
    }
    g_glArenaCentre.x = a_data->m_arenaCentre.x;
    g_glArenaCentre.y = a_data->m_arenaCentre.y;
    g_glArenaCentre.z = a_data->m_arenaCentre.z;
    g_glArenaRadius = a_data->m_arenaRadius;
}

// 0x8016D15C
void GL_ComputerPlayer::StopTurn() {
    m_turnStartAngle = 0.0f;
    m_turnTime = 0.0f;
    m_turnDuration = 0.0f;
    m_turnAngle = 0.0f;
    m_turnKind = GL_TURN_NONE;
}

void GL_ComputerPlayer::StartTurn(float a_duration, float a_angle, int a_kind) {
    GameObject* owner = GetPlayerObject();
    m_turnStartAngle = GetHeading2D(owner->m_frame->modelling.at.x, owner->m_frame->modelling.at.z);
    m_turnTime = 0.0f;
    m_turnDuration = a_duration;
    m_turnAngle = a_angle;
    m_turnKind = a_kind;
}

void GL_ComputerPlayer::StepTurn(float a_dt) {
    if (m_state == GL_COMPUTER_WANDER && m_turnKind != GL_TURN_NONE) {
        m_turnTime += a_dt;
        float fraction = m_turnTime / m_turnDuration;
        fraction = g_glMaxTurnFraction < fraction ? g_glMaxTurnFraction : fraction;
        if (m_turnKind == GL_TURN_AWAY && fraction < 0.7f) {
            fraction = MinFloat(s_maxQuickTurnFraction, 3.0f * fraction);
        }
        Vector3 direction = HeadingVector(m_turnAngle * fraction + m_turnStartAngle);
        float speed = 0.6f;
        if (m_turnKind == GL_TURN_AWAY && fraction >= 0.3f) {
            speed = 0.8f;
        }
        const Vector3& wanted = direction * speed * GetAcceleration();
        SetWantedVelocity(&wanted);
        TurnToward(a_dt, &direction);
        if (m_turnTime >= m_turnDuration) {
            if (m_turnKind == GL_TURN_AWAY) {
                float duration = RandRange(0.35f, 0.7f);
                StartTurn(duration, 0.0f, GL_TURN_STRAIGHT);
            } else {
                m_turnKind = GL_TURN_NONE;
            }
        }
    }
}

// 0x8016D17C
Vector3 GL_PredictPosition(GameObject* a_object, float a_time, float a_brakeShare) {
    if (a_object == 0) {
        return g_origin;
    }
    Vector3 position(a_object->m_frame->modelling.pos);
    IThink_GL_Player* rider = GL_GetRiderPart(a_object);
    const Vector3& velocity = rider->m_velocity;
    if (Length(velocity) <= 0.000001f || a_time <= 0.000001f) {
        return position;
    }
    Vector3 step(velocity.x * a_time, velocity.y * a_time, velocity.z * a_time);
    float loss = a_brakeShare * (a_time * rider->GetAcceleration());
    loss += rider->GetDrag(a_time);
    Vector3 back = NormalizedVector(-velocity);
    if (loss < Length(step)) {
        position += step;
        position += back * loss;
    }
    return position;
}

// 0x8016D618
Vector3 GL_ComputerPlayer::PredictPosition(float a_time, float a_brakeShare) {
    return GL_PredictPosition(GetPlayerObject(), a_time, a_brakeShare);
}

// 0x8016D674
void GL_ComputerPlayer::Start() {
    SetState(GL_COMPUTER_WANDER);
}

// 0x8016D698
void GL_ComputerPlayer::SetState(int a_state) {
    if (m_state != a_state) {
        GL_ComputerState oldState = m_state;
        m_stateTime = 0.0f;
        m_state = static_cast<GL_ComputerState>(a_state);
        switch (oldState) {
        case GL_COMPUTER_WANDER:
            StopTurn();
            break;
        }
        switch (a_state) {
        case GL_COMPUTER_WANDER:
            m_target.m_value = 0;
            break;
        case GL_COMPUTER_CHASE:
            m_chaseTime = 0.0f;
            m_aimOffset = 0.0f;
            MaybeCharge();
            break;
        case GL_COMPUTER_AVOID:
            m_avoidTime = 0.0f;
            m_avoidSide = 0;
            break;
        }
        m_lastChangeTime = m_time;
    }
}

// 0x8016D75C
void GL_ComputerPlayer::MaybeCharge() {
    if (PassesRoll(0.2f)) {
        m_wantsToCharge |= 1;
    }
}

// 0x8016D7A0
void GL_ComputerPlayer::RememberTarget(const GameObjectHandle* a_target) {
    if (a_target != 0) {
        m_rememberedTarget = *a_target;
    }
}

// 0x8016D7B4
// Does nothing until it has had its reaction time
void GL_ComputerPlayer::Update(float a_dt) {
    m_time += a_dt;
    m_stateTime += a_dt;
    if (m_time <= GetSettings()->m_reactionTime) {
        return;
    }
    m_wantsToThrow = false;
    m_wantsToBrake = false;
    m_wantedVelocity.x = 0.0f;
    m_wantedVelocity.y = 0.0f;
    m_wantedVelocity.z = 0.0f;
    if (m_pauseDelay >= 0.0f) {
        m_pauseDelay -= a_dt;
    }
    if (m_pauseLeft >= 0.0f) {
        m_pauseLeft -= a_dt;
    }
    if (unk58 >= 0.0f) {
        unk58 -= a_dt;
    }
    ChooseState();
    LookForTarget(a_dt);
    LookForItem();
    switch (m_state) {
    case GL_COMPUTER_WANDER:
        StepWander(a_dt);
        break;
    case GL_COMPUTER_ESCAPE:
        StepEscape(a_dt);
        break;
    case GL_COMPUTER_AVOID:
        StepAvoid(a_dt);
        break;
    case GL_COMPUTER_CHASE:
        StepChase(a_dt);
        break;
    case GL_COMPUTER_FETCH:
        StepFetch(a_dt);
        break;
    }
    DecideToBrake(a_dt);
    StepTurn(a_dt);
}

// 0x8016DB24
// While chasing, goes on if the target is straight ahead, or if it isn't heading outwards
bool GL_ComputerPlayer::MustEscape() {
    bool isEscaping = false;
    Vector3 ahead = PredictPosition(0.5f, 0.15f);
    float distance = GetDistanceFromCentre(&ahead);
    float edge = g_glArenaRadius - GetEdgeMargin();
    if (m_state == GL_COMPUTER_ESCAPE) {
        edge -= 0.5f;
    }
    if (distance >= edge) {
        isEscaping = true;
    } else if (IsPushed()) {
        Vector3 further = PredictPosition(0.8f, 0.2f);
        if (GetDistanceFromCentre(&further) >= edge) {
            isEscaping = true;
        }
    }
    if (isEscaping && m_state == GL_COMPUTER_CHASE) {
        GameObject* target = GetTarget();
        if (!GL_GetRiderPart(target)->IsOutsideArena()) {
            Vector3 position(target->m_frame->modelling.pos);
            Vector3 offset = position - GetPosition();
            if (IsAhead(GetVelocity(), &offset, 1000.0f, 1.5f * GetRiderPart()->GetBallRadius())) {
                isEscaping = false;
            } else {
                const Vector3& own = GetPosition();
                float x, y, z;
                z = g_glArenaCentre.z - own.z;
                y = g_glArenaCentre.y - own.y;
                x = g_glArenaCentre.x - own.x;
                Vector3 toMiddle(x, y, z);
                float dot = Dot(*GetVelocity(), toMiddle);
                float cosine = dot / Length(*GetVelocity()) / Length(toMiddle);
                if (Length(*GetVelocity()) <= 0.1f || cosine >= 0.3f) {
                    isEscaping = false;
                }
            }
        }
    }
    return isEscaping;
}

// 0x8016E08C
bool GL_ComputerPlayer::IsBlocked() {
    GetPlayerObject();
    IThink_GL_Manager* manager = GetManager();
    for (unsigned int i = 0; i < manager->m_pinballs.m_size; i++) {
        GameObject* pinball = GetObject(manager->m_pinballs.m_data[i]);
        float reach = 0.5f + (GetObjectRadius(pinball) + GetEdgeMargin());
        if (m_state == GL_COMPUTER_AVOID) {
            reach += 0.5f;
        }
        Vector3 position = PredictPosition(0.5f, 0.15f);
        if (FlatDistanceSquared(pinball->m_frame->modelling.pos, position) <= reach * reach) {
            m_obstacle = pinball->m_handle;
            return true;
        }
    }
    m_obstacle.m_value = 0;
    return false;
}

// Which way an object faces, as a unit vector
static inline void GetUnitFacing(GameObject* a_object, Vector3* a_facing) {
    *a_facing = FacingOf(a_object);
    NormalizeVector(a_facing);
}

// 0x8016E1D4
void GL_ComputerPlayer::ChooseState() {
    if (MustEscape()) {
        SetState(GL_COMPUTER_ESCAPE);
    } else if (IsBlocked()) {
        SetState(GL_COMPUTER_AVOID);
    } else if (IsEscapingOrAvoiding()) {
        if (m_target.m_value != 0 && IsValidTarget(m_target)) {
            SetState(GL_COMPUTER_CHASE);
        } else {
            if (GetState() == GL_COMPUTER_ESCAPE && m_stateTime <= 0.5f) {
                return;
            }
            SetState(GL_COMPUTER_WANDER);
        }
    }
}

// 0x8016E3D8
bool GL_ComputerPlayer::IsTargetNearEdge(float a_margin) {
    GameObject* target = GetTarget();
    if (target == 0) {
        return false;
    }
    Vector3 position = GL_PredictPosition(target, 0.1f, 0.0f);
    return GetDistanceFromCentre(&position) >= g_glArenaRadius - a_margin;
}

// 0x8016E478
GameObject* GL_ComputerPlayer::GetTarget() const {
    return GL_GetObject(m_target);
}

// 0x8016E4CC
// Keeps it in mind if it is near the edge, else gives it up if chased long enough
void GL_ComputerPlayer::ReconsiderTarget() {
    m_searchTime = 0.0f;
    GameObject* target = GetTarget();
    if (target != 0) {
        IThink_GL_Player* rider = GL_GetRiderPart(target);
        if (rider->m_time - rider->m_lastGooHitTime > 3.0f) {
            m_lastChangeTime = m_time;
        }
    }
    if (m_rememberedTarget.m_value == m_target.m_value) {
        m_rememberedTarget.m_value = 0;
    }
    if (FilterBySkill(IsTargetNearEdge(1.0f), 0.0f)) {
        m_rememberedTarget = m_target;
    } else {
        bool isTargetable = false;
        if (target != 0 && GL_IsTargetable(target)) {
            isTargetable = true;
        }
        if (m_chaseTime >= GetChaseTime() || !isTargetable) {
            SetState(GL_COMPUTER_WANDER);
        }
    }
    m_wantsToCharge = 0;
    if (m_state == GL_COMPUTER_CHASE) {
        MaybeCharge();
    }
}

// 0x8016E688
// Fires when the target is ahead and in reach
void GL_ComputerPlayer::StepChase(float a_dt) {
    GameObject* target = GetTarget();
    IThink_GL_Launcher* launcher = GetRiderPart()->GetLauncher();
    if (target == 0 || launcher == 0) {
        SetState(GL_COMPUTER_WANDER);
        return;
    }
    if (!launcher->IsFiring()) {
        if (!GL_IsTargetable(target)) {
            SetState(GL_COMPUTER_WANDER);
        } else {
            if (m_chaseTime <= Lerp(0.5f, 0.0f, GetSkillLevel())) {
                return;
            }
            Vector3 position = GetPosition();
            AimAt(target);
            GoToGoal(6.2831855f, 1.0f);
            Vector3 offset = m_goal - position;
            if (Length(*GetVelocity()) < 0.1f) {
                TurnToward(a_dt, &offset);
            }
            float width = 1.1f * launcher->GetRadius();
            GameObject* owner = GetPlayerObject();
            Vector3 facing;
            GetUnitFacing(owner, &facing);
            float range = GetGooReach();
            bool shouldFire = IsAhead(&facing, &offset, range, width);
            float reach = 1.25f * range;
            if (FlatLength(offset) <= reach && FailsRoll(0.0f)) {
                shouldFire = true;
            }
            if (m_stateTime > 3.0f && m_time - m_lastChangeTime > 3.0f && TargetPursuer()) {
                m_lastChangeTime = m_time;
            } else if (FilterBySkill(shouldFire, 0.1f)) {
                m_wantsToThrow = true;
            }
        }
    }
}

static inline void CopyVector(Vector3& a_out, Vector3 a_vector) {
    SetVector(a_out, a_vector.x, a_vector.y, a_vector.z);
}

// 0x8016ECBC
bool GL_ComputerPlayer::IsAhead(const Vector3* a_direction, const Vector3* a_offset, float a_maxDistance,
                                float a_width) {
    Vector3 position;
    CopyVector(position, GetPosition());
    Vector3 end(position.x + a_offset->x, position.y + a_offset->y, position.z + a_offset->z);
    if (Dot(*a_offset, *a_direction) >= 0.0f) {
        if (Length(*a_offset) <= a_maxDistance) {
            Vector3 side(-a_direction->z, 0.0f, a_direction->x);
            NormalizeVector(&side);
            Plane plane(side, position);
            if (fabsf(plane.DistanceTo(end)) <= a_width) {
                return true;
            }
        }
    }
    return false;
}

// 0x8016EFCC
// Keeps going one way around for a while
void GL_ComputerPlayer::StepAvoid(float a_dt) {
    GameObject* obstacle = GetObject(m_obstacle);
    if (obstacle != 0) {
        m_avoidTime += a_dt;
        if (m_avoidTime >= 1.3f) {
            m_avoidSide = 0;
            m_avoidTime = 0.0f;
        }
        Vector3 position = GetPosition();
        const RwV3d& center = obstacle->m_frame->modelling.pos;
        Vector3 away(center.x - position.x, 0.0f, center.z - position.z);
        Vector3 tangent = -away;
        tangent = Vector3(-tangent.z, 0.0f, tangent.x);
        if (m_avoidSide == 0) {
            if (Dot(*GetVelocity(), tangent) < 0.0f) {
                m_avoidSide = 2;
            } else {
                m_avoidSide = 1;
            }
        }
        if (m_avoidSide == 2) {
            tangent.x = -tangent.x;
            tangent.y = -tangent.y;
            tangent.z = -tangent.z;
        }
        NormalizeVector(&tangent);
        const Vector3& wanted = tangent * GetAcceleration();
        SetWantedVelocity(&wanted);
        TurnToward(a_dt, &tangent);
    }
}

// 0x8016F2E4
// Heads for the middle, braking now and then if still going over
void GL_ComputerPlayer::StepEscape(float a_dt) {
    Vector3 direction = g_glArenaCentre - GetPosition();
    NormalizeVector(&direction);
    const Vector3& wanted = direction * GetAcceleration();
    SetWantedVelocity(&wanted);
    TurnToward(a_dt, &direction);
    Vector3 ahead = PredictPosition(0.5f, 0.8f);
    if (GetDistanceFromCentre(&ahead) >= g_glArenaRadius && PassesRoll(0.0f)) {
        m_wantsToBrake = true;
    }
}

// 0x8016F540
// Turns away from the edge when it is heading for it, else turns a random way now and then
void GL_ComputerPlayer::StepWander(float a_dt) {
    GameObject* owner = GetPlayerObject();
    Vector3 facing = NormalizedVector(FacingOf(owner));
    owner = GetPlayerObject();
    Vector3 position(owner->m_frame->modelling.pos);
    Vector3 outward;
    SetDifference(outward, position, g_glArenaCentre);
    float cosine = Dot(facing, outward) / Length(facing) / Length(outward);
    if (m_turnKind != GL_TURN_AWAY) {
        bool isNearEdge = false;
        Vector3 ahead = PredictPosition(0.55f, -0.45f);
        float distance = GetDistanceFromCentre(&ahead);
        if (distance >= g_glArenaRadius - GetEdgeMargin() && cosine >= -0.2f) {
            isNearEdge = true;
        }
        if (isNearEdge) {
            if (Length(*GetVelocity()) > 0.5f) {
                Vector3 normal(-facing.z, 0.0f, facing.x);
                float turn = 2.0420351f;
                float duration = 0.35f;
                if (Length(*GetVelocity()) >= 5.0f) {
                    turn = 2.8274333f;
                    duration = RandRange(0.3f, 0.5f);
                }
                if (cosine <= 0.6f) {
                    if (Length(outward) > g_glArenaRadius / 2.0f) {
                        turn = g_glMaxEdgeTurn < turn ? g_glMaxEdgeTurn : turn;
                    }
                }
                float sideShare = Dot(normal, outward) / Length(outward);
                if (fabsf(sideShare) <= 0.35f && labs(m_turnBalance) > 3) {
                    sideShare = m_turnBalance < 0 ? 1.0f : -1.0f;
                    m_turnBalance = 0;
                }
                if (sideShare <= 0.0f) {
                    m_turnBalance--;
                    StartTurn(duration, turn, GL_TURN_AWAY);
                } else {
                    m_turnBalance++;
                    StartTurn(duration, -turn, GL_TURN_AWAY);
                }
            }
        }
    }
    if (m_turnKind == GL_TURN_NONE) {
        float turn = RandRange(-0.3f * 3.1415927f, 0.3f * 3.1415927f);
        if ((turn >= 0.0f && m_turnAngle >= 0.0f) || (turn <= 0.0f && m_turnAngle <= 0.0f)) {
            turn = -turn;
        }
        float duration = RandRange(0.7f, 1.4f);
        StartTurn(duration, turn, GL_TURN_WANDER);
    }
}

static inline float SpeedOf(Vector3 a_vector) {
    return Length(a_vector);
}

// 0x8016FFF8
void GL_ComputerPlayer::GoToGoal(float a_rate, float a_dt) {
    Vector3 position = GetPosition();
    Vector3 direction = m_goal - position;
    NormalizeVector(&direction);
    float speed = SpeedOf(*GetVelocity());
    const Vector3& wanted = direction * GetAcceleration();
    SetWantedVelocity(&wanted);
    TurnToward(a_dt, &direction);
}

// 0x80170214
bool GL_ComputerPlayer::IsEscapingOrAvoiding() {
    return m_state == GL_COMPUTER_ESCAPE || m_state == GL_COMPUTER_AVOID;
}

// 0x80170234
// The worse the player, the longer it pauses
void GL_ComputerPlayer::SetWantedVelocity(const Vector3* a_velocity) {
    m_wantedVelocity = *a_velocity;
    if (IsPushed()) {
        ScaleVector(&m_wantedVelocity, Lerp(0.15f, 1.0f, GetSkillLevel()));
    } else if (m_turnKind != GL_TURN_AWAY && !IsEscapingOrAvoiding()) {
        if (m_pauseLeft > 0.0f) {
            float fraction = (m_pauseLength - m_pauseLeft) / 0.5f;
            fraction = g_glMaxPauseFraction < fraction ? g_glMaxPauseFraction : fraction;
            ScaleVector(&m_wantedVelocity, 1.0f - fraction);
        } else if (m_pauseDelay <= 0.0f) {
            float longest = Lerp(GetSettings()->m_maxPauseTime, 0.0f, GetSkillLevel());
            if (longest > 0.0f) {
                m_pauseLeft = RandRange(0.0f, longest);
                m_pauseLength = m_pauseLeft;
            }
            m_pauseDelay = GetSettings()->m_pauseInterval;
        }
    }
}

// 0x801703EC
void GL_ComputerPlayer::TurnToward(float a_dt, const Vector3* a_direction) {
    if (a_dt <= 0.000001f || sqrtf(m_heading.x * m_heading.x + m_heading.z * m_heading.z) <= 0.000001f) {
        m_heading = *a_direction;
        return;
    }
    float current = GetHeading2D(m_heading.x, m_heading.z);
    float wanted = GetHeading2D(a_direction->x, a_direction->z);
    float rate = WrapAngle(wanted, -current) / a_dt;
    if (fabsf(rate) >= 6.2831855f) {
        rate = Clamp(rate, g_glMinTurnRate, s_maxTurnRate);
        float turn = rate * a_dt;
        float angle = WrapAngle(current, turn);
        m_heading = Vector3((float)cos(angle), 0.0f, (float)sin(angle));
    } else {
        m_heading = *a_direction;
    }
}

// 0x80170678
void GL_ComputerPlayer::LookForItem() {
    if (m_state == GL_COMPUTER_WANDER) {
        CollisionObject* box;
        GameObject* item =
            GetManager()->FindNearestPowerUp(&GetPosition());
        if (item != 0) {
            if (item->m_collide != 0 && item->m_collide->m_object != 0) {
                GetRiderPart();
                float floorHeight = g_glFloorHeight;
                //! @bug: this is the computer player's own box, not the power-up's (checked above), so it
                //! would also go for one in the air or outside the arena. Nothing uses this: there are no
                //! power-ups in the finished game.
#if FIX_BUGS
                box = item->m_collide->m_object;
#else
                box = GetPlayerObject()->m_collide->m_object;
#endif
                if (GetDistanceFromCentre(&box->m_center) >= g_glArenaRadius) {
                    return;
                }
                if (box->m_center.y - box->m_extent.y >= 0.3f + floorHeight) {
                    return;
                }
            }
            AimAt(item);
            m_target = item->m_handle;
            SetState(GL_COMPUTER_FETCH);
        }
    }
}

// 0x801707BC
// A rider is aimed at where it will be, off to one side by an error that shrinks with skill
void GL_ComputerPlayer::AimAt(GameObject* a_target) {
    if (a_target == 0) {
        return;
    }
    if (a_target->GetType() == GOT_GL_PLAYER) {
        Vector3 position(a_target->m_frame->modelling.pos);
        GameObject* owner = GetPlayerObject();
        Vector3 offset = position - Vector3(owner->m_frame->modelling.pos);
        float distance = Length(offset);
        float range = MinFloat(distance, GetGooReach());
        float leadTime;
        if (GetRiderPart() != 0 && GetRiderPart()->GetLauncher() != 0) {
            leadTime = GetRiderPart()->GetLauncher()->GetTimeToReach(range);
        } else {
            leadTime = 0.0f;
        }
        Vector3 predicted = GL_PredictPosition(a_target, Lerp(0.0f, leadTime, GetSkillLevel()), -0.8f);
        if (m_aimOffset == 0.0f && GetSkillLevel() < 1.0f) {
            float maxError = GetSettings()->m_aimError;
            m_aimOffset = RandRange(-maxError, maxError);
            if (m_aimOffset == 0.0f) {
                m_aimOffset = 0.01f;
            }
        }
        float error = m_aimOffset * (1.0f - GetSkillLevel());
        Vector3 side(-offset.z, 0.0f, offset.x);
        NormalizeVector(&side);
        side *= error;
        const Vector3& aimPoint = predicted + side;
        SetGoal(&aimPoint);
    } else {
        Vector3 point;
        if (a_target->m_collide != 0 && a_target->m_collide->m_object != 0) {
            point = a_target->m_collide->m_object->m_center;
        } else {
            const RwV3d& center = a_target->m_frame->modelling.pos;
            point.x = center.x;
            point.y = center.y;
            point.z = center.z;
        }
        SetGoal(&point);
    }
}

// 0x80170C5C
// Keeps the height
void GL_ComputerPlayer::SetGoal(const Vector3* a_point) {
    m_goal.x = a_point->x;
    m_goal.z = a_point->z;
}

// 0x80170C70
// Between the script's m_minFireDelay and m_maxFireDelay, shorter the better the player
float GL_ComputerPlayer::GetFireDelay(float a_delay) {
    float minDelay = GetPlayerObject()->m_script->GetFloat("m_minFireDelay", g_glDefaultMinFireDelay);
    float maxDelay = GetPlayerObject()->m_script->GetFloat("m_maxFireDelay", g_glDefaultMaxFireDelay);
    return Lerp(maxDelay, minDelay, GetSkillLevel());
}

// 0x80170D08
bool GL_IsTargetClaimed(const IThink_GL_Manager* a_manager, GameObjectHandle a_target, GL_ComputerPlayer* a_self) {
    if (a_target.m_value == 0 || a_manager == 0) {
        return false;
    }
    for (unsigned int i = 0; i < a_manager->m_riders.m_size; i++) {
        GameObject* rider = a_manager->GetRider(i);
        if (rider != 0 && GL_GetRiderPart(rider) != 0) {
            GL_ComputerPlayer* computer = GL_GetRiderPart(rider)->m_computer;
            if (computer != 0 && computer != a_self && computer->m_target.m_value == a_target.m_value) {
                return true;
            }
        }
    }
    return false;
}

// Another computer player has it
static inline bool IsClaimed(GL_ComputerPlayer* a_computer, GameObjectHandle a_target) {
    if (a_computer->GetRiderPart() != 0) {
        const IThink_GL_Manager* manager = a_computer->GetRiderPart()->GetManager();
        return GL_IsTargetClaimed(manager, a_target, a_computer);
    }
    return false;
}

// A rider whose goo is pointing at it, close enough to hit (NULL if none)
static inline GameObject* FindThreat(GL_ComputerPlayer* a_computer) {
    Vector3 position = a_computer->GetPosition();
    for (unsigned int i = 0; i < a_computer->GetManager()->m_riders.m_size; i++) {
        IThink_GL_Stream* stream = a_computer->GetManager()->GetRiderStream(i);
        if (stream != 0 && stream->IsOut()) {
            GameObject* rider = a_computer->GetPlayerObject();
            if (stream->m_rider.m_value != rider->m_handle.m_value) {
                GameObject* thrower = GL_GetObject(stream->m_rider);
                if (thrower != 0 && GL_IsTargetable(thrower)) {
                    Vector3Inline base;
                    Vector3Inline along;
                    stream->GetSegment(&base, &along);
                    float distance = PointSegmentDistance2D(base.x, base.z, base.x + along.x, base.z + along.z,
                                                            position.x, position.z);
                    if (distance < 2.5f * stream->m_radius + GL_GetRiderPart(thrower)->GetBallRadius()) {
                        return GL_GetObject(stream->m_rider);
                    }
                }
            }
        }
    }
    return 0;
}

// 0x80170DC4
// In order: a threat, the remembered one, any rider (the farthest if a roll fails)
void GL_ComputerPlayer::LookForTarget(float a_dt) {
    m_searchTime += a_dt;
    m_chaseTime += a_dt;
    if (m_state == GL_COMPUTER_WANDER || m_state == GL_COMPUTER_FETCH) {
        GameObject* remembered = GL_GetObject(m_rememberedTarget);
        if (remembered != 0 && !GL_IsTargetable(remembered)) {
            m_rememberedTarget.m_value = 0;
        }
        if (IsClaimed(this, m_rememberedTarget)) {
            m_rememberedTarget.m_value = 0;
        }
        bool isChosen = false;
        GameObject* target = 0;
        GameObject* threat = 0;
        if (FilterBySkill(true, 0.1f)) {
            threat = FindThreat(this);
        }
        if (threat != 0) {
            target = threat;
            if (m_rememberedTarget.m_value == 0) {
                m_rememberedTarget = threat->m_handle;
            }
            isChosen = true;
        }
        Vector3 position = GetPosition();
        Vector3 from = position;
        if (target == 0 && m_rememberedTarget.m_value != 0 && IsValidTarget(m_rememberedTarget)) {
            if ((target = GL_GetObject(m_rememberedTarget)) != 0) {
                isChosen = true;
            }
        }
        if (target == 0) {
            bool isNearest = PassesRoll(0.0f);
            target = GetManager()->FindRider(&from, GetHandle(), !isNearest);
            if (target == 0) {
                return;
            }
        }
        if (!isChosen) {
            if (m_searchTime >= GetItemDelay()) {
                isChosen = true;
            } else {
                Vector3 targetPosition(target->m_frame->modelling.pos);
                float range = MinFloat(GetItemRange(), 2.0f * GetGooReach());
                const Vector3& between = targetPosition - from;
                const Vector3* offset = &between;
                if (Length(*offset) <= range) {
                    isChosen = true;
                }
            }
        }
        if (isChosen && target != 0) {
            m_target = target->m_handle;
            SetState(GL_COMPUTER_CHASE);
        }
    }
}

// 0x80171440
bool GL_ComputerPlayer::IsValidTarget(GameObjectHandle a_target) {
    GameObject* object = GL_GetObject(a_target);
    if (object != 0) {
        return GL_IsTargetable(object);
    }
    return false;
}

// 0x801714B8
float GL_ComputerPlayer::GetGooReach() {
    if (GetRiderPart() != 0 && GetRiderPart()->GetLauncher() != 0) {
        return GetRiderPart()->GetLauncher()->GetReach();
    }
    return 1.0f;
}

// 0x80171518
void GL_ComputerPlayer::StepFetch(float a_dt) {
    if (GetObject(m_target) == 0) {
        SetState(GL_COMPUTER_WANDER);
    } else {
        GoToGoal(6.2831855f, 1.0f);
    }
}

// 0x801715C4
// When pushed and fast, unless it's moving towards the middle
void GL_ComputerPlayer::DecideToBrake(float a_dt) {
    Vector3* velocity = GetVelocity();
    if (ChoosePeriodically(0, a_dt, 0.35f, 3.4028235e38f, 0.0f) && IsPushed()) {
        if (Length(*velocity) > 10.0f) {
            m_wantsToBrake = true;
        }
    }
    if (m_wantsToBrake) {
        GameObject* owner = GetPlayerObject();
        const RwV3d& position = owner->m_frame->modelling.pos;
        Vector3 toMiddle(g_glArenaCentre.x - position.x, g_glArenaCentre.y - position.y,
                         g_glArenaCentre.z - position.z);
        if (velocity->LengthSquared() < 0.000001f || Dot(toMiddle, *velocity) > 0.0f) {
            m_wantsToBrake = false;
        }
    }
}

// 0x801717E0
float GL_ComputerPlayer::GetDistanceFromCentre(const Vector3* a_position) {
    float dz = g_glArenaCentre.z - a_position->z;
    float dx = g_glArenaCentre.x - a_position->x;
    return sqrtf(dx * dx + dz * dz);
}

// 0x801718EC
IThink_GL_Manager* GL_ComputerPlayer::GetManager() const {
    return GetRiderPart()->GetManager();
}

// 0x80171910
bool GL_ComputerPlayer::IsPushed() {
    return GetRiderPart()->m_push.m_type != GL_PUSH_NONE;
}

// 0x80171940
GameObjectHandle GL_ComputerPlayer::GetHandle() {
    return m_object;
}

// 0x8017194C
IThink_GL_Player* GL_ComputerPlayer::GetRiderPart() const {
    return reinterpret_cast<IThink_GL_Player*>(GetPlayerObject()->m_think);
}

// 0x80171970
GameObject* GL_ComputerPlayer::GetPlayerObject() const {
    return GL_GetObject(m_object);
}

// 0x801719C4
float GL_ComputerPlayer::GetAcceleration() {
    return GetRiderPart()->GetAcceleration();
}

// 0x80171A30
Vector3 GL_ComputerPlayer::GetPosition() const {
    GameObject* owner = GetPlayerObject();
    return Vector3(owner->m_frame->modelling.pos.x, 0.0f, owner->m_frame->modelling.pos.z);
}

// 0x80171AA0
Vector3* GL_ComputerPlayer::GetVelocity() const {
    return &GetRiderPart()->m_velocity;
}

// 0x80171AFC
IThink_GL_PlayerSkill* GL_ComputerPlayer::GetSettings() const {
    return &GetRiderPart()->m_skill;
}

// 0x80171B58
float GL_ComputerPlayer::GetChaseTime() {
    return Lerp(0.0f, GetSettings()->m_maxChaseTime, GetSkillLevel());
}

// 0x80171BE0
bool GL_ComputerPlayer::TargetPursuer() {
    if (m_state != GL_COMPUTER_CHASE) {
        return false;
    }
    IThink_GL_Manager* manager = GetManager();
    for (unsigned int i = 0; i < manager->m_riders.m_size; i++) {
        GameObject* rider = manager->GetRider(i);
        GL_ComputerPlayer* computer = GL_GetRiderPart(rider)->m_computer;
        if (computer != 0 && computer != this && computer->m_target.m_value == m_object.m_value &&
            GL_IsTargetable(rider)) {
            m_target = rider->m_handle;
            return true;
        }
    }
    return false;
}

// 0x80171CFC
float GL_ComputerPlayer::GetItemDelay() const {
    return GetSettings()->m_itemDelay;
}

// 0x80171D58
float GL_ComputerPlayer::GetItemRange() {
    return Lerp(0.5f, GetSettings()->m_itemRange, GetSkillLevel());
}

// 0x80171DE0
float GL_ComputerPlayer::GetEdgeMargin() const {
    return GetSettings()->m_edgeMargin;
}

// 0x80171E3C
float GL_ComputerPlayer::GetSkillLevel() {
    return Clamp(GetRiderPart()->GetSkill(), g_glMinSkill, g_glMaxSkill);
}

// 0x80171ED0
bool GL_ComputerPlayer::ChoosePeriodically(int a_choice, float a_dt, float a_period, float a_timeout, float a_chance) {
    float phase = fmod(m_time, 2.0f * a_period);
    int half;
    if (phase < a_period) {
        half = 0;
    } else {
        half = 1;
    }
    if (m_choices[a_choice].m_half != half) {
        m_choices[a_choice].m_half = half;
        m_choices[a_choice].m_isOn = FilterBySkill(true, a_chance);
    }
    if (m_choices[a_choice].m_isOn) {
        m_choices[a_choice].m_lastOnTime = m_time;
    } else if (m_time - m_choices[a_choice].m_lastOnTime > a_timeout) {
        m_choices[a_choice].m_isOn = true;
    }
    return m_choices[a_choice].m_isOn;
}

// 0x80171FD4
bool GL_ComputerPlayer::FailsRoll(float a_chance) {
    return !FilterBySkill(true, a_chance);
}

// 0x80172004
bool GL_ComputerPlayer::PassesRoll(float a_chance) {
    return FilterBySkill(true, a_chance);
}

// 0x80172028
bool GL_ComputerPlayer::FilterBySkill(bool a_want, float a_chance) {
    if (a_want) {
        float roll = RandRange(0.0f, 1.0f);
        float skill = GetSkillLevel();
        if (a_chance > skill) {
            skill = a_chance;
        }
        if (roll > skill) {
            return !a_want;
        }
    }
    return a_want;
}

// 0x8017215C
void GL_ComputerPlayer::SetOwnerHandle(const GameObjectHandle* a_owner) {
    m_object = *a_owner;
}
