// The file name is made up (the original's isn't known).
// IMoveFly, the flying movement part: it flies to a target (point, waypoint, near or in front of
// something), speeding up, slowing down and turning, and signals "DONE" or "STUCK". Plus its
// script functions.
// The script functions' and signals' names are real (the gmf prefix is made up); the others are
// made up or address names.
#include "game/objects/IMoveFly.h"
#include "game/minigames/jellyfishfields/thetidepiper/Jellyfish.h"
#include "engine/objects/GameObject.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMove.h"
#include "engine/world/WaypointGraph.h"
#include "engine/physics/CollisionObject.h"
#include "engine/world/Zone.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/math/MatrixUtil.h"
#include "engine/math/Quaternion.h"
#include "engine/memory/EngineHeap.h"
#include "engine/world/World.h"
#include "engine/macros.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include "engine/objects/parts/MoveHelpers.h"
#include "engine/math/MatrixHelpers.h"
#include <math.h>

extern "C" {
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag* m, int combine);
}

inline Vector3::Vector3() {}

// Right-angled axes from the at axis and an up direction
static inline void SetAxes(RwMatrixTag& a_matrix, const Vector3& a_at, const Vector3& a_up) {
    Vector3 right(a_up.y * a_at.z - a_up.z * a_at.y, a_up.z * a_at.x - a_up.x * a_at.z,
                  a_up.x * a_at.y - a_up.y * a_at.x);
    Vector3 newUp(a_at.y * right.z - a_at.z * right.y, a_at.z * right.x - a_at.x * right.z,
                  a_at.x * right.y - a_at.y * right.x);
    a_matrix.right.x = right.x;
    a_matrix.right.y = right.y;
    a_matrix.right.z = right.z;
    a_matrix.up.x = newUp.x;
    a_matrix.up.y = newUp.y;
    a_matrix.up.z = newUp.z;
    a_matrix.at.x = a_at.x;
    a_matrix.at.y = a_at.y;
    a_matrix.at.z = a_at.z;
}

// Returns the old length; zero stays zero
// Its own, not Vector3Normalize.h's, which changes the code here
static inline float NormalizeGetLength(Vector3& a_vector) {
    float length = sqrtf(a_vector.LengthSquared());
    if (length == 0.0f) {
        a_vector.x = a_vector.y = a_vector.z = 0.0f;
    } else {
        a_vector = a_vector * (1.0f / length);
    }
    return length;
}

// Of two unit vectors
static inline float AngleBetween(const Vector3& a_first, const Vector3& a_second) {
    return acos(Clamp(Dot(a_first, a_second), -1.0f, 1.0f));
}

// 0x800DC2D4
IMove* CreateIMoveFly(GameObject* a_object, PartData* a_data) {
    struct MoveFlyData {
        /* 0x00 */ int m_kind;  // PartData's
        /* 0x04 */ float m_topSpeed;
        /* 0x08 */ float m_acceleration;
        /* 0x0C */ float m_deceleration;
        /* 0x10 */ float m_turnSpeed;    // degrees a second
        /* 0x14 */ float m_upTurnSpeed;  // degrees a second
        /* 0x18 */ float m_turnRadiusScale;
        /* 0x1C */ float m_upX;
        /* 0x20 */ float m_upY;
        /* 0x24 */ float m_upZ;
        /* 0x28 */ IMoveUpdateData m_update;
    };
    MoveFlyData* moveData = (MoveFlyData*)a_data;
    IMoveFly* part = (IMoveFly*)MemAlloc(sizeof(IMoveFly), 0);
    new (part) IMoveFly;
    part->SetOwner(a_object);
    if (moveData != 0) {
        part->SetTopSpeed(moveData->m_topSpeed);
        part->SetAcceleration(moveData->m_acceleration);
        part->SetDeceleration(moveData->m_deceleration);
        part->SetTurnSpeed(moveData->m_turnSpeed);
        part->m_upTurnSpeed = 0.017453292f * moveData->m_upTurnSpeed;
        part->m_turnRadiusScale = moveData->m_turnRadiusScale;
        part->m_upVector.x = moveData->m_upX;
        part->m_upVector.y = moveData->m_upY;
        part->m_upVector.z = moveData->m_upZ;
        Normalize(part->m_upVector);
        part->SetUpdateData(&moveData->m_update);
    }
    return part;
}

