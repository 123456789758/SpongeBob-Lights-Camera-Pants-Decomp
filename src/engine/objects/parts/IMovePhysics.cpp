// The file name is made up (the original's isn't known).
// The physics movement part: it spins the object, moves it with a velocity and an acceleration,
// bounces it off what it hits, follows the animation's root motion, and turns it to a rotation or
// to look at a point. Then its script functions.
// The gmf functions' names are real (scripts); the other names are made up, and the functions whose
// purpose is unknown keep their address names.
#include "engine/objects/parts/IMovePhysics.h"
#include "engine/objects/parts/MoveHelpers.h"
#include "engine/macros.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/physics/CollisionObject.h"
#include "engine/physics/Transform.h"
#include "engine/memory/EngineHeap.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "engine/math/VectorSet.h"
#include <math.h>
#include <new>

inline Vector3::Vector3() {}

extern gmType GM_VECTOR3;

extern "C" {
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
}
// Invert, orthonormalise (giving the axes' scales), get the scales, and rotate by another matrix
void TransformInvertRigid(Transform* a_matrix);
void TransformRemoveScale(Transform* a_matrix, Vector3* a_scale);
void MatrixGetScale(const RwMatrixTag* a_matrix, Vector3* a_scale);
void MatrixPrepend(RwMatrixTag* a_matrix, const RwMatrixTag* a_rotation);

static inline float GetRwLengthSq(const RwV3d& a_vector) {
    return a_vector.z * a_vector.z + a_vector.x * a_vector.x + a_vector.y * a_vector.y;
}

// What the object's data gives the part
struct IMovePhysicsData {
    /* 0x00 */ int m_kind;
    /* 0x04 */ bool m_isSpinRandom;  // up to m_spin on each axis
    /* 0x05 */ bool m_startsTurned;  // turned randomly
    /* 0x06 */ unsigned char m_bounces;
    /* 0x08 */ float m_bounceLoss;
    /* 0x0C */ float m_bounceSpeedLost;
    /* 0x10 */ Vector3 m_spin;
    /* 0x1C */ Vector3 m_velocity;
    /* 0x28 */ Vector3 m_acceleration;
    /* 0x34 */ IMoveUpdateData m_update;
};

// 0x8003CB24
IMove* CreateIMovePhysics(GameObject* a_object, PartData* a_data) {
    IMovePhysics* part = new (MemAlloc(sizeof(IMovePhysics), 0)) IMovePhysics;
    part->SetOwner(a_object);
    if (a_data != 0) {
        IMovePhysicsData* data = reinterpret_cast<IMovePhysicsData*>(a_data);
        if (data->m_startsTurned) {
            // Turned randomly about each axis it spins about
            Matrix matrix;
            CopyMatrix(matrix, a_object->m_frame->modelling);
            if (fabsf(data->m_spin.x) >= 0.1f) {
                TurnAboutX(matrix, RandRange(0.0f, 6.2831855f));
            }
            if (fabsf(data->m_spin.y) >= 0.1f) {
                TurnAboutY(matrix, RandRange(0.0f, 6.2831855f));
            }
            if (fabsf(data->m_spin.z) >= 0.1f) {
                TurnAboutZ(matrix, RandRange(0.0f, 6.2831855f));
            }
            RwFrameTransform(a_object->m_frame, &matrix, 0);
        }
        if (data->m_isSpinRandom) {
            Vector3 spin;
            spin.x = RandRange(-data->m_spin.x, data->m_spin.x);
            spin.y = RandRange(-data->m_spin.y, data->m_spin.y);
            spin.z = RandRange(-data->m_spin.z, data->m_spin.z);
            part->SetSpin(0.0f, &spin);
        } else {
            part->SetSpin(0.0f, &data->m_spin);
        }
        part->SetVelocity(0.0f, &data->m_velocity);
        part->SetAcceleration(&data->m_acceleration);
        part->SetUpdateData(&data->m_update);
        part->m_bounceLoss = data->m_bounceLoss;
        part->m_bounces = data->m_bounces;
        part->m_bounceSpeedLost = data->m_bounceSpeedLost;
    }
    return part;
}

// 0x8003D0B4
void IMovePhysics::Release() {
    IMove::Release();
}

