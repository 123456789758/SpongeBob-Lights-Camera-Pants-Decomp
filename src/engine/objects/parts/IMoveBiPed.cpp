// The file name is made up (the original's isn't known).
// IMoveBiPed, the movement part of objects that walk: it turns, walks and brakes towards a target,
// finds paths along waypoints, is moved by impulses and gravity, and takes the floor's tint. Then
// its script functions.
// The gmf functions' names are real (scripts); the other names are made up, and the functions whose
// purpose is unknown keep their address names.
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/MoveHelpers.h"
#include "engine/macros.h"
#include "engine/physics/CollisionObject.h"
#include "engine/physics/CollisionMeshData.h"
#include "engine/memory/EngineHeap.h"
#include "engine/objects/parts/Module.h"
#include "engine/math/MatrixUtil.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/physics/Transform.h"
#include "engine/world/Zone.h"
#include "engine/physics/StaticCollisionMesh.h"
#include "engine/world/World.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include <math.h>
#include <new>
#include <stdlib.h>

extern gmType GM_GAMEOBJECT;

inline Vector3::Vector3() {}

struct IMoveBiPedData {
    /* 0x00 */ int m_kind;
    /* 0x04 */ float m_topSpeed;
    /* 0x08 */ float m_acceleration;
    /* 0x0C */ float m_deceleration;
    /* 0x10 */ float m_turnSpeed;
    /* 0x14 */ float m_stopTurnAngle;
    /* 0x18 */ float m_hardBrakeSpeed;
    /* 0x1C */ float m_hardDeceleration;
    /* 0x20 */ RwV3d m_gravity;
    /* 0x2C */ bool m_useFloorTint;
    /* 0x30 */ IMoveUpdateData m_update;
    /* 0x3C */ int m_pathSearching;
};

// 0x80033064
IMove* CreateIMoveBiPed(GameObject* a_object, PartData* a_data) {
    IMoveBiPedData* data = (IMoveBiPedData*)a_data;
    IMoveBiPed* biped = (IMoveBiPed*)MemAlloc(sizeof(IMoveBiPed), 0);
    new (biped) IMoveBiPed;
    biped->SetOwner(a_object);
    if (data != 0) {
        biped->SetTopSpeed(data->m_topSpeed);
        biped->SetAcceleration(data->m_acceleration);
        biped->SetDeceleration(data->m_deceleration);
        biped->SetTurnSpeed(data->m_turnSpeed);
        biped->SetStopTurnAngle(data->m_stopTurnAngle);
        biped->SetHardBrakeSpeed(data->m_hardBrakeSpeed);
        biped->SetHardDeceleration(data->m_hardDeceleration);
        biped->SetGravityVector(&data->m_gravity);
        biped->SetUpdateData(&data->m_update);
        biped->m_useFloorTint = data->m_useFloorTint != 0;
        if (data->m_pathSearching == 1) {
            biped->SetScriptFlags(MOVE_OPT_PATH_SEARCH);
        }
    }
    return biped;
}

// 0x800331EC
IMoveBiPed::IMoveBiPed() {
    m_targetWaypoint = -1;
    m_pathIndex = -1;
    m_isFindingPath = false;
    m_path.m_path = 0;
    m_speed = 0.0f;
    m_topSpeed = 0.0f;
    m_acceleration = -1.0f;
    m_deceleration = -1.0f;
    m_turnSpeed = 0.0f;
    m_stopTurnAngle = -1.0f;
    m_hardBrakeSpeed = -1.0f;
    m_hardDeceleration = -1.0f;
    m_target.x = m_target.y = m_target.z = 0.0f;
    SetIdentity(&m_matrix);
    SetIdentity(&m_headingOffset);
    m_momentum.x = m_momentum.y = m_momentum.z = 0.0f;
    m_grip = 1.0f;
    m_gripMultiplier = 1.0f;
    m_velocity.x = m_velocity.y = m_velocity.z = 0.0f;
    m_gravity.x = m_gravity.y = m_gravity.z = 0.0f;
    m_isGravityEnabled = true;
    m_maxSlope = 1.0471976f;
    m_slopeSpeedScale = 1.0f;
    m_floorNormalY = 1.0f;
    m_pendingMove.x = m_pendingMove.y = m_pendingMove.z = 0.0f;
    m_actualVelocity.x = m_actualVelocity.y = m_actualVelocity.z = 0.0f;
    m_wantedVelocity.x = m_wantedVelocity.y = m_wantedVelocity.z = 0.0f;
    m_lastDt = 1.0f;
    m_floorFrames = 0;
    m_rootSkipCount = 0;
    m_squareUpTime = RandRange(0.0f, 5.0f);
    m_isBrakingToTurn = false;
    m_isBlocked = false;
    m_blockedCos = 0.94f;
    m_moveBy.x = m_moveBy.y = m_moveBy.z = 0.0f;
    m_hasMoveBy = false;
    m_moveByKeepsVelocity = false;
    m_isVelocityValid = false;
    m_impulse.x = m_impulse.y = m_impulse.z = 0.0f;
    m_impulseDrag = 5.0f;
    m_impulseBounce = 0.5f;
    m_pushVelocity.x = m_pushVelocity.y = m_pushVelocity.z = 0.0f;
    m_pushAwayImpulse.x = -1.0f;
    m_pushAwayImpulse.y = m_pushAwayImpulse.z = 0.0f;
    m_wasMovedBy = false;
    m_takesImpulses = true;
    m_useFloorTint = false;
    m_floorTintTime = 0.0f;
    m_floorTint = TintColor(1.0f, 1.0f, 1.0f, 1.0f);
    m_tint = TintColor(1.0f, 1.0f, 1.0f, 1.0f);
    m_tintMultiplier[0] = 0xFF;
    m_tintMultiplier[1] = 0xFF;
    m_tintMultiplier[2] = 0xFF;
    m_tintMultiplier[3] = 0xFF;
}

static inline WaypointGraph* GetWaypoints(IMoveBiPed* a_biped) {
    return a_biped->IComponent::m_owner->m_world->m_waypoints;
}

inline void IMoveBiPed::StopPath() {
    if (m_isFindingPath && m_path.m_path == 0) {
        GetWaypoints(this)->DequeuePath(&m_path);
    }
    if (m_path.m_path != 0) {
        GetWaypoints(this)->FreePath(&m_path);
        m_path.m_path = 0;
    }
}

// 0x8003347C
void IMoveBiPed::Release() {
    StopPath();
    IMove::Release();
}

// 0x80033500
Vector3 IMoveBiPed::GetWorldTarget() {
    if (HasScriptFlags(MOVE_OPT_DIRECTION)) {
        float posX = m_matrix.pos.x;
        float posY = m_matrix.pos.y;
        float posZ = m_matrix.pos.z;
        Vector3* target = GetTarget();
        return Vector3(posX + target->x, posY + target->y, posZ + target->z);
    }
    return *GetTarget();
}

// 0x800335F8
Vector3 IMoveBiPed::GetRelativeTarget() {
    if (HasScriptFlags(MOVE_OPT_DIRECTION)) {
        return *GetTarget();
    }
    float posX = m_matrix.pos.x;
    float posY = m_matrix.pos.y;
    float posZ = m_matrix.pos.z;
    Vector3* target = GetTarget();
    return Vector3(target->x - posX, target->y - posY, target->z - posZ);
}

// 0x800336F0
void IMoveBiPed::SetTarget(const Vector3* a_target) {
    if (m_isBrakingToTurn) {
        // Stops braking once the new target is far enough to turn around to
        RwMatrixTag* frameMatrix = &(IComponent::m_owner->m_frame->modelling);
        Vector3 axis(frameMatrix->at);
        float scale = sqrtf(axis.LengthSquared());
        float speed = m_speed * scale;
        float time = 6.2832f / (0.017453292f * m_turnSpeed);
        float limit = 1.5f * (speed * time / 3.14159f);
        Matrix matrix = m_matrix;
        Vector3 toTarget(matrix.pos);
        toTarget -= *a_target;
        float dist = sqrtf(toTarget.LengthSquared());
        if (dist > limit) {
            m_isBrakingToTurn = false;
        }
    }
    m_target.x = a_target->x;
    m_target.y = a_target->y;
    m_target.z = a_target->z;
    if (m_scriptFlags & MOVE_OPT_PATH_SEARCH) {
        FindPath(a_target);
    }
}