// 0x800DC534
IMoveFly::IMoveFly() {
    m_target.x = m_target.y = m_target.z = 0.0f;
    m_speed = 0.0f;
    m_topSpeed = 0.0f;
    m_acceleration = 0.0f;
    m_deceleration = 0.0f;
    m_turnSpeed = 0.0f;
    m_upTurnSpeed = 0.0f;
    m_turnRadiusScale = 1.0f;
    m_upVector.x = m_upVector.y = m_upVector.z = 0.0f;
    m_moveBy.x = m_moveBy.y = m_moveBy.z = 0.0f;
    m_squareUpTime = 5.0f;
}

// 0x800DC5D8
void IMoveFly::Release() {
    IMove::Release();
}

// 0x800DC5F8
void IMoveFly::Update(float a_dt) {
    IMove::Update(a_dt);
    UpdateActualVelocity(a_dt);
    m_matrix = GetRenderMatrix(IComponent::m_owner);
    m_position = m_matrix.m_matrix.pos;
    if (m_hasMoveBy) {
        // MoveBy's offset
        m_moveBy.x += m_position.x;
        m_moveBy.y += m_position.y;
        m_moveBy.z += m_position.z;
        m_matrix.m_matrix.pos.x = m_moveBy.x;
        m_matrix.m_matrix.pos.y = m_moveBy.y;
        m_matrix.m_matrix.pos.z = m_moveBy.z;
        m_moveBy.x = 0.0f;
        m_moveBy.y = 0.0f;
        m_moveBy.z = 0.0f;
        m_hasMoveBy = false;
    }
    if ((m_flags & (MOVE_STATE_TO_TARGET | MOVE_STATE_TURN_TO_TARGET)) && !(m_scriptFlags & MOVE_OPT_NO_FACING)) {
        TurnToTarget(a_dt);
    }
    if (m_upTurnSpeed != 0.0f) {
        // Turns its up direction towards m_upVector
        Vector3 up(m_matrix.m_matrix.up);
        Vector3 at(m_matrix.m_matrix.at);
        Normalize(up);
        Normalize(at);
        Vector3 want = Normalized(m_upVector - at * Dot(at, m_upVector));
        RotateTowards(up, want, m_upTurnSpeed);
    }
    UpdateSpeed(a_dt);
    if (m_speed > 0.0f) {
        MoveForward(a_dt);
    }
    ApplyMatrix(a_dt);
}

// 0x800DCB60
void IMoveFly::TurnToTarget(float a_dt) {
    Vector3 at(m_matrix.m_matrix.at);
    Vector3 to;
    if (m_scriptFlags & MOVE_OPT_DIRECTION) {
        to = m_target;
    } else {
        to = m_target - m_matrix.m_matrix.pos;
    }
    if (RotateTowards(at, to, m_turnSpeed * a_dt) && (m_scriptFlags & MOVE_OPT_DIRECTION)) {
        m_flags &= ~MOVE_STATE_TURN_TO_TARGET;
        Signal::Send("DONE");
    }
}

// 0x800DCC34
bool IMoveFly::RotateTowards(Vector3 a_from, Vector3 a_to, float a_maxAngle) {
    Normalize(a_to);
    Normalize(a_from);
    float theta = AngleBetween(a_from, a_to);
    if (theta > 0.000001f) {
        bool done = false;
        RtQuat rotation;
        QuatFromTo(&rotation, reinterpret_cast<RwV3d*>(&a_from), reinterpret_cast<RwV3d*>(&a_to));
        float fraction = a_maxAngle / theta;
        if (fraction >= 1.0f || fraction < 0.0f) {
            fraction = 1.0f;
            done = true;
        }
        RtQuat identity;
        identity.imag.x = identity.imag.y = identity.imag.z = 0.0f;
        identity.real = 1.0f;
        QuatSlerp(&rotation, &identity, &rotation, fraction);
        Vector3 pos(m_matrix.m_matrix.pos);
        MatrixRotate(&m_matrix.m_matrix, &rotation);
        m_matrix.m_matrix.pos.x = pos.x;
        m_matrix.m_matrix.pos.y = pos.y;
        m_matrix.m_matrix.pos.z = pos.z;
        return done;
    }
    return true;
}