// Mixes in the other vector; a_weight is how much of the first stays
static inline void BlendVector(Vector3& a_vector, const Vector3& a_other, float a_weight) {
    a_vector.x = a_weight * (a_vector.x - a_other.x) + a_other.x;
    a_vector.y = a_weight * (a_vector.y - a_other.y) + a_other.y;
    a_vector.z = a_weight * (a_vector.z - a_other.z) + a_other.z;
}

// VectorSet.h's SetScaled goes through SetVector, which changes the code here
static inline void ScaleInto(Vector3& a_out, const Vector3& a_vector, float a_scale) {
    a_out.x = a_vector.x * a_scale;
    a_out.y = a_vector.y * a_scale;
    a_out.z = a_vector.z * a_scale;
}

// 0x8003D0D4
void IMovePhysics::SetSpin(float a_time, const Vector3* a_spin) {
    m_isLooking = false;
    m_isRotating = false;
    m_straightenTime = 0.0f;
    if (a_time < 0.01f) {
        float length = sqrtf(a_spin->x * a_spin->x + a_spin->y * a_spin->y + a_spin->z * a_spin->z);
        m_isSpinning = length > 0.0001f;
        ScaleInto(m_spin, *a_spin, 0.017453292f);
        m_spinBlendLeft = 0.0f;
    } else {
        if (m_isSpinning && m_spinBlendLeft > 0.0f) {
            BlendVector(m_spinFrom, m_spin, m_spinBlendLeft / m_spinBlendTime);
        } else {
            m_spinFrom = m_spin;
        }
        m_isSpinning = true;
        ScaleInto(m_spin, *a_spin, 0.017453292f);
        m_spinBlendLeft = a_time;
        m_spinBlendTime = a_time;
    }
}

// 0x8003D2EC
void IMovePhysics::SetRotate(float a_time, float a_ease, const Vector3* a_angles) {
    const float radians = 0.017453292f;
    m_isLooking = false;
    m_isSpinning = false;
    Matrix matrix = IComponent::m_owner->m_frame->modelling;
    if (a_time < 0.01f) {
        m_isRotating = false;
        RtQuat rotation;
        QuatFromAngles(radians * a_angles->x, radians * a_angles->y, radians * a_angles->z, &rotation);
        Vector3 pos(matrix.pos);
        MatrixFromQuat(&matrix, &rotation);
        matrix.pos.x = pos.x;
        matrix.pos.y = pos.y;
        matrix.pos.z = pos.z;
        RwFrameTransform(IComponent::m_owner->m_frame, &matrix, 0);
    } else {
        m_isRotating = true;
        QuatFromAngles(radians * a_angles->x, radians * a_angles->y, radians * a_angles->z, &m_turnTo);
        QuatFromMatrix(&m_turnFrom, &matrix, 1);
        m_turnTime = 0.0f;
        m_turnDuration = a_time;
        m_turnEase = a_ease;
    }
}

// 0x8003D4AC
void IMovePhysics::SetVelocity(float a_time, const Vector3* a_velocity) {
    if (a_time < 0.01f) {
        m_isMoving = a_velocity->LengthSquared() > 0.01f;
        // The cast drops const, so the fields are read again after the test
        Vector3* from = (Vector3*)a_velocity;
        m_velocity.x = from->x;
        m_velocity.y = from->y;
        m_velocity.z = from->z;
        m_velocityBlendLeft = 0.0f;
        return;
    }
    if (m_velocityBlendLeft > 0.0f) {
        BlendVector(m_velocityFrom, m_velocity, m_velocityBlendLeft / m_velocityBlendTime);
    } else {
        m_velocityFrom = m_velocity;
    }
    m_isMoving = true;
    m_velocity = *a_velocity;
    m_velocityBlendTime = a_time;
    m_velocityBlendLeft = a_time;
}

// 0x8003D5A8
void IMovePhysics::ApplyImpulse(const Vector3* a_impulse) {
    m_velocity.x += a_impulse->x;
    m_velocity.y += a_impulse->y;
    m_velocity.z += a_impulse->z;
    m_isMoving = m_velocity.LengthSquared() > 0.01f;
}