// 0x80033A30
void IMoveBiPed::SetWorldTarget(const Vector3* a_target) {
    if (HasScriptFlags(MOVE_OPT_DIRECTION)) {
        Vector3 relative = *a_target - Vector3(m_matrix.pos);
        SetTarget(&relative);
    } else {
        SetTarget(a_target);
    }
}

static inline void MoveAlongAxes(RwMatrixTag* a_matrix, const RwV3d* a_offset) {
    a_matrix->pos.x = a_matrix->pos.x + (a_matrix->right.x * a_offset->x + a_matrix->up.x * a_offset->y +
                                         a_matrix->at.x * a_offset->z);
    a_matrix->pos.y = a_matrix->pos.y + (a_matrix->right.y * a_offset->x + a_matrix->up.y * a_offset->y +
                                         a_matrix->at.y * a_offset->z);
    a_matrix->pos.z = a_matrix->pos.z + (a_matrix->right.z * a_offset->x + a_matrix->up.z * a_offset->y +
                                         a_matrix->at.z * a_offset->z);
}
static inline void MoveAlongAxes(RwMatrixTag* a_matrix, const Vector3* a_offset) {
    a_matrix->pos.x = a_matrix->pos.x + (a_matrix->right.x * a_offset->x + a_matrix->up.x * a_offset->y +
                                         a_matrix->at.x * a_offset->z);
    a_matrix->pos.y = a_matrix->pos.y + (a_matrix->right.y * a_offset->x + a_matrix->up.y * a_offset->y +
                                         a_matrix->at.y * a_offset->z);
    a_matrix->pos.z = a_matrix->pos.z + (a_matrix->right.z * a_offset->x + a_matrix->up.z * a_offset->y +
                                         a_matrix->at.z * a_offset->z);
}

// 0x80033AE4
void IMoveBiPed::ApplyPhysicsImpulse(const Vector3* a_impulse) {
    if (m_takesImpulses) {
        m_impulse.x += a_impulse->x;
        m_impulse.y += a_impulse->y;
        m_impulse.z += a_impulse->z;
        Matrix rotation = IComponent::m_owner->m_frame->modelling;
        rotation.pos.x = 0.0f;
        rotation.pos.y = 0.0f;
        rotation.pos.z = 0.0f;
        MoveAlongAxes(&rotation, &m_impulse);
        m_velocity.y += m_impulse.y;
        m_impulse.y = 0.0f;
        MatrixInvert(&rotation);
        MoveAlongAxes(&rotation, &m_impulse);
    }
}

// The smaller of each channel
static inline void GetMin(TintColor& a_out, const TintColor& a_first, const TintColor& a_second) {
    a_out.m_red = a_first.m_red < a_second.m_red ? a_first.m_red : a_second.m_red;
    a_out.m_green = a_first.m_green < a_second.m_green ? a_first.m_green : a_second.m_green;
    a_out.m_blue = a_first.m_blue < a_second.m_blue ? a_first.m_blue : a_second.m_blue;
}

// 0x80033CF0
void IMoveBiPed::UpdateTint(unsigned char* a_rgba) {
    // Eases towards the floor's tint, then adds a little brightness, up to white
    TintColor difference = m_floorTint - m_tint;
    difference *= 0.1f;
    m_tint += difference;
    static TintColor s_maxTint(1.0f, 1.0f, 1.0f, 1.0f);
    static TintColor s_tintBoost(0.3f, 0.3f, 0.3f, 1.0f);
    TintColor tint = m_tint;
    tint += s_tintBoost;
    GetMin(tint, s_maxTint, tint);
    a_rgba[0] = tint.m_red * m_tintMultiplier[0];
    a_rgba[1] = tint.m_green * m_tintMultiplier[1];
    a_rgba[2] = tint.m_blue * m_tintMultiplier[2];
    a_rgba[3] = m_tintMultiplier[3];
}

static inline float GetLengthSq(const RwV3d& a_vector) {
    float xx = a_vector.x * a_vector.x;
    float yy = a_vector.y * a_vector.y;
    float zz = a_vector.z * a_vector.z;
    return xx + yy + zz;
}

// 0x80033EB0
void IMoveBiPed::Update(float a_dt) {
    IMove::Update(a_dt);
    UpdatePushes(a_dt);
    m_matrix = IComponent::m_owner->m_frame->modelling;
    m_wasMovedBy = false;
    if (m_hasMoveBy) {
        // Moved by an impulse at once
        if (sqrtf(GetLengthSq(m_moveBy)) > 0.001f) {
            m_wasMovedBy = true;
        }
        Vector3 moved(m_matrix.pos);
        moved += m_moveBy;
        m_matrix.pos.x = moved.x;
        m_matrix.pos.y = moved.y;
        m_matrix.pos.z = moved.z;
        m_moveBy.x = 0.0f;
        m_moveBy.y = 0.0f;
        m_moveBy.z = 0.0f;
        m_hasMoveBy = false;
        m_isVelocityValid = m_moveByKeepsVelocity;
        m_moveByKeepsVelocity = false;
    }
    QuatFromMatrix(&m_rotation, &m_matrix, 1);
    m_position = m_matrix.pos;
    if (m_scriptFlags & MOVE_OPT_ROOT_TURN) {
        // Takes off the turn its animation gave it
        //! @bug: m_rootTurn is inverted in place, so without a new turn from the animation the next
        //! update would put the old one back. Nothing uses this: no model in the game moves its object
        //! (m_movesObject)
        RtQuat rotation;
        QuatFromMatrix(&rotation, &m_matrix, 1);
        RtQuat* rootTurn = &m_rootTurn;
        float xx = rootTurn->imag.x * rootTurn->imag.x;
        float yy = rootTurn->imag.y * rootTurn->imag.y;
        float zz = rootTurn->imag.z * rootTurn->imag.z;
        float ww = rootTurn->real * rootTurn->real;
        float lengthSq = xx + yy + zz + ww;
        rootTurn->imag.x = -rootTurn->imag.x;
        rootTurn->imag.y = -rootTurn->imag.y;
        rootTurn->imag.z = -rootTurn->imag.z;
        float inv = 1.0f / lengthSq;
        rootTurn->imag.x *= inv;
        rootTurn->imag.y *= inv;
        rootTurn->imag.z *= inv;
        rootTurn->real *= inv;
        MultiplyQuat(&rotation, rootTurn);
#if FIX_BUGS
        // The turn is off: nothing to take back until the animation gives a new one
        m_rootTurn.imag.x = m_rootTurn.imag.y = m_rootTurn.imag.z = 0.0f;
        m_rootTurn.real = 1.0f;
#endif
        float px = m_matrix.pos.x;
        float py = m_matrix.pos.y;
        float pz = m_matrix.pos.z;
        MatrixFromQuat(&m_matrix, &rotation);
        m_matrix.pos.x = px;
        m_matrix.pos.y = py;
        m_matrix.pos.z = pz;
    } else if (!m_isRootTurnCleared) {
        m_isRootTurnCleared = true;
        m_rootTurn.imag.x = m_rootTurn.imag.y = m_rootTurn.imag.z = 0.0f;
        m_rootTurn.real = 1.0f;
    }
    UpdateFloor(a_dt);
    UpdateFloorTint(a_dt);
    m_flags &= ~(MOVE_STATE_STOP_TO_TURN | MOVE_STATE_HARD_BRAKE);
    int state = m_flags;
    if (state == 0) {
        if (m_speed > 0.001f) {
            Brake(a_dt);
            Walk(a_dt);
        }
        ApplyMovement(a_dt);
    } else if (state & MOVE_STATE_TO_TARGET) {
        // Moving to the target
        if ((m_scriptFlags & MOVE_OPT_PATH_SEARCH) && m_isFindingPath) {
            if (m_path.m_path == 0) {
                // Waits for its path
                Brake(a_dt);
                Walk(a_dt);
                ApplyMovement(a_dt);
                return;
            }
            m_isFindingPath = false;
            m_pathIndex = 0;
        }
        m_flags |= MOVE_STATE_TURN_TO_TARGET;
        Turn(a_dt);
        if (m_flags & MOVE_STATE_STOP_TO_TURN) {
            if (m_flags & MOVE_STATE_HARD_BRAKE) {
                m_flags &= ~MOVE_STATE_STOP_TO_TURN;
                BrakeHard(a_dt);
            } else {
                Brake(a_dt);
            }
        } else if (m_scriptFlags & MOVE_OPT_TOP_SPEED) {
            float top = m_topSpeed * m_slopeSpeedScale;
            if (m_speed > top) {
                Brake(a_dt);
                if (m_speed < top) {
                    m_speed = top;
                }
            } else {
                Accelerate(a_dt);
            }
        } else if (m_scriptFlags & MOVE_OPT_STOP_AT_TARGET) {
            // Brakes once it's within its braking distance
            float brake = -1.0f;
            if (m_deceleration > 0.0f) {
                Vector3 axis(IComponent::m_owner->m_frame->modelling.at);
                float speed = m_slopeSpeedScale * (m_speed * sqrtf(axis.LengthSquared()));
                brake = 0.5f * speed * speed / m_deceleration;
            }
            Vector3 toTarget(m_target);
            toTarget -= m_matrix.pos;
            if (fabsf(toTarget.y) < 10.0f) {
                toTarget.y = 0.0f;
            }
            if (brake < sqrtf(toTarget.LengthSquared())) {
                Accelerate(a_dt);
            } else {
                Brake(a_dt);
            }
        } else {
            Accelerate(a_dt);
        }
        Walk(a_dt);
        ApplyMovement(a_dt);
        if (!(m_flags & MOVE_STATE_TO_TARGET)) {
            Send("DONE");
        }
    } else if (state & MOVE_STATE_TURN_TO_TARGET) {
        // Turning to the target
        Brake(a_dt);
        if (m_speed > 0.001f) {
            Walk(a_dt);
        }
        Turn(a_dt);
        ApplyMovement(a_dt);
        if (!(m_flags & MOVE_STATE_TURN_TO_TARGET)) {
            Send("DONE");
        }
    }
}