// 0x800DD018
void IMoveFly::UpdateSpeed(float a_dt) {
    if (m_flags & MOVE_STATE_TO_TARGET) {
        if (m_scriptFlags & MOVE_OPT_TOP_SPEED) {
            m_speed = m_topSpeed;
        } else {
            m_speed += m_acceleration * a_dt;
        }
    } else {
        if (m_deceleration < 0.0f) {
            m_speed = 0.0f;
        } else {
            m_speed = m_speed - m_deceleration * a_dt;
        }
    }
    if (m_speed < 0.0f) {
        m_speed = 0.0f;
    } else if (m_speed > m_topSpeed) {
        m_speed = m_topSpeed;
    }
    if (m_flags & MOVE_STATE_TO_TARGET) {
        // The frame's scale (its at axis' length) scales the speed
        RwMatrixTag* matrix = &(IComponent::m_owner->m_frame->modelling);
        Vector3 to(0.0f, 0.0f, 0.0f);
        Vector3 at(matrix->at);
        float scale = Normalize(at);
        float speed = m_speed * scale;
        to = m_target - m_matrix.m_matrix.pos;
        float distance = NormalizeGetLength(to);
        if (distance > 1.05f * (a_dt * speed) + 0.01f) {
            if (!(m_scriptFlags & MOVE_OPT_NO_FACING)) {
                // Slows down so the turning circle reaches the target
                float cosAngle = Clamp(Dot(at, to), -1.0f, 1.0f);
                float turnRadius = (0.5f * m_turnRadiusScale * distance) / (float)sin((float)acos(cosAngle));
                if (speed / m_turnSpeed > turnRadius) {
                    m_speed = (m_turnSpeed * turnRadius) / scale;
                }
            }
            if (m_scriptFlags & MOVE_OPT_STOP_AT_TARGET) {
                // Slows down to stop at the target
                if (m_deceleration > 0.0f && (0.5f * speed * speed) / m_deceleration > distance) {
                    m_speed = sqrtf(2.0f * m_deceleration * distance) / scale;
                }
            }
        } else {
            if (m_scriptFlags & MOVE_OPT_UNK4) {
                m_speed = 0.0f;
            }
            m_flags &= ~MOVE_STATE_TO_TARGET;
            Signal::Send("DONE");
        }
    }
}

// Zero stays zero
static inline void SetNormalized(Vector3& a_out, const Vector3& a_vector) {
    float length = Length(a_vector);
    if (length == 0.0f) {
        a_out.x = a_out.y = a_out.z = 0.0f;
    } else {
        Vector3 unit = a_vector;
        unit *= 1.0f / length;
        a_out = unit;
    }
}

// 0x800DD548
void IMoveFly::MoveForward(float a_dt) {
    Vector3 pos(m_matrix.m_matrix.pos);
    Vector3 dir = m_matrix.m_matrix.at;
    if (m_scriptFlags & MOVE_OPT_UNSCALED) {
        Normalize(dir);
    }
    if (m_scriptFlags & MOVE_OPT_NO_FACING) {
        // Straight to the target
        Vector3 way;
        SetNormalized(way, m_target - pos);
        dir = way * Length(dir);
    }
    dir *= a_dt * m_speed;
    pos += dir;
    m_matrix.m_matrix.pos.x = pos.x;
    m_matrix.m_matrix.pos.y = pos.y;
    m_matrix.m_matrix.pos.z = pos.z;
}

// 0x800DD8EC
void IMoveFly::ApplyMatrix(float a_dt) {
    ICollide* collision = IComponent::m_owner->m_collide;
    m_squareUpTime += a_dt;
    if (m_squareUpTime > 5.0f) {
        m_squareUpTime -= 5.0f;
        // Right angles again, keeping the scale
        Vector3 scale;
        MatrixGetScale(&m_matrix.m_matrix, &scale);
        TransformRemoveScale(reinterpret_cast<Transform*>(&m_matrix), 0);
        Vector3 at(m_matrix.m_matrix.at);
        Vector3 up(m_matrix.m_matrix.up);
        Normalize(at);
        Normalize(up);
        SetAxes(m_matrix.m_matrix, at, up);
        ScaleAxes(m_matrix.m_matrix, scale);
    }
    if (collision != 0) {
        Vector3 pos(m_matrix.m_matrix.pos);
        if (pos.x != m_position.x || pos.y != m_position.y || pos.z != m_position.z) {
            collision->Move(&m_matrix.m_matrix, true, false);
        } else {
            PlaceObject(IComponent::m_owner, &m_matrix.m_matrix);
        }
    } else {
        PlaceObject(IComponent::m_owner, &m_matrix.m_matrix);
    }
}