// Makes a direction one unit long (zero stays zero) and returns its old length
static inline float Normalize(float& a_dirX, float& a_dirY, float& a_dirZ) {
    float length = sqrtf(a_dirX * a_dirX + a_dirY * a_dirY + a_dirZ * a_dirZ);
    if (length == 0.0f) {
        a_dirX = a_dirY = a_dirZ = 0.0f;
    } else {
        float inverse = 1.0f / length;
        a_dirX *= inverse;
        a_dirY *= inverse;
        a_dirZ *= inverse;
    }
    return length;
}

static inline float Normalize(Vector3& a_vector) {
    return Normalize(a_vector.x, a_vector.y, a_vector.z);
}

// 0x8003D610
void IMovePhysics::Throw(float a_time, const Vector3* a_target) {
    RwMatrixTag* ltm = RwFrameGetLTM(IComponent::m_owner->m_frame);
    Vector3 toTarget(a_target->x - ltm->pos.x, a_target->y - ltm->pos.y,
                     a_target->z - ltm->pos.z);
    float downX = m_acceleration.x;
    float downY = m_acceleration.y;
    float downZ = m_acceleration.z;
    float gravity = Normalize(downX, downY, downZ);
    Vector3 down(downX, downY, downZ);
    // Sideways, and along the ground towards the target
    Vector3 side;
    SetCross(side, down, toTarget);
    Normalize(side);
    Vector3 forward;
    SetCross(forward, side, down);
    Vector3 up = -down;
    // The speeds along the ground and upwards that land it there on time
    float along = Dot(forward, toTarget) / a_time;
    float rise = (-Dot(down, toTarget) - 0.5f * -gravity * a_time * a_time) / a_time;
    Vector3 velocity = up * rise + forward * along;
    SetVelocity(0.0f, &velocity);
}

// 0x8003D9A4
void IMovePhysics::SetAcceleration(const Vector3* a_acceleration) {
    m_acceleration = *a_acceleration;
    m_isAccelerating = m_acceleration.LengthSquared() > 0.01f;
}

// 0x8003D9F4
void IMovePhysics::SetBounce(float a_bounceLoss, bool a_bounces) {
    m_bounces = a_bounces;
    m_bounceLoss = a_bounceLoss;
}

static inline void TransformPoint(Vector3* a_out, const Vector3* a_point, const RwMatrixTag* a_matrix) {
    a_out->x = a_matrix->pos.x + (a_point->x * a_matrix->right.x + a_point->y * a_matrix->up.x +
                                  a_point->z * a_matrix->at.x);
    a_out->y = a_matrix->pos.y + (a_point->x * a_matrix->right.y + a_point->y * a_matrix->up.y +
                                  a_point->z * a_matrix->at.y);
    a_out->z = a_matrix->pos.z + (a_point->x * a_matrix->right.z + a_point->y * a_matrix->up.z +
                                  a_point->z * a_matrix->at.z);
}

static inline float GetAngle(float a_rise, float a_run) {
    return atan2(a_rise, a_run);
}

// 0x8003DA00
void IMovePhysics::LookAt(float a_time, float a_ease, float a_minPitch, float a_maxPitch,
                          const Vector3* a_target) {
    m_isSpinning = false;
    m_isRotating = false;
    RwFrame* frame = IComponent::m_owner->m_frame;
    RwMatrixTag* local = &frame->modelling;
    // The target in the space of the frame's parent
    ClearedMatrix matrix;
    if (frame->parent != 0) {
        CopyMatrix(matrix, *RwFrameGetLTM(frame->parent));
        TransformInvertRigid((Transform*)&matrix);
    } else {
        SetIdentity(&matrix);
    }
    Vector3 localTarget;
    TransformPoint(&localTarget, a_target, &matrix);
    Vector3 offset(local->pos);
    offset -= localTarget;
    float flatDistance = sqrtf(offset.x * offset.x + offset.z * offset.z);
    float pitch = GetAngle(offset.y, flatDistance);
    float yaw = GetAngle(offset.z, offset.x);
    Vector3 pos(local->pos);
    SetIdentity(&matrix);
    matrix.pos.x = pos.x;
    matrix.pos.y = pos.y;
    matrix.pos.z = pos.z;
    TurnAboutY(matrix, -1.5707964f - yaw);
    TurnAboutX(matrix, -Clamp(-pitch, a_minPitch, a_maxPitch));
    if (a_time < 0.01f) {
        m_isLooking = false;
        RwFrameTransform(IComponent::m_owner->m_frame, &matrix, 0);
    } else {
        QuatFromMatrix(&m_turnTo, &matrix, 1);
        QuatFromMatrix(&m_turnFrom, local, 1);
        m_isLooking = true;
        m_turnTime = 0.0f;
        m_turnDuration = a_time;
        m_turnEase = a_ease;
    }
}