static inline void ScaleAxes(RwMatrixTag* a_matrix, const Vector3* a_scale) {
    a_matrix->right.x *= a_scale->x;
    a_matrix->right.y *= a_scale->x;
    a_matrix->right.z *= a_scale->x;
    a_matrix->up.x *= a_scale->y;
    a_matrix->up.y *= a_scale->y;
    a_matrix->up.z *= a_scale->y;
    a_matrix->at.x *= a_scale->z;
    a_matrix->at.y *= a_scale->z;
    a_matrix->at.z *= a_scale->z;
}

// Its own, not Vector3Normalize.h's, which changes the code here
static inline void Normalize(Vector3& a_vector) {
    float len = sqrtf(a_vector.LengthSquared());
    if (len == 0.0f) {
        a_vector.x = a_vector.y = a_vector.z = 0.0f;
    } else {
        a_vector *= 1.0f / len;
    }
}

static inline void TransformPoint(Vector3* a_point, const RwMatrixTag* a_matrix) {
    float newX = a_matrix->pos.x + (a_point->x * a_matrix->right.x + a_point->y * a_matrix->up.x +
                                    a_point->z * a_matrix->at.x);
    float newY = a_matrix->pos.y + (a_point->x * a_matrix->right.y + a_point->y * a_matrix->up.y +
                                    a_point->z * a_matrix->at.y);
    float newZ = a_matrix->pos.z + (a_point->x * a_matrix->right.z + a_point->y * a_matrix->up.z +
                                    a_point->z * a_matrix->at.z);
    a_point->x = newX;
    a_point->y = newY;
    a_point->z = newZ;
}

static inline void TransformPoint(Vector3& a_point, const RwMatrixTag& a_matrix) {
    TransformPoint(&a_point, &a_matrix);
}

// The angle of a point, moved by the matrix, from straight ahead
static inline float GetHeading(Vector3& a_point, const RwMatrixTag& a_matrix) {
    TransformPoint(a_point, a_matrix);
    if (fabsf(a_point.z) <= 1e-6f) {
        a_point.z = 2e-6f;
    }
    a_point.y = 0.0f;
    float len = sqrtf(a_point.LengthSquared());
    if (len == 0.0f) {
        a_point.x = a_point.y = a_point.z = 0.0f;
    } else {
        a_point *= 1.0f / len;
    }
    return atan2(a_point.x, a_point.z);
}

static inline void MakeTurnY(RwMatrixTag* a_matrix, float a_angle) {
    SetIdentity(a_matrix);
    float sine = sin(a_angle);
    float cosine = cos(a_angle);
    a_matrix->right.x = cosine;
    a_matrix->at.x = sine;
    a_matrix->at.z = cosine;
    a_matrix->right.z = -sine;
}

// 0x80034748
void IMoveBiPed::Turn(float a_dt) {
    Vector3 scale;
    MatrixGetScale(&m_matrix, &scale);
    TransformRemoveScale((Transform*)&m_matrix, 0);
    Matrix matrix = m_matrix;
    float posX = matrix.pos.x;
    float posZ = matrix.pos.z;
    MatrixPrepend(&matrix, &m_headingOffset);
    matrix.pos.x = 0.0f;
    matrix.pos.y = 0.0f;
    matrix.pos.z = 0.0f;
    Vector3 to(m_target);
    if ((m_flags & MOVE_STATE_TO_TARGET) && (m_scriptFlags & MOVE_OPT_PATH_SEARCH)) {
        if (m_isFindingPath) {
            if (m_path.m_path == 0) {
                return;
            }
            m_isFindingPath = false;
            m_pathIndex = 0;
        }
        if (m_path.m_path != 0 && m_pathIndex >= 0 && m_path.m_path->m_size != 0) {
            Waypoint* waypoint = &GetWaypoints(this)->m_points[(*m_path.m_path)[m_pathIndex] & 0xFFFF];
            to.x = waypoint->x;
            to.y = waypoint->y;
            to.z = waypoint->z;
        }
    }
    float dist = 1000.0f;
    if (!(m_scriptFlags & MOVE_OPT_DIRECTION)) {
        to.x -= posX;
        to.y = 0.0f;
        to.z -= posZ;
        dist = sqrtf(to.LengthSquared());
    }
    // The angle to it, from straight ahead
    MatrixInvert(&matrix);
    float angle = GetHeading(to, matrix);
    float turn = angle;
    if (m_stopTurnAngle > 0.0f && fabsf(angle) > 0.017453292f * m_stopTurnAngle) {
        // Too far round: it stops to turn
        m_flags |= MOVE_STATE_STOP_TO_TURN;
        if (m_hardBrakeSpeed > 0.0f && m_speed > m_hardBrakeSpeed) {
            m_flags |= MOVE_STATE_HARD_BRAKE;
            ScaleAxes(&m_matrix, &scale);
            return;
        }
    }
    if (m_turnSpeed < 1e-6f && fabsf(angle) < 0.005f) {
        m_flags &= ~MOVE_STATE_TURN_TO_TARGET;
    } else {
        float maxTurn = 0.017453292f * m_turnSpeed * a_dt;
        if (angle > maxTurn) {
            turn = maxTurn;
        } else if (angle < -maxTurn) {
            turn = -maxTurn;
        } else {
            m_flags &= ~MOVE_STATE_TURN_TO_TARGET;
        }
    }
    if ((m_flags & MOVE_STATE_TURN_TO_TARGET) && (m_flags & MOVE_STATE_TO_TARGET) && a_dt > 0.001f) {
        // Brakes while the target is inside the circle it turns in
        Vector3 axis(IComponent::m_owner->m_frame->modelling.at);
        float axisScale = sqrtf(axis.LengthSquared());
        float radius;
        //! @bug: with a deceleration of 0 (and no MOVE_OPT_UNK100) Brake changes nothing, so this never ends.
        //! Doesn't happen in the game: no biped has a deceleration of 0
        do {
            float speed = m_speed * axisScale;
            float time = 6.2832f / (0.017453292f * m_turnSpeed);
            radius = 1.5f * (speed * time / 3.14159f);
            if (dist < radius) {
                if (m_scriptFlags & MOVE_OPT_UNK100) {
                    m_flags = 0;
                    Send("CLOSE ENOUGH");
                    break;
                }
                Brake(a_dt);
                m_isBrakingToTurn = true;
#if FIX_BUGS
                if (m_deceleration == 0.0f) {
                    break;  // braking changes nothing
                }
#endif
            }
        } while (dist < radius);
    }
    MakeTurnY(&matrix, turn);
    MatrixPrepend(&m_matrix, &matrix);
    ScaleAxes(&m_matrix, &scale);
}