// 0x800DDD18
// From how far its collision object moved
void IMoveFly::UpdateActualVelocity(float a_dt) {
    m_actualVelocity.x = 0.0f;
    m_actualVelocity.y = 0.0f;
    m_actualVelocity.z = 0.0f;
    if (m_lastDt > 0.001f) {
        if (m_speed > 0.0f) {
            ICollide* collision = IComponent::m_owner->m_collide;
            if (collision != 0) {
                CollisionObject* body = collision->m_object;
                m_actualVelocity.x = body->m_movement.x;
                m_actualVelocity.y = body->m_movement.y;
                m_actualVelocity.z = body->m_movement.z;
                if (m_flags & MOVE_STATE_TO_TARGET) {
                    float moved = sqrtf(m_actualVelocity.x * m_actualVelocity.x +
                                        m_actualVelocity.y * m_actualVelocity.y +
                                        m_actualVelocity.z * m_actualVelocity.z);
                    if (moved < 0.000001f) {
                        m_flags = 0;
                        Signal::Send("STUCK");
                    }
                }
            }
        }
        m_actualVelocity.x /= m_lastDt;
        m_actualVelocity.y /= m_lastDt;
        m_actualVelocity.z /= m_lastDt;
    }
    m_lastDt = a_dt;
}

static inline IMoveFly* GetMoveFly(GameObject* a_object) {
    return static_cast<IMoveFly*>(a_object->m_move);
}

// 0x800DDF08
// IMoveFlySetTarget(point)
int gmfIMoveFlySetTarget(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 5)) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, target, 0);
        GetMoveFly(object)->SetTarget(target);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DDFD4
// IMoveFlySetTargetDirection(direction)
int gmfIMoveFlySetTargetDirection(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 5)) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, target, 0);
        GetMoveFly(object)->SetTarget(target);
        GetMoveFly(object)->AddScriptFlags(MOVE_OPT_DIRECTION);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DE0B8
// IMoveFlySetTargetWaypoint(name)
int gmfIMoveFlySetTargetWaypoint(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 5)) {
        if (a_thread->ParamType(0) != GM_STRING) {
            return GM_EXCEPTION;
        }
        gmStringObject* id = (gmStringObject*)GM_OBJECT(a_thread->ParamRef(0));
        WaypointGraph* waypoints = object->m_world->m_waypoints;
        const char* name = id->GetString();
        if (waypoints != 0) {
            unsigned int index = waypoints->FindWaypoint(name);
            if (index != 0xFFFFFFFF) {
                Waypoint* point = &object->m_world->m_waypoints->m_points[index & 0xFFFF];
                Vector3 target;
                target.x = point->x;
                target.y = point->y;
                target.z = point->z;
                GetMoveFly(object)->SetTarget(&target);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DE1C0
// IMoveFlySetTargetNear(point, distance): distance short of point, on its own side of it
int gmfIMoveFlySetTargetNear(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 5)) {
        GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, point, 0);
        float distance = a_thread->ParamFloat(1, 0.0f);
        Vector3 position(object->m_frame->modelling.pos);
        position -= *point;
        Normalize(position);
        position *= distance;
        position += *point;
        GetMoveFly(object)->SetTarget(&position);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DE4A4
// IMoveFlySetTargetInFront(object, distance)
int gmfIMoveFlySetTargetInFront(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 5)) {
        float distance = a_thread->ParamFloat(1, 0.0f);
        GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, other, 0);
        const RwMatrixTag* matrix = &other->m_frame->modelling;
        Vector3 target(matrix->pos);
        Vector3 at(matrix->at);
        at *= distance;
        target += at;
        GetMoveFly(object)->SetTarget(&target);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DE62C
// IMoveFlyMoveToTarget(topSpeed = -1)
int gmfIMoveFlyMoveToTarget(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 5)) {
        GetMoveFly(object)->ClearScriptFlags(MOVE_OPT_STOP_AT_TARGET);
        GetMoveFly(object)->SetFlags(MOVE_STATE_TO_TARGET);
        float speed = a_thread->ParamFloat(0, -1.0f);
        if (speed > 0.0f) {
            GetMoveFly(object)->SetTopSpeed(speed);
        }
        GetMoveFly(object)->Send("MOVETOTARGET");
        a_thread->PushUser(GetMoveFly(object)->GetUserObject());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DE7BC
// IMoveFlyMoveToTargetAndStop(topSpeed = -1)
int gmfIMoveFlyMoveToTargetAndStop(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 5)) {
        GetMoveFly(object)->AddScriptFlags(MOVE_OPT_STOP_AT_TARGET);
        GetMoveFly(object)->SetFlags(MOVE_STATE_TO_TARGET);
        float speed = a_thread->ParamFloat(0, -1.0f);
        if (speed > 0.0f) {
            GetMoveFly(object)->SetTopSpeed(speed);
        }
        GetMoveFly(object)->Send("MOVETOTARGETANDSTOP");
        a_thread->PushUser(GetMoveFly(object)->GetUserObject());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DE94C
// IMoveFlyTurnToTarget()
int gmfIMoveFlyTurnToTarget(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 5)) {
        GetMoveFly(object)->SetFlags(MOVE_STATE_TURN_TO_TARGET);
        GetMoveFly(object)->Send("TURNTOTARGET");
        a_thread->PushUser(GetMoveFly(object)->GetUserObject());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DEA3C
// IMoveFlyStopped()
int gmfIMoveFlyStopped(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 5) && GetMoveFly(object)->GetFlags() == 0) {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// 0x800DEAF4
// IMoveFlySetUpVector(up)
int gmfIMoveFlySetUpVector(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 5)) {
        GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, up, 0);
        IMoveFly* part = GetMoveFly(object);
        part->m_upVector = *up;
        Normalize(part->m_upVector);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DECF4