static inline IAnimate* GetAnimate(GameObject* a_object) {
    return a_object->m_animate;
}

static inline void InvertQuat(RtQuat& a_quat) {
    float lengthSq = a_quat.imag.x * a_quat.imag.x + a_quat.imag.y * a_quat.imag.y + a_quat.imag.z * a_quat.imag.z +
        a_quat.real * a_quat.real;
    a_quat.imag.x = -a_quat.imag.x;
    a_quat.imag.y = -a_quat.imag.y;
    float recip = 1.0f / lengthSq;
    a_quat.imag.z = -a_quat.imag.z;
    a_quat.imag.x *= recip;
    a_quat.imag.y *= recip;
    a_quat.imag.z *= recip;
    a_quat.real *= recip;
}

template <class Out, class In>
static inline void TransformInto(Out* a_out, const In* a_point, const RwMatrixTag* a_matrix) {
    float newX = a_matrix->pos.x + (a_point->x * a_matrix->right.x + a_point->y * a_matrix->up.x +
                                    a_point->z * a_matrix->at.x);
    float newY = a_matrix->pos.y + (a_point->x * a_matrix->right.y + a_point->y * a_matrix->up.y +
                                    a_point->z * a_matrix->at.y);
    float newZ = a_matrix->pos.z + (a_point->x * a_matrix->right.z + a_point->y * a_matrix->up.z +
                                    a_point->z * a_matrix->at.z);
    a_out->x = newX;
    a_out->y = newY;
    a_out->z = newZ;
}

static inline const RwMatrixTag& GetFrameMatrix(const GameObject* a_object) {
    return a_object->m_frame->modelling;
}

// a_loss is the part of the speed a bounce takes (0-1)
static inline float GetBounceSpeed(float a_speed, float a_loss) {
    return (1.0f - a_loss) * a_speed;
}