template <class T>
static inline void Normalize(T* a_vector) {
    float len = sqrtf(a_vector->x * a_vector->x + a_vector->y * a_vector->y + a_vector->z * a_vector->z);
    if (len == 0.0f) {
        a_vector->x = a_vector->y = a_vector->z = 0.0f;
    } else {
        float inv = 1.0f / len;
        a_vector->x *= inv;
        a_vector->y *= inv;
        a_vector->z *= inv;
    }
}

// 0x80034FF4
void IMoveBiPed::Walk(float a_dt) {
    Matrix matrix = m_matrix;
    if (m_scriptFlags & MOVE_OPT_UNSCALED) {
        TransformRemoveScale((Transform*)&matrix, 0);
    }
    Vector3 pos(matrix.pos);
    MatrixPrepend(&matrix, &m_headingOffset);
    if (!(m_scriptFlags & MOVE_OPT_DIRECTION)) {
        float toX = m_target.x;
        float toY = m_target.y;
        float toZ = m_target.z;
        if (m_scriptFlags & MOVE_OPT_PATH_SEARCH) {
            if (m_isFindingPath) {
                if (m_path.m_path == 0) {
                    return;
                }
                m_isFindingPath = false;
                m_pathIndex = 0;
            }
            if (m_path.m_path != 0 && m_pathIndex >= 0 && m_path.m_path->m_size != 0) {
                Waypoint* waypoint = &GetWaypoints(this)->m_points[(*m_path.m_path)[m_pathIndex] & 0xFFFF];
                toX = waypoint->x;
                toY = waypoint->y;
                toZ = waypoint->z;
            }
        }
        toX -= pos.x;
        toY -= pos.y;
        toZ -= pos.z;
        if (fabsf(toY) < 10.0f) {
            toY = 0.0f;
        }
        float speed = m_speed;
        if (speed < 0.1f) {
            speed = 0.1f;
        }
        float dist = sqrtf(toX * toX + toY * toY + toZ * toZ);
        float reach = 1.1f * (speed * a_dt);
        if (dist <= reach) {
            // Got there: on to the next waypoint, if there's one
            m_flags &= ~MOVE_STATE_TO_TARGET;
            if ((m_scriptFlags & MOVE_OPT_PATH_SEARCH) && m_path.m_path != 0 && m_pathIndex >= 0) {
                m_pathIndex++;
                if (m_pathIndex >= (int)m_path.m_path->m_size) {
                    m_pathIndex = -1;
                    float endZ = m_target.z - toZ;
                    float endY = 0.0f;
                    float endX = m_target.x - toX;
                    if (sqrtf(endX * endX + endY * endY + endZ * endZ) > reach) {
                        m_flags |= MOVE_STATE_TO_TARGET;
                    }
                    GetWaypoints(this)->FreePath(&m_path);
                    m_path.m_path = 0;
                } else {
                    m_flags |= MOVE_STATE_TO_TARGET;
                }
            }
        }
    }
    Vector3 step(matrix.at);
    step *= m_speed;
    step *= a_dt;
    float grip = m_gripMultiplier;
    grip *= m_grip;
    if (grip > 1.0f) {
        grip = 1.0f;
    }
    step *= grip;
    if (!m_isStuck) {
        pos += step;
    } else {
        // Held: it can't move
        if (m_flags & MOVE_STATE_TO_TARGET) {
            m_flags = 0;
            Send("STUCK");
        }
        m_speed = 0.0f;
    }
    m_matrix.pos.x = pos.x;
    m_matrix.pos.y = pos.y;
    m_matrix.pos.z = pos.z;
    if (m_floorFrames != 0) {
        // On the floor, it's pushed a little along its gravity
        if (sqrtf(m_gravity.x * m_gravity.x + m_gravity.y * m_gravity.y + m_gravity.z * m_gravity.z) > 0.001f) {
            Vector3 towardsGravity(m_gravity);
            Normalize(towardsGravity);
            towardsGravity *= 0.01f;
            pos += towardsGravity;
            m_matrix.pos.x = pos.x;
            m_matrix.pos.y = pos.y;
            m_matrix.pos.z = pos.z;
        }
    }
}

// 0x80035774
void IMoveBiPed::Brake(float a_dt) {
    if (m_deceleration < 0.0f) {
        m_speed = 0.0f;
        return;
    }
    m_speed -= m_deceleration * a_dt;
    if (m_speed < 0.0f) {
        m_speed = 0.0f;
    }
}

// 0x800357AC
void IMoveBiPed::BrakeHard(float a_dt) {
    if (m_hardDeceleration < 0.0f) {
        m_speed = 0.0f;
        return;
    }
    m_speed -= m_hardDeceleration * a_dt;
    if (m_speed < 0.0f) {
        m_speed = 0.0f;
    }
}

// 0x800357E4
void IMoveBiPed::Accelerate(float a_dt) {
    if (m_isBrakingToTurn) {
        if (m_flags & MOVE_STATE_TURN_TO_TARGET) {
            return;
        }
        m_isBrakingToTurn = false;
        return;
    }
    float top = m_topSpeed * m_slopeSpeedScale;
    if (m_acceleration < 0.0f) {
        m_speed = top;
        return;
    }
    m_speed += m_acceleration * a_dt;
    if (m_speed > top) {
        m_speed = top;
    }
}

// 0x8003584C
void IMoveBiPed::ApplyMovement(float a_dt) {
    float posX = m_matrix.pos.x;
    float posY = m_matrix.pos.y;
    float posZ = m_matrix.pos.z;
    Matrix rotation = IComponent::m_owner->m_frame->modelling;
    rotation.pos.x = 0.0f;
    rotation.pos.y = 0.0f;
    rotation.pos.z = 0.0f;
    MoveAlongAxes(&rotation, &m_momentum);
    MoveAlongAxes(&rotation, &m_impulse);
    m_momentum.y = 0.0f;
    m_velocity.y += m_impulse.y;
    m_impulse.y = 0.0f;
    MatrixInvert(&rotation);
    MoveAlongAxes(&rotation, &m_momentum);
    MoveAlongAxes(&rotation, &m_impulse);
    // The floor's grip takes some of its velocity
    float grip = m_gripMultiplier;
    grip *= m_grip;
    if (grip > 1.0f) {
        grip = 1.0f;
    }
    float slip = 1.0f - grip;
    m_momentum.x *= slip;
    m_momentum.y *= slip;
    m_momentum.z *= slip;
    if (a_dt > 0.001f) {
        posX += m_momentum.x;
        posY += m_momentum.y;
        posZ += m_momentum.z;
        m_momentum.x = posX;
        m_momentum.y = posY;
        m_momentum.z = posZ;
        m_momentum.x -= m_position.x;
        m_momentum.y -= m_position.y;
        m_momentum.z -= m_position.z;
    }
    Vector3 push(m_impulse);
    push *= a_dt;
    posX += push.x;
    posY += push.y;
    posZ += push.z;
    m_matrix.pos.x = posX;
    m_matrix.pos.y = posY;
    m_matrix.pos.z = posZ;
    ApplyRootMotion();
    ICollide* collide = IComponent::m_owner->m_collide;
    m_squareUpTime += a_dt;
    if (m_squareUpTime > 5.0f) {
        // Every few seconds, squares its axes up again
        m_squareUpTime -= 5.0f;
        Vector3 scale;
        MatrixGetScale(&m_matrix, &scale);
        TransformRemoveScale((Transform*)&m_matrix, 0);
        Vector3 at(m_matrix.at);
        Vector3 up(m_matrix.up);
        Normalize(at);
        Normalize(up);
        Vector3 right(up.y * at.z - up.z * at.y, up.z * at.x - up.x * at.z, up.x * at.y - up.y * at.x);
        m_matrix.right.x = right.x;
        m_matrix.right.y = right.y;
        m_matrix.right.z = right.z;
        m_matrix.up.x = at.y * right.z - at.z * right.y;
        m_matrix.up.y = at.z * right.x - at.x * right.z;
        m_matrix.up.z = at.x * right.y - at.y * right.x;
        m_matrix.at.x = at.x;
        m_matrix.at.y = at.y;
        m_matrix.at.z = at.z;
        ScaleAxes(&m_matrix, &scale);
    }
    if (collide != 0) {
        Vector3 pos(m_matrix.pos);
        if (m_wasMovedBy || pos.x != m_position.x || pos.y != m_position.y || pos.z != m_position.z) {
            collide->Move(&m_matrix, true, false);
        } else {
            // It hasn't moved, so there's nothing to collide with
            m_isVelocityValid = false;
            PlaceObject(IComponent::m_owner, &m_matrix);
        }
    } else {
        PlaceObject(IComponent::m_owner, &m_matrix);
    }
    Vector3 last(IComponent::m_owner->m_frame->modelling.pos);
    m_pendingMove.x = m_matrix.pos.x;
    m_pendingMove.y = m_matrix.pos.y;
    m_pendingMove.z = m_matrix.pos.z;
    m_pendingMove.x -= last.x;
    m_pendingMove.y -= last.y;
    m_pendingMove.z -= last.z;
}