// IMoveFlySetTopSpeed(speed)
int gmfIMoveFlySetTopSpeed(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 5)) {
        GM_CHECK_FLOAT_PARAM(speed, 0);
        GetMoveFly(object)->SetTopSpeed(speed);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DEDDC
// IMoveFlySetAccel(accel)
int gmfIMoveFlySetAccel(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 5)) {
        GM_CHECK_FLOAT_PARAM(accel, 0);
        GetMoveFly(object)->SetAcceleration(accel);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DEEC4
// IMoveFlyStop(now): at once if now, else it decelerates
int gmfIMoveFlyStop(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 5)) {
        GM_CHECK_INT_PARAM(now, 0);
        GetMoveFly(object)->SetFlags(0);
        if (now != 0) {
            GetMoveFly(object)->SetSpeed(0.0f);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DEF98
// IMoveFlyTargetIsDirection(on)
int gmfIMoveFlyTargetIsDirection(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 5)) {
        GM_CHECK_INT_PARAM(on, 0);
        if (on != 0) {
            GetMoveFly(object)->AddScriptFlags(MOVE_OPT_DIRECTION);
        } else {
            GetMoveFly(object)->ClearScriptFlags(MOVE_OPT_DIRECTION);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DF070
// IMoveFlyFaceMovement(on): off moves it straight to the target
int gmfIMoveFlyFaceMovement(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 5)) {
        GM_CHECK_INT_PARAM(on, 0);
        if (on != 0) {
            GetMoveFly(object)->ClearScriptFlags(MOVE_OPT_NO_FACING);
        } else {
            GetMoveFly(object)->AddScriptFlags(MOVE_OPT_NO_FACING);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry s_IMoveFlyLib[] = {
    {"IMoveFlySetTarget", gmfIMoveFlySetTarget},
    {"IMoveFlySetTargetDirection", gmfIMoveFlySetTargetDirection},
    {"IMoveFlySetTargetWaypoint", gmfIMoveFlySetTargetWaypoint},
    {"IMoveFlySetTargetNear", gmfIMoveFlySetTargetNear},
    {"IMoveFlySetTargetInFront", gmfIMoveFlySetTargetInFront},
    {"IMoveFlyMoveToTarget", gmfIMoveFlyMoveToTarget},
    {"IMoveFlyMoveToTargetAndStop", gmfIMoveFlyMoveToTargetAndStop},
    {"IMoveFlyTurnToTarget", gmfIMoveFlyTurnToTarget},
    {"IMoveFlyStopped", gmfIMoveFlyStopped},
    {"IMoveFlySetUpVector", gmfIMoveFlySetUpVector},
    {"IMoveFlySetTopSpeed", gmfIMoveFlySetTopSpeed},
    {"IMoveFlySetAccel", gmfIMoveFlySetAccel},
    {"IMoveFlyStop", gmfIMoveFlyStop},
    {"IMoveFlyTargetIsDirection", gmfIMoveFlyTargetIsDirection},
    {"IMoveFlyFaceMovement", gmfIMoveFlyFaceMovement},
};

// 0x800DF148
void BindIMoveFlyLib(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, s_IMoveFlyLib, ARRAY_SIZE(s_IMoveFlyLib));
}