// 0x8003DF34
void IMovePhysics::Update(float a_dt) {
    IMove::Update(a_dt);
    if (GetType() == 1) {
        // Follows the animation's root motion
        Matrix matrix = IComponent::m_owner->m_frame->modelling;
        QuatFromMatrix(&m_rotation, &matrix, 1);
        m_position = matrix.pos;
        if (m_scriptFlags & MOVE_OPT_ROOT_TURN) {
            // Takes the animation's last turn back out
            //! @bug: m_rootTurn is inverted in place, so without a new turn from the animation the next
            //! update would put the old one back. Nothing uses this: no model in the game moves its object
            //! (m_movesObject)
            RtQuat rotation;
            QuatFromMatrix(&rotation, &matrix, 1);
            InvertQuat(m_rootTurn);
            MultiplyQuat(&rotation, &m_rootTurn);
#if FIX_BUGS
            // The turn is off: nothing to take back until the animation gives a new one
            m_rootTurn.imag.x = m_rootTurn.imag.y = m_rootTurn.imag.z = 0.0f;
            m_rootTurn.real = 1.0f;
#endif
            Vector3 pos(matrix.pos);
            MatrixFromQuat(&matrix, &rotation);
            matrix.pos.x = pos.x;
            matrix.pos.y = pos.y;
            matrix.pos.z = pos.z;
        } else if (!m_isRootTurnCleared) {
            m_isRootTurnCleared = true;
            m_rootTurn.imag.x = m_rootTurn.imag.y = m_rootTurn.imag.z = 0.0f;
            m_rootTurn.real = 1.0f;
        }
        Vector3 pos(matrix.pos);
        if (m_scriptFlags & MOVE_OPT_ROOT_MOVE) {
            IAnimate* animate = GetAnimate(IComponent::m_owner);
            if (animate != 0 && (animate->AnimBlender::m_rootFlags & ROOT_STILL)) {
                // Takes the last root movement back out, and puts the new one in
                pos.x -= m_rootMove.x;
                pos.y -= m_rootMove.y;
                pos.z -= m_rootMove.z;
                animate->ApplyPose();
                m_rootMove.x = animate->AnimBlender::m_rootPos.x;
                m_rootMove.y = animate->AnimBlender::m_rootPos.y;
                m_rootMove.z = animate->AnimBlender::m_rootPos.z;
                RwMatrixTag rotationOnly = matrix;
                rotationOnly.pos.x = 0.0f;
                rotationOnly.pos.y = 0.0f;
                rotationOnly.pos.z = 0.0f;
                TransformInto(&m_rootMove, &m_rootMove, &rotationOnly);
                pos.x += m_rootMove.x;
                pos.y += m_rootMove.y;
                pos.z += m_rootMove.z;
                m_isRootMoveCleared = false;
            }
        } else if (!m_isRootMoveCleared) {
            m_isRootMoveCleared = true;
            m_rootMove.x = 0.0f;
            m_rootMove.y = 0.0f;
            m_rootMove.z = 0.0f;
        }
        if (m_scriptFlags & MOVE_OPT_ROOT_TURN) {
            IAnimate* animate = GetAnimate(IComponent::m_owner);
            if (animate != 0 && (animate->AnimBlender::m_rootFlags & ROOT_UNTURNED)) {
                animate->ApplyPose();
                ClearedMatrix turn;
                m_rootTurn.imag.x = animate->AnimBlender::m_rootRotX;
                m_rootTurn.imag.y = animate->AnimBlender::m_rootRotY;
                m_rootTurn.imag.z = animate->AnimBlender::m_rootRotZ;
                m_rootTurn.real = animate->AnimBlender::m_rootRotW;
                MatrixFromQuat(&turn, &m_rootTurn);
                matrix.pos.x = 0.0f;
                matrix.pos.y = 0.0f;
                matrix.pos.z = 0.0f;
                MatrixPrepend(&matrix, &turn);
            }
        }
        matrix.pos.x = pos.x;
        matrix.pos.y = pos.y;
        matrix.pos.z = pos.z;
        PlaceObject(IComponent::m_owner, &matrix);
    }
    ICollide* collision = IComponent::m_owner->m_collide;
    if (m_bounces && m_isMoving && collision != 0 && HasFlag(collision->m_object, COLLISION_HIT)) {
        // Bounces off what it hit
        collision->m_object->m_moveFlags &= ~COLLISION_HIT;
        float speed = sqrtf(m_velocity.LengthSquared());
        Vector3 normal = collision->m_object->m_movement;
        float bounceSpeed = GetBounceSpeed(speed - m_bounceSpeedLost, m_bounceLoss);
        float length = Normalize(normal);
        if (length == 0.0f || bounceSpeed < 0.0f) {
            m_velocityBlendLeft = 0.0f;
            m_isAccelerating = false;
            m_isMoving = false;
            m_velocity.x = m_velocity.y = m_velocity.z = 0.0f;
            m_acceleration.x = m_acceleration.y = m_acceleration.z = 0.0f;
            m_bounces = false;
            m_isSpinning = false;
        } else {
            m_velocity.x = normal.x * bounceSpeed;
            m_velocity.y = normal.y * bounceSpeed;
            m_velocity.z = normal.z * bounceSpeed;
        }
    }
    if (m_isAccelerating) {
        m_isMoving = true;
        m_velocity.x = m_acceleration.x * a_dt + m_velocity.x;
        m_velocity.y = m_acceleration.y * a_dt + m_velocity.y;
        m_velocity.z = m_acceleration.z * a_dt + m_velocity.z;
    }
    Vector3 velocity(m_velocity);
    if (m_isMoving && m_velocityBlendLeft > 0.0f) {
        if (m_velocityBlendLeft <= a_dt) {
            m_velocityBlendLeft = 0.0f;
            m_isMoving = sqrtf(m_velocity.LengthSquared()) > 0.0001f;
        } else {
            m_velocityBlendLeft = m_velocityBlendLeft - a_dt;
            velocity = m_velocityFrom;
            BlendVector(velocity, m_velocity, m_velocityBlendLeft / m_velocityBlendTime);
        }
    }
    if (m_isSpinning) {
        Vector3 spin(m_spin);
        if (m_spinBlendLeft > 0.0f) {
            if (m_spinBlendLeft <= a_dt) {
                m_spinBlendLeft = 0.0f;
                m_isSpinning = sqrtf(m_spin.LengthSquared()) > 0.0001f;
            } else {
                m_spinBlendLeft = m_spinBlendLeft - a_dt;
                spin = m_spinFrom;
                BlendVector(spin, m_spin, m_spinBlendLeft / m_spinBlendTime);
            }
        }
        spin *= a_dt;
        RwFrame* frame = IComponent::m_owner->m_frame;
        Matrix matrix;
        CopyMatrix(matrix, frame->modelling);
        Vector3 pos(matrix.pos);
        matrix.pos.x = 0.0f;
        matrix.pos.y = 0.0f;
        matrix.pos.z = 0.0f;
        if (fabsf(spin.x) > 1e-6f) {
            TurnAboutX(matrix, spin.x);
        }
        if (fabsf(spin.y) > 1e-6f) {
            TurnAboutY(matrix, spin.y);
        }
        if (fabsf(spin.z) > 1e-6f) {
            TurnAboutZ(matrix, spin.z);
        }
        if (m_isMoving) {
            pos.x += velocity.x * a_dt;
            pos.y += velocity.y * a_dt;
            pos.z += velocity.z * a_dt;
        }
        matrix.pos.x = pos.x;
        matrix.pos.y = pos.y;
        matrix.pos.z = pos.z;
        // Squares its axes up every few seconds
        m_straightenTime += a_dt;
        if (m_straightenTime > 5.0f) {
            m_straightenTime = 0.0f;
            Vector3 scale;
            MatrixGetScale(&matrix, &scale);
            TransformRemoveScale((Transform*)&matrix, 0);
            Vector3 at(matrix.at);
            Vector3 up(matrix.up);
            Normalize(at);
            Normalize(up);
            Vector3 right(up.y * at.z - up.z * at.y, up.z * at.x - up.x * at.z,
                          up.x * at.y - up.y * at.x);
            matrix.right.x = right.x;
            matrix.right.y = right.y;
            matrix.right.z = right.z;
            matrix.up.x = at.y * right.z - at.z * right.y;
            matrix.up.y = at.z * right.x - at.x * right.z;
            matrix.up.z = at.x * right.y - at.y * right.x;
            matrix.at.x = at.x;
            matrix.at.y = at.y;
            matrix.at.z = at.z;
            // Puts the scales back
            matrix.right.x *= scale.x;
            matrix.right.y *= scale.x;
            matrix.right.z *= scale.x;
            matrix.up.x *= scale.y;
            matrix.up.y *= scale.y;
            matrix.up.z *= scale.y;
            matrix.at.x *= scale.z;
            matrix.at.y *= scale.z;
            matrix.at.z *= scale.z;
        }
        if (collision != 0) {
            collision->Move(&matrix, true, !m_isMoving);
        } else {
            PlaceObject(IComponent::m_owner, &matrix);
        }
    } else if (m_isLooking || m_isRotating) {
        RtQuat rotation;
        const RtQuat* from = &m_turnFrom;
        const RtQuat* to = &m_turnTo;
        m_turnTime = m_turnTime + a_dt;
        if (m_turnTime < m_turnDuration) {
            float ease = m_turnEase;
            float fraction = m_turnTime / m_turnDuration;
            if (ease > 0.01f) {
                float cosine = cos(3.1415927f * fraction);
                fraction = ease * ((-0.5f * cosine + 0.5f) - fraction) + fraction;
            }
            QuatSlerp(&rotation, from, to, fraction);
        } else {
            m_isLooking = false;
            m_isRotating = false;
            Send("DONE");
            rotation.imag.x = to->imag.x;
            rotation.imag.y = to->imag.y;
            rotation.imag.z = to->imag.z;
            rotation.real = to->real;
        }
        ClearedMatrix matrix;
        MatrixFromQuat(&matrix, &rotation);
        RwFrame* frame = IComponent::m_owner->m_frame;
        float px = frame->modelling.pos.x;
        float py = frame->modelling.pos.y;
        float pz = frame->modelling.pos.z;
        if (m_isMoving) {
            px = velocity.x * a_dt + px;
            py = velocity.y * a_dt + py;
            pz = velocity.z * a_dt + pz;
        }
        matrix.pos.x = px;
        matrix.pos.y = py;
        matrix.pos.z = pz;
        if (collision != 0) {
            collision->Move(&matrix, true, !m_isMoving);
        } else {
            PlaceObject(IComponent::m_owner, &matrix);
        }
    } else if (m_isMoving) {
        GameObject* owner = IComponent::m_owner;
        float dx = velocity.x * a_dt;
        float dy = velocity.y * a_dt;
        float dz = velocity.z * a_dt;
        Matrix matrix;
        CopyMatrix(matrix, GetFrameMatrix(owner));
        matrix.pos.x += dx;
        matrix.pos.y += dy;
        matrix.pos.z += dz;
        if (owner->m_collide != 0) {
            owner->m_collide->Move(&matrix, false, false);
        } else {
            PlaceObject(owner, &matrix);
        }
    }
}