// 0x80036088
void IMoveBiPed::ApplyRootMotion() {
    float posX = m_matrix.pos.x;
    float posY = m_matrix.pos.y;
    float posZ = m_matrix.pos.z;
    IAnimate* animate = IComponent::m_owner->m_animate;
    if (m_scriptFlags & MOVE_OPT_ROOT_MOVE) {
        if (animate != 0) {
            posX -= m_rootMove.x;
            posY -= m_rootMove.y;
            posZ -= m_rootMove.z;
            animate->ApplyPose();
            if (m_rootSkipCount < 2) {
                m_rootMove.x = animate->AnimBlender::m_rootPos.x;
                m_rootMove.y = animate->AnimBlender::m_rootPos.y;
                m_rootMove.z = animate->AnimBlender::m_rootPos.z;
            }
            Matrix rotation = m_matrix;
            rotation.pos.x = 0.0f;
            rotation.pos.y = 0.0f;
            rotation.pos.z = 0.0f;
            float moveX = rotation.pos.x + (m_rootMove.x * rotation.right.x + m_rootMove.y * rotation.up.x +
                                            m_rootMove.z * rotation.at.x);
            float moveY = rotation.pos.y + (m_rootMove.x * rotation.right.y + m_rootMove.y * rotation.up.y +
                                            m_rootMove.z * rotation.at.y);
            float moveZ = rotation.pos.z + (m_rootMove.x * rotation.right.z + m_rootMove.y * rotation.up.z +
                                            m_rootMove.z * rotation.at.z);
            m_rootMove.x = moveX;
            m_rootMove.y = moveY;
            m_rootMove.z = moveZ;
            if (m_rootSkipCount == 0) {
                posX += m_rootMove.x;
                posY += m_rootMove.y;
                posZ += m_rootMove.z;
            } else {
                m_rootSkipCount--;
            }
            m_isRootMoveCleared = false;
        }
    } else if (animate != 0) {
        m_rootMove.x = animate->AnimBlender::m_rootPos.x;
        m_rootMove.y = animate->AnimBlender::m_rootPos.y;
        m_rootMove.z = animate->AnimBlender::m_rootPos.z;
    }
    if ((m_scriptFlags & MOVE_OPT_ROOT_TURN) && (animate = IComponent::m_owner->m_animate) != 0 &&
        (animate->AnimBlender::m_rootFlags & ROOT_UNTURNED)) {
        animate->ApplyPose();
        ClearedMatrix turn;
        m_rootTurn.imag.x = animate->AnimBlender::m_rootRotX;
        m_rootTurn.imag.y = animate->AnimBlender::m_rootRotY;
        m_rootTurn.imag.z = animate->AnimBlender::m_rootRotZ;
        m_rootTurn.real = animate->AnimBlender::m_rootRotW;
        MatrixFromQuat(&turn, &m_rootTurn);
        m_matrix.pos.x = 0.0f;
        m_matrix.pos.y = 0.0f;
        m_matrix.pos.z = 0.0f;
        MatrixPrepend(&m_matrix, &turn);
    }
    m_matrix.pos.x = posX;
    m_matrix.pos.y = posY;
    m_matrix.pos.z = posZ;
}

// The angle between two unit vectors
static inline float GetAngle(const Vector3& a_first, const Vector3& a_second) {
    float cosine = a_first.x * a_second.x + a_first.y * a_second.y + a_first.z * a_second.z;
    if (cosine > 1.0f) {
        cosine = 1.0f;
    }
#if AVOID_UB
    // rounding can take it below -1 too, where acos has no answer
    if (cosine < -1.0f) {
        cosine = -1.0f;
    }
#endif
    return acos(cosine);
}

static inline float GetSurfaceGrip(const CollisionMaterial* a_surface) {
    return a_surface->m_friction;
}