// Named after their script functions (real); the gmf prefix is made up

static inline IMove* AsMove(IMovePhysics* a_part) {
    return a_part;
}

static inline bool IsPhysics(GameObject* a_object) {
    if (a_object != 0 && a_object->m_move != 0) {
        return a_object->m_move->GetType() == 1;
    }
    return false;
}

// 0x8003F358
// IMoveSetSpin(spin = 0, time = 0): degrees a second
int gmfIMoveSetSpin(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && IsPhysics(object)) {
        Vector3 spin;
        spin.x = 0.0f;
        spin.y = 0.0f;
        spin.z = 0.0f;
        if (a_thread->GetNumParams() != 0) {
            GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, vector, 0);
            spin = *vector;
        }
        float time = a_thread->ParamFloat(1, 0.0f);
        static_cast<IMovePhysics*>(object->m_move)->SetSpin(time, &spin);
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003F50C
// IMoveSetVelocity(velocity = 0, time = 0)
int gmfIMoveSetVelocity(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && IsPhysics(object)) {
        Vector3 velocity;
        velocity.x = 0.0f;
        velocity.y = 0.0f;
        velocity.z = 0.0f;
        if (a_thread->GetNumParams() != 0) {
            GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, vector, 0);
            velocity = *vector;
        }
        float time = a_thread->ParamFloat(1, 0.0f);
        static_cast<IMovePhysics*>(object->m_move)->SetVelocity(time, &velocity);
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003F6C0
// IMoveApplyImpulse(impulse = 0)
int gmfIMoveApplyImpulse(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && IsPhysics(object)) {
        Vector3 impulse;
        impulse.x = 0.0f;
        impulse.y = 0.0f;
        impulse.z = 0.0f;
        if (a_thread->GetNumParams() != 0) {
            GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, vector, 0);
            impulse = *vector;
        }
        static_cast<IMovePhysics*>(object->m_move)->ApplyImpulse(&impulse);
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003F808
// IMoveSetAcceleration(acceleration = 0)
int gmfIMoveSetAcceleration(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && IsPhysics(object)) {
        Vector3 accel;
        accel.x = 0.0f;
        accel.y = 0.0f;
        accel.z = 0.0f;
        if (a_thread->GetNumParams() != 0) {
            GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, vector, 0);
            accel = *vector;
        }
        static_cast<IMovePhysics*>(object->m_move)->SetAcceleration(&accel);
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003F950
// IMoveThrow(target, time = 1): throws it to land on target after time
int gmfIMoveThrow(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        IMovePhysics* physical = static_cast<IMovePhysics*>(object->m_move);
        IMove* part;
        if (physical != 0 && (part = AsMove(physical))->GetType() == 1) {
            IMovePhysics* physics = static_cast<IMovePhysics*>(part);
            GM_CHECK_NUM_PARAMS(2);
            GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, target, 0);
            float time = a_thread->ParamFloat(1, 1.0f);
            physics->Throw(time, target);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x8003FA78
// IMoveSetBounce(on = 1, bounce = 0.1)
int gmfIMoveSetBounce(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        IMovePhysics* physical = static_cast<IMovePhysics*>(object->m_move);
        IMove* part;
        if (physical != 0 && (part = AsMove(physical))->GetType() == 1) {
            IMovePhysics* physics = static_cast<IMovePhysics*>(part);
            int on = a_thread->ParamInt(0, 1);
            float bounce = a_thread->ParamFloat(1, 0.1f);
            physics->SetBounce(bounce, on != 0);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x8003FBC4
// IMoveLookAt(target, time = 0, ease = 0, minPitch = -90, maxPitch = 90): if time isn't 0, returns
// the part, which signals "DONE" when it has turned
int gmfIMoveLookAt(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        IMovePhysics* physical = static_cast<IMovePhysics*>(object->m_move);
        IMove* part;
        if (physical != 0 && (part = AsMove(physical))->GetType() == 1) {
            IMovePhysics* physics = static_cast<IMovePhysics*>(part);
            GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, target, 0);
            float time = a_thread->ParamFloat(1, 0.0f);
            float ease = a_thread->ParamFloat(2, 0.0f);
            float minPitch = a_thread->ParamFloat(3, -90.0f);
            float maxPitch = a_thread->ParamFloat(4, 90.0f);
            physics->LookAt(time, ease, 0.017453292f * minPitch, 0.017453292f * maxPitch, target);
            if (time >= 0.01f) {
                a_thread->PushUser(part->GetUserObject());
            }
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x8003FE5C
// IMoveSetRotate(angles, time = 0, ease = 0): angles in degrees. Returns the part if time isn't 0.
int gmfIMoveSetRotate(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        IMovePhysics* physical = static_cast<IMovePhysics*>(object->m_move);
        IMove* part;
        if (physical != 0 && (part = AsMove(physical))->GetType() == 1) {
            IMovePhysics* physics = static_cast<IMovePhysics*>(part);
            GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, angles, 0);
            float time = a_thread->ParamFloat(1, 0.0f);
            float ease = a_thread->ParamFloat(2, 0.0f);
            physics->SetRotate(time, ease, angles);
            if (time >= 0.01f) {
                a_thread->PushUser(part->GetUserObject());
            }
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

gmFunctionEntry s_IMovePhysicsLib[] = {
    {"IMoveSetSpin", gmfIMoveSetSpin},
    {"IMoveSetVelocity", gmfIMoveSetVelocity},
    {"IMoveApplyImpulse", gmfIMoveApplyImpulse},
    {"IMoveSetAcceleration", gmfIMoveSetAcceleration},
    {"IMoveThrow", gmfIMoveThrow},
    {"IMoveSetBounce", gmfIMoveSetBounce},
    {"IMoveLookAt", gmfIMoveLookAt},
    {"IMoveSetRotate", gmfIMoveSetRotate},
};

// 0x80040040
void BindIMovePhysicsLib(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, s_IMovePhysicsLib, ARRAY_SIZE(s_IMovePhysicsLib));
}

// Turn a row of a matrix about y and about z (MatrixHelpers.h's TurnRowAbout* change the code here)
static inline void TurnAboutY(RwV3d& a_row, float a_sine, float a_cosine) {
    float oldX = a_row.x;
    a_row.x = a_row.x * a_cosine + a_row.z * a_sine;
    a_row.z = oldX * -a_sine + a_row.z * a_cosine;
}

static inline void TurnAboutZ(RwV3d& a_row, float a_sine, float a_cosine) {
    float oldX = a_row.x;
    a_row.x = a_row.x * a_cosine + a_row.y * -a_sine;
    a_row.y = oldX * a_sine + a_row.y * a_cosine;
}

// 0x8004006C
void QuatFromAngles(float a_angleX, float a_angleY, float a_angleZ, RtQuat* a_quat) {
    ClearedMatrix matrix;
    SetIdentity(&matrix);
    float sine = sin(a_angleX);
    double cosine = cos(a_angleX);
    matrix.up.y = cosine;
    matrix.up.z = sine;
    matrix.at.z = cosine;
    matrix.at.y = -sine;
    sine = sin(a_angleY);
    cosine = cos(a_angleY);
    TurnAboutY(matrix.right, sine, cosine);
    TurnAboutY(matrix.up, sine, cosine);
    TurnAboutY(matrix.at, sine, cosine);
    TurnAboutY(matrix.pos, sine, cosine);
    sine = sin(a_angleZ);
    cosine = cos(a_angleZ);
    TurnAboutZ(matrix.right, sine, cosine);
    TurnAboutZ(matrix.up, sine, cosine);
    TurnAboutZ(matrix.at, sine, cosine);
    TurnAboutZ(matrix.pos, sine, cosine);
    QuatFromMatrix(a_quat, &matrix, 0);
}