// 0x80036360
void IMoveBiPed::UpdateFloor(float a_dt) {
    m_slopeSpeedScale = 1.0f;
    m_floorNormalY = 1.0f;
    m_isStuck = false;
    if (m_floorFrames > 0) {
        m_floorFrames--;
    }
    ICollide* part;
    GameObject* owner = IComponent::m_owner;
    part = owner->m_collide;
    if (part != 0 && part->m_isInWorld && owner->m_isLoaded) {
        CollisionObject* object = part->m_object;
        bool squashed = false;
        CollisionObject* floor = object->m_ground;
        if (object->m_moveMode == MOVE_STEP && HasFlag(object, COLLISION_STEPPED)) {
            squashed = true;
        }
        bool falls = true;
        // Whether it's moving along its gravity
        bool along = false;
        Vector3 gravityDir(m_gravity);
        float gravityLength = sqrtf(gravityDir.LengthSquared());
        if (gravityLength > 0.001f) {
            gravityDir *= 1.0f / gravityLength;
            Vector3 velocityDir(m_velocity);
            float velocityLength = sqrtf(velocityDir.LengthSquared());
            if (velocityLength > 0.001f) {
                velocityDir *= 1.0f / velocityLength;
                if (gravityDir.x * velocityDir.x + gravityDir.y * velocityDir.y +
                    gravityDir.z * velocityDir.z > -0.01f) {
                    along = true;
                }
            }
        }
        if (floor != 0 && along) {
            bool landed = true;
            Vector3 normal(object->m_groundNormal);
            int index = object->m_groundTriangle;
            Normalize(normal);
            CollisionPolygon poly;
            if (floor->GetPolygon(index, &poly)) {
                m_floorTint.m_red = poly.m_color.m_bytes[0] / 255.0f;
                m_floorTint.m_green = poly.m_color.m_bytes[1] / 255.0f;
                m_floorTint.m_blue = poly.m_color.m_bytes[2] / 255.0f;
                m_floorTint.m_alpha = poly.m_color.m_bytes[3] / 255.0f;
                CollisionMaterial* surface =
                    IComponent::m_owner->m_world->m_collisionWorld->FindMaterial(poly.m_material);
                if (surface != 0) {
                    if (fabsf(GetSurfaceGrip(surface) - m_grip) > 0.01f) {
                        SetGrip(surface->m_friction);
                    }
                } else {
                    SetGrip(1.0f);
                }
            }
            // How steep the floor is
            Vector3 down(m_gravity);
            Normalize(down);
            Vector3 up(-down.x, -down.y, -down.z);
            float slope = GetAngle(up, normal);
            Matrix rotation = IComponent::m_owner->m_frame->modelling;
            rotation.pos.x = 0.0f;
            rotation.pos.y = 0.0f;
            rotation.pos.z = 0.0f;
            MatrixPrepend(&rotation, &m_headingOffset);
            MatrixInvert(&rotation);
            Vector3 localNormal(normal);
            TransformPoint(localNormal, rotation);
            m_floorNormalY = normal.y;
            float localY = localNormal.y;
            if (localY > 1.0f) {
                localY = 1.0f;
            }
            if (localY < 0.96f && localY > 0.5f) {
                // Walking up a slope slows it
                localNormal.x = 0.0f;
                float len = sqrtf(localNormal.LengthSquared());
                if (len > 0.001f) {
                    if (len == 0.0f) {
                        localNormal.x = localNormal.y = localNormal.z = 0.0f;
                    }
                    localNormal *= 1.0f / len;
                    if (localNormal.z < 0.0f) {
                        m_slopeSpeedScale = 0.9f * localNormal.z + 1.0f;
                    }
                }
            }
            if (slope > m_maxSlope && !squashed) {
                // Too steep to stand on
                landed = false;
                m_momentum.x = 0.0f;
                m_momentum.y = 0.0f;
                m_momentum.z = 0.0f;
                RwMatrixTag* ltm = &(IComponent::m_owner->m_frame->modelling);
                if (ltm->at.x * normal.x + ltm->at.y * normal.y + ltm->at.z * normal.z < 0.0f) {
                    m_isStuck = true;
                }
            } else if (GetTotalGrip() < 1.0f) {
                // Slides down it
                normal.y = 0.0f;
                Vector3 push(normal);
                push *= a_dt * sqrtf(m_gravity.x * m_gravity.x + m_gravity.y * m_gravity.y + m_gravity.z * m_gravity.z);
                push *= 0.25f * a_dt;
                m_momentum.x += push.x;
                m_momentum.y += push.y;
                m_momentum.z += push.z;
            }
            if (landed) {
                m_velocity = m_gravity;
                m_velocity.x *= a_dt;
                m_velocity.y *= a_dt;
                m_velocity.z *= a_dt;
                m_velocity.x *= 0.00999999f;
                m_velocity.y *= 0.00999999f;
                m_velocity.z *= 0.00999999f;
                // Its impulse wears off
                float strength = sqrtf(m_impulse.x * m_impulse.x + m_impulse.y * m_impulse.y +
                                       m_impulse.z * m_impulse.z);
                float drag = m_impulseDrag * a_dt;
                if (strength > drag) {
                    Normalize(&m_impulse);
                    strength -= drag;
                    m_impulse.x *= strength;
                    m_impulse.y *= strength;
                    m_impulse.z *= strength;
                } else {
                    m_impulse.x = 0.0f;
                    m_impulse.y = 0.0f;
                    m_impulse.z = 0.0f;
                }
                if (m_isGravityEnabled) {
                    falls = false;
                }
                m_floorFrames = 3;
            }
        }
        if (falls && m_isGravityEnabled) {
            // Falls
            Vector3 grav(m_gravity);
            grav *= a_dt;
            m_velocity.x += grav.x;
            m_velocity.y += grav.y;
            m_velocity.z += grav.z;
            Vector3 pos(m_matrix.pos);
            Vector3 by(m_velocity);
            by *= a_dt;
            pos += by;
            m_matrix.pos.x = pos.x;
            m_matrix.pos.y = pos.y;
            m_matrix.pos.z = pos.z;
        }
    }
}

// 0x800371E0
void IMoveBiPed::UpdateFloorTint(float a_dt) {
    if (!m_useFloorTint) {
        return;
    }
    if (m_floorFrames == 0) {
        if (m_floorTintTime == 0.0f) {
            // Looks at the floor's tint every half second
            GameObject* owner = IComponent::m_owner;
            if (owner->m_zoneCount != 0) {
                CollisionObject* zoneCollision = owner->m_zones[0]->m_collision;
                if (zoneCollision != 0) {
                    Vector3 down(m_position);
                    down.y -= 4.0f;
                    CollisionHit hit;
                    CollisionPolygon poly;
                    if (zoneCollision->CastSegment((const Vector3*)&m_position, &down, &hit) &&
                        zoneCollision->GetPolygon(hit.m_triangle, &poly)) {
                        m_floorTint.m_red = poly.m_color.m_bytes[0] / 255.0f;
                        m_floorTint.m_green = poly.m_color.m_bytes[1] / 255.0f;
                        m_floorTint.m_blue = poly.m_color.m_bytes[2] / 255.0f;
                        m_floorTint.m_alpha = poly.m_color.m_bytes[3] / 255.0f;
                    }
                }
            }
            m_floorTintTime = 0.5f;
        } else {
            m_floorTintTime -= a_dt;
            if (m_floorTintTime <= 0.0f) {
                m_floorTintTime = 0.0f;
            }
        }
    }
    unsigned char color[4];
    UpdateTint(color);
    IComponent::m_owner->SetTint(true, color);
}

// How much of the normal to take off an impulse for it to bounce off a wall
static inline float GetBounce(const Vector3& a_direction, const Vector3& a_normal, float a_strength) {
    float dot = a_direction.x * a_normal.x + a_direction.y * a_normal.y + a_direction.z * a_normal.z;
    dot = 2.0f * dot;
    return dot * a_strength;
}

// 0x80037388
void IMoveBiPed::UpdatePushes(float a_dt) {
    m_isBlocked = false;
    m_actualVelocity.x = 0.0f;
    m_actualVelocity.y = 0.0f;
    m_actualVelocity.z = 0.0f;
    m_wantedVelocity.x = 0.0f;
    m_wantedVelocity.y = 0.0f;
    m_wantedVelocity.z = 0.0f;
    m_pushVelocity.x = 0.0f;
    m_pushVelocity.y = 0.0f;
    m_pushVelocity.z = 0.0f;
    ICollide* part;
    CollisionObject* object;
    if (m_lastDt > 0.001f &&
        (part = IComponent::m_owner->m_collide) != 0 &&
        HasFlag(object = part->m_object, COLLISION_PUSHED)) {
        // Something pushed it: works out the push, and may add an impulse along it
        object->m_moveFlags &= ~COLLISION_PUSHED;
        Vector3 offset(IComponent::m_owner->m_frame->modelling.pos);
        offset.x -= m_position.x;
        offset.y -= m_position.y;
        offset.z -= m_position.z;
        offset.y = 0.0f;
        float moved = sqrtf(offset.LengthSquared());
        if (moved > 0.01f) {
            offset = IComponent::m_owner->m_frame->modelling.pos;
            Vector3 back(m_position.x - offset.x, m_position.y - offset.y, m_position.z - offset.z);
            m_pushVelocity.x = back.x;
            m_pushVelocity.y = back.y;
            m_pushVelocity.z = back.z;
            m_pushVelocity.y = 0.0f;
            float scale = 1.0f / m_lastDt;
            m_pushVelocity.x *= scale;
            m_pushVelocity.y *= scale;
            m_pushVelocity.z *= scale;
            if (m_pushAwayImpulse.x > 0.0f && moved / m_lastDt > m_pushAwayImpulse.x) {
                offset = m_pushVelocity;
                float speed = sqrtf(offset.LengthSquared());
                Normalize(offset);
                offset *= m_pushAwayImpulse.y;
                offset.y = m_pushAwayImpulse.z;
                offset *= speed;
                ApplyPhysicsImpulse(&offset);
            }
        }
    }
    if (!m_isVelocityValid) {
        m_isVelocityValid = true;
        return;
    }
    if (m_lastDt > 0.001f) {
        m_wantedVelocity = m_momentum;
        Matrix rotation = IComponent::m_owner->m_frame->modelling;
        rotation.pos.x = 0.0f;
        rotation.pos.y = 0.0f;
        rotation.pos.z = 0.0f;
        MoveAlongAxes(&rotation, &m_wantedVelocity);
        m_wantedVelocity.y = 0.0f;
        MatrixInvert(&rotation);
        MoveAlongAxes(&rotation, &m_wantedVelocity);
        float scale = 1.0f / m_lastDt;
        m_wantedVelocity.x *= scale;
        m_wantedVelocity.y *= scale;
        m_wantedVelocity.z *= scale;
        ICollide* part = IComponent::m_owner->m_collide;
        if (part != 0) {
            // How the collision moved it, and whether it's standing on what it hit
            CollisionObject* object = part->m_object;
            m_actualVelocity.x = object->m_movement.x;
            m_actualVelocity.y = object->m_movement.y;
            m_actualVelocity.z = object->m_movement.z;
            Vector3 away(m_matrix.pos);
            away -= object->m_center;
            Matrix awayRotation = IComponent::m_owner->m_frame->modelling;
            awayRotation.pos.x = 0.0f;
            awayRotation.pos.y = 0.0f;
            awayRotation.pos.z = 0.0f;
            MoveAlongAxes(&awayRotation, &away);
            away.y = 0.0f;
            MatrixInvert(&awayRotation);
            MoveAlongAxes(&awayRotation, &away);
            float len = sqrtf(away.LengthSquared());
            if (len > 0.01f) {
                away *= 1.0f / len;
                RwMatrixTag* ltm = &(IComponent::m_owner->m_frame->modelling);
                if (away.x * ltm->at.x + away.y * ltm->at.y + away.z * ltm->at.z > m_blockedCos) {
                    m_isBlocked = true;
                    m_momentum.x = 0.0f;
                    m_momentum.y = 0.0f;
                    m_momentum.z = 0.0f;
                }
                float strength = sqrtf(m_impulse.x * m_impulse.x + m_impulse.y * m_impulse.y +
                                       m_impulse.z * m_impulse.z);
                if (strength > 0.001f) {
                    // Its impulse bounces off what it hit
                    Vector3 direction(m_impulse);
                    Normalize(direction);
                    Vector3 bounced(away);
                    bounced *= GetBounce(direction, away, strength);
                    m_impulse.x -= bounced.x;
                    m_impulse.y -= bounced.y;
                    m_impulse.z -= bounced.z;
                    float bounce = m_impulseBounce;
                    m_impulse.x *= bounce;
                    m_impulse.y *= bounce;
                    m_impulse.z *= bounce;
                }
            }
        }
        m_actualVelocity.x /= m_lastDt;
        m_actualVelocity.y /= m_lastDt;
        m_actualVelocity.z /= m_lastDt;
    }
    m_lastDt = a_dt;
}

// 0x800380A8
void IMoveBiPed::FindPath(const Vector3* a_target) {
    GameObject* owner = IComponent::m_owner;
    if (GetWaypoints(this) == 0) {
        return;
    }
    Zone* room = 0;
    if (owner->m_zoneCount > 0) {
        room = owner->m_zones[0];
    }
    unsigned int goal = owner->m_world->m_waypoints->FindNearestWaypoint(a_target, 0, -1, true);
    if (goal == m_targetWaypoint && m_path.m_path != 0 && m_pathIndex >= 0 && m_path.m_path->m_size != 0) {
        return;
    }
    m_targetWaypoint = goal;
    // Starts from where it is on its path (or the waypoint nearest it)
    unsigned int start = -1;
    if (m_path.m_path != 0 && m_pathIndex >= 0 && m_path.m_path->m_size != 0) {
        start = (*m_path.m_path)[m_pathIndex];
    }
    if (m_isFindingPath && m_path.m_path == 0) {
        GetWaypoints(this)->DequeuePath(&m_path);
    }
    if (m_path.m_path != 0) {
        GetWaypoints(this)->FreePath(&m_path);
        m_path.m_path = 0;
    }
    RwMatrixTag* frameMatrix = &(IComponent::m_owner->m_frame->modelling);
    Vector3 pos;
    pos.x = frameMatrix->pos.x;
    pos.y = frameMatrix->pos.y;
    pos.z = frameMatrix->pos.z;
    start = start == -1 ? GetWaypoints(this)->FindNearestWaypoint(&pos, room, -1, true) : start;
    m_isFindingPath = true;
    m_path.m_to = m_targetWaypoint;
    m_pathIndex = -1;
    if (start != -1) {
        m_path.m_from = start;
        GetWaypoints(this)->QueuePath(&m_path, false);
    }
}

// Named after their script functions (real); the gmf prefix is made up

// 0x80038268
// IMoveBiPedSetTarget(point)
int gmfIMoveBiPedSetTarget(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 3)) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, target, 0);
        GetBiPed(object)->SetTarget(target);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80038334
// IMoveBiPedSetTargetDirection(direction)
int gmfIMoveBiPedSetTargetDirection(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 3)) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, target, 0);
        GetBiPed(object)->SetTarget(target);
        GetBiPed(object)->AddScriptFlags(MOVE_OPT_DIRECTION);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80038418
// IMoveBiPedSetTargetWaypoint(name)
int gmfIMoveBiPedSetTargetWaypoint(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 3)) {
        if (a_thread->ParamType(0) != GM_STRING) {
            return GM_EXCEPTION;
        }
        gmStringObject* nameString = (gmStringObject*)GM_OBJECT(a_thread->ParamRef(0));
        WaypointGraph* waypoints = object->m_world->m_waypoints;
        const char* name = nameString->GetString();
        if (waypoints != 0) {
            unsigned int index = waypoints->FindWaypoint(name);
            if (index != 0xFFFFFFFF) {
                Waypoint* waypoint = &object->m_world->m_waypoints->m_points[index & 0xFFFF];
                Vector3 target;
                target.x = waypoint->x;
                target.y = waypoint->y;
                target.z = waypoint->z;
                GetBiPed(object)->SetTarget(&target);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80038520
// IMoveBiPedSetTargetNear(point, distance = 0): targets the spot that far from the point, towards
// the object
int gmfIMoveBiPedSetTargetNear(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 3)) {
        GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, point, 0);
        float dist = a_thread->ParamFloat(1, 0.0f);
        Vector3 offset(object->m_frame->modelling.pos);
        offset -= *point;
        float length = sqrtf(offset.LengthSquared());
        if (length == 0.0f) {
            offset.x = offset.y = offset.z = 0.0f;
        } else {
            offset *= 1.0f / length;
        }
        offset *= dist;
        offset += *point;
        GetBiPed(object)->SetTarget(&offset);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80038804
// IMoveBiPedSetTargetInFront(object, distance = 0): targets the spot that far in front of the other
// object
int gmfIMoveBiPedSetTargetInFront(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 3)) {
        float dist = a_thread->ParamFloat(1, 0.0f);
        GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, other, 0);
        RwMatrixTag* frameMatrix = &other->m_frame->modelling;
        Vector3 target(frameMatrix->pos);
        Vector3 ahead(frameMatrix->at);
        ahead *= dist;
        target += ahead;
        GetBiPed(object)->SetTarget(&target);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003898C
// IMoveBiPedMoveToTarget(topSpeed = -1): walks to the target (signalling "MOVETOTARGET")
int gmfIMoveBiPedMoveToTarget(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 3)) {
        GetBiPed(object)->ClearScriptFlags(MOVE_OPT_STOP_AT_TARGET);
        GetBiPed(object)->SetFlags(MOVE_STATE_TO_TARGET);
        float speed = a_thread->ParamFloat(0, -1.0f);
        if (speed > 0.0f) {
            GetBiPed(object)->SetTopSpeed(speed);
        }
        GetBiPed(object)->Send("MOVETOTARGET");
        a_thread->PushUser(GetBiPed(object)->GetUserObject());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80038B1C
// IMoveBiPedMoveToTargetAndStop(topSpeed = -1): walks to the target and stops there
int gmfIMoveBiPedMoveToTargetAndStop(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 3)) {
        GetBiPed(object)->AddScriptFlags(MOVE_OPT_STOP_AT_TARGET);
        GetBiPed(object)->SetFlags(MOVE_STATE_TO_TARGET);
        float speed = a_thread->ParamFloat(0, -1.0f);
        if (speed > 0.0f) {
            GetBiPed(object)->SetTopSpeed(speed);
        }
        GetBiPed(object)->Send("MOVETOTARGETANDSTOP");
        a_thread->PushUser(GetBiPed(object)->GetUserObject());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80038CAC
// IMoveBiPedTurnToTarget()
int gmfIMoveBiPedTurnToTarget(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 3)) {
        GetBiPed(object)->SetFlags(MOVE_STATE_TURN_TO_TARGET);
        GetBiPed(object)->Send("TURNTOTARGET");
        a_thread->PushUser(GetBiPed(object)->GetUserObject());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80038D9C
// IMoveBiPedStopped(): whether it's stopped
int gmfIMoveBiPedStopped(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 3) && GetBiPed(object)->GetFlags() == 0) {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// 0x80038E54
// IMoveBiPedSetGripMultiplier(multiplier = 1)
int gmfIMoveBiPedSetGripMultiplier(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 3)) {
        float multiplier = a_thread->ParamFloat(0, 1.0f);
        GetBiPed(object)->SetGripMultiplier(multiplier);
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80038F74
// IMoveBiPedSetPushAwayImpulseOnPush(minSpeed, forward, up)
int gmfIMoveBiPedSetPushAwayImpulseOnPush(gmThread* a_thread) {
    GM_CHECK_FLOAT_PARAM(minSpeed, 0);
    GM_CHECK_FLOAT_PARAM(forward, 1);
    GM_CHECK_FLOAT_PARAM(up, 2);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 3)) {
        GetBiPed(object)->SetPushAwayImpulseOnPush(minSpeed, forward, up);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003912C
// IMoveBiPedApplyPhysicsImpulseObject(name, strength): pushes it away from the named object
int gmfIMoveBiPedApplyPhysicsImpulseObject(gmThread* a_thread) {
    GM_CHECK_FLOAT_PARAM(strength, 1);
    GM_CHECK_STRING_PARAM(name, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    //! @bug: reads object->m_world before checking the object for NULL. Nothing uses this: only
    //! players that exist call it
#if FIX_BUGS
    GameObject* from = object != 0 ? object->m_world->FindObject(name) : 0;
#else
    GameObject* from = object->m_world->FindObject(name);
#endif
    if (object != 0 && from != 0 && HasMovePart(object, 3)) {
        Vector3 fromPos(from->m_frame->modelling.pos);
        Vector3 away(object->m_frame->modelling.pos);
        away -= fromPos;
        if (sqrtf(away.LengthSquared()) > 0.001f) {
            Normalize(away);
            away *= strength;
            GetBiPed(object)->ApplyPhysicsImpulse(&away);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800394F4
// IMoveBiPedApplyPhysicsImpulse(impulse)
int gmfIMoveBiPedApplyPhysicsImpulse(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 3)) {
        GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, impulse, 0);
        GetBiPed(object)->ApplyPhysicsImpulse(impulse);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800395C0
// IMoveBiPedStopPhysics(): stops it, and returns the velocity it had
int gmfIMoveBiPedStopPhysics(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 3)) {
        float total[3];
        Vector3* impulse = GetBiPed(object)->GetImpulse();
        total[0] = impulse->x;
        total[1] = impulse->y;
        total[2] = impulse->z;
        RwV3d* velocity = GetBiPed(object)->GetVelocity();
        total[0] += velocity->x;
        total[1] += velocity->y;
        total[2] += velocity->z;
        gmVector3_Push(a_thread, total);
        GetBiPed(object)->StopPhysics();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800396C4
// IMoveBiPedSetGravityVector(gravity)
int gmfIMoveBiPedSetGravityVector(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 3)) {
        GM_CHECK_USER_PARAM(RwV3d*, GM_VECTOR3, gravity, 0);
        GetBiPed(object)->SetGravityVector(gravity);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003977C
// IMoveBiPedSetTopSpeed(speed)
int gmfIMoveBiPedSetTopSpeed(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 3)) {
        GM_CHECK_FLOAT_PARAM(speed, 0);
        GetBiPed(object)->SetTopSpeed(speed);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// StopPath, through the object's own world
static inline void StopPathOf(GameObject* a_object) {
    if (GetBiPed(a_object)->m_isFindingPath && GetBiPed(a_object)->m_path.m_path == 0) {
        a_object->m_world->m_waypoints->DequeuePath(&GetBiPed(a_object)->m_path);
    }
    if (GetBiPed(a_object)->m_path.m_path != 0) {
        a_object->m_world->m_waypoints->FreePath(&GetBiPed(a_object)->m_path);
        GetBiPed(a_object)->m_path.m_path = 0;
    }
}

// 0x80039864
// IMoveBiPedEnablePathSearching(on)
int gmfIMoveBiPedEnablePathSearching(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 3)) {
        GM_CHECK_INT_PARAM(on, 0);
        if (on != 0) {
            //! @bug: drops all the other flags where it should add MOVE_OPT_PATH_SEARCH ("off" clears only
            //! that one). Nothing uses this: no script calls it
#if FIX_BUGS
            GetBiPed(object)->AddScriptFlags(MOVE_OPT_PATH_SEARCH);
#else
            GetBiPed(object)->SetScriptFlags(MOVE_OPT_PATH_SEARCH);
#endif
        } else {
            GetBiPed(object)->ClearScriptFlags(MOVE_OPT_PATH_SEARCH);
        }
        StopPathOf(object);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80039994
// IMoveBiPedStop(now): stops walking, at once if now isn't 0
int gmfIMoveBiPedStop(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 3)) {
        GM_CHECK_INT_PARAM(now, 0);
        GetBiPed(object)->SetFlags(0);
        if (now != 0) {
            GetBiPed(object)->SetSpeed(0.0f);
        }
        StopPathOf(object);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80039AC0
// IMoveBiPedSetTintMultiplier(red = 255, green = 255, blue = 255, alpha = 255)
int gmfIMoveBiPedSetTintMultiplier(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 3)) {
        int red = a_thread->ParamInt(0, 0xFF);
        int green = a_thread->ParamInt(1, 0xFF);
        int blue = a_thread->ParamInt(2, 0xFF);
        int alpha = a_thread->ParamInt(3, 0xFF);
        IMoveBiPed* biped = GetBiPed(object);
        biped->m_tintMultiplier[0] = red;
        biped->m_tintMultiplier[1] = green;
        biped->m_tintMultiplier[2] = blue;
        biped->m_tintMultiplier[3] = alpha;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry s_IMoveBiPedLib[] = {
    {"IMoveBiPedSetTarget", gmfIMoveBiPedSetTarget},
    {"IMoveBiPedSetTargetDirection", gmfIMoveBiPedSetTargetDirection},
    {"IMoveBiPedSetTargetWaypoint", gmfIMoveBiPedSetTargetWaypoint},
    {"IMoveBiPedSetTargetNear", gmfIMoveBiPedSetTargetNear},
    {"IMoveBiPedSetTargetInFront", gmfIMoveBiPedSetTargetInFront},
    {"IMoveBiPedMoveToTarget", gmfIMoveBiPedMoveToTarget},
    {"IMoveBiPedMoveToTargetAndStop", gmfIMoveBiPedMoveToTargetAndStop},
    {"IMoveBiPedTurnToTarget", gmfIMoveBiPedTurnToTarget},
    {"IMoveBiPedStopped", gmfIMoveBiPedStopped},
    {"IMoveBiPedSetGripMultiplier", gmfIMoveBiPedSetGripMultiplier},
    {"IMoveBiPedSetPushAwayImpulseOnPush", gmfIMoveBiPedSetPushAwayImpulseOnPush},
    {"IMoveBiPedApplyPhysicsImpulseObject", gmfIMoveBiPedApplyPhysicsImpulseObject},
    {"IMoveBiPedApplyPhysicsImpulse", gmfIMoveBiPedApplyPhysicsImpulse},
    {"IMoveBiPedStopPhysics", gmfIMoveBiPedStopPhysics},
    {"IMoveBiPedSetGravityVector", gmfIMoveBiPedSetGravityVector},
    {"IMoveBiPedSetTopSpeed", gmfIMoveBiPedSetTopSpeed},
    {"IMoveBiPedEnablePathSearching", gmfIMoveBiPedEnablePathSearching},
    {"IMoveBiPedStop", gmfIMoveBiPedStop},
    {"IMoveBiPedSetTintMultiplier", gmfIMoveBiPedSetTintMultiplier},
};

// 0x80039C38
void BindIMoveBiPedLib(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, s_IMoveBiPedLib, ARRAY_SIZE(s_IMoveBiPedLib));
}
