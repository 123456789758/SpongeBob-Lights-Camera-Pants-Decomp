// The file name is made up (the original's isn't known).
// The movement part that follows a path (a Spline object, found by name): it runs along it,
// bouncing back at the ends, or goes to a place on it when a script says so, easing in and out and
// turning with the path if asked to. Then its script functions.
// The gmf functions' names are real (scripts); the other names are made up, and the functions whose
// purpose is unknown keep their address names.
#include "engine/objects/parts/IMoveSpline.h"
#include "engine/macros.h"
#include "engine/objects/Spline.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/math/MatrixUtil.h"
#include "engine/world/World.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/Quaternion.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>

inline Vector3::Vector3() {}

void MatrixGetScale(const RwMatrixTag* a_matrix, Vector3* a_scale);

// The least acceleration and deceleration the scripts can give
#pragma explicit_zero_data on
float s_minSplineStartAcceleration = 0.0f;
float s_minSplineDeceleration = 0.0f;
float s_minSplineAcceleration = 0.0f;
#pragma explicit_zero_data off

// What the object's data gives the part
struct IMoveSplineData {
    /* 0x00 */ int m_kind;
    /* 0x04 */ const char* m_splineName;
    /* 0x08 */ float m_splinePosition;
    /* 0x0C */ bool m_bounces;
    /* 0x0D */ bool m_isRunning;
    /* 0x10 */ float m_speed;
    /* 0x14 */ float m_waitTime;
    /* 0x18 */ float m_ease;
    /* 0x1C */ unsigned char m_turnsWithPath;
    /* 0x20 */ RwV3d m_angles;
    /* 0x2C */ IMoveUpdateData m_update;
};

// 0x8004038C
IMove* CreateIMoveSpline(GameObject* a_object, PartData* a_data) {
    IMoveSpline* part = (IMoveSpline*)MemAlloc(sizeof(IMoveSpline), 0);
    new (part) IMoveSpline;
    part->SetOwner(a_object);
    if (a_data != 0) {
        IMoveSplineData* data = reinterpret_cast<IMoveSplineData*>(a_data);
        part->SetSpline(data->m_splineName);
        part->SetSplinePosition(data->m_splinePosition);
        if (data->m_bounces) {
            //! @bug: has no effect: Update tests MOVE_STATE_SPLINE_BOUNCE, not this script flag. Nothing to see in
            //! the game: only the whirlpools of Jellyfish Jamboree set it, and their paths are closed
#if FIX_BUGS
            part->SetFlags(MOVE_STATE_SPLINE_BOUNCE);
#else
            part->SetScriptFlags(MOVE_OPT_SPLINE_UNK40);
#endif
        }
        if (!data->m_isRunning) {
            part->SetGoing(true);
        }
        part->SetSpeed(data->m_speed);
        part->SetWaitTime(data->m_waitTime);
        part->SetEase(data->m_ease);
        part->SetTurnsWithPath(data->m_turnsWithPath != 0);
        float radians = 0.017453292f;
        Vector3 angles(data->m_angles.x * radians, data->m_angles.y * radians, data->m_angles.z * radians);
        part->SetAngles(reinterpret_cast<const RwV3d*>(&angles));
        part->SetUpdateData(&data->m_update);
    }
    return part;
}

// 0x80040540
void IMoveSpline::Release() {
    IMove::Release();
}

// 0x80040560
IMoveSpline::IMoveSpline() {
    m_splinePosition = 0.0f;
    m_targetPosition = 0.0f;
    m_waitTime = -1.0f;
    m_waitLeft = 0.0f;
    m_speed = 0.0f;
    m_ease = 0.0f;
    m_isGoing = false;
    m_hasSignalledDone = true;
    m_turnsWithPath = false;
    m_angles.x = m_angles.y = m_angles.z = 0.0f;
    m_scale.x = m_scale.y = m_scale.z = 1.0f;
    m_acceleration = 0.0f;
    m_deceleration = 0.0f;
    m_currentSpeed = 0.0f;
}

// 0x80040624
void IMoveSpline::SetOwner(GameObject* a_object) {
    IComponent::m_owner = a_object;
    Matrix matrix;
    CopyMatrix(matrix, a_object->m_frame->modelling);
    MatrixGetScale(&matrix, &m_scale);
}

// 0x800406E8
Spline* IMoveSpline::GetSpline() {
    Spline* path = static_cast<Spline*>(GetObject(m_spline));
    if (path == 0) {
        GameObject* object;
        if (m_splineName.Length() != 0 && (object =
                                           IComponent::m_owner->m_world->FindObject(m_splineName.m_chars)) != 0 &&
            (object->m_typeFlags & TYPE_FLAG_SPLINE)) {
            path = static_cast<Spline*>(object);
        }
        if (path == 0) {
            return 0;
        }
        m_spline = path;
    }
    return path;
}

static inline void Rotate(Vector3& a_vector, const RtQuat& a_quat) {
    float xx = a_quat.imag.x * a_quat.imag.x;
    float xy = a_quat.imag.x * a_quat.imag.y;
    float xz = a_quat.imag.x * a_quat.imag.z;
    float xw = a_quat.imag.x * a_quat.real;
    float yy = a_quat.imag.y * a_quat.imag.y;
    float yz = a_quat.imag.y * a_quat.imag.z;
    float yw = a_quat.imag.y * a_quat.real;
    float zz = a_quat.imag.z * a_quat.imag.z;
    float zw = a_quat.imag.z * a_quat.real;
    float rx = 1.0f - 2.0f * (yy + zz);
    float ry = 2.0f * (xy + zw);
    float rz = 2.0f * (xz - yw);
    float ux = 2.0f * (xy - zw);
    float uy = 1.0f - 2.0f * (xx + zz);
    float uz = 2.0f * (yz + xw);
    float ax = 2.0f * (xz + yw);
    float ay = 2.0f * (yz - xw);
    float az = 1.0f - 2.0f * (xx + yy);
    float newX = rx * a_vector.x + ux * a_vector.y + ax * a_vector.z;
    float newY = ry * a_vector.x + uy * a_vector.y + ay * a_vector.z;
    float newZ = rz * a_vector.x + uz * a_vector.y + az * a_vector.z;
    a_vector.x = newX;
    a_vector.y = newY;
    a_vector.z = newZ;
}

static inline float GetAngle(const float& a_angle) {
    return a_angle;
}

static inline float GetSplineLength(const Spline* a_path) {
    return a_path->m_length;
}

// Eases a fraction (0-1) in and out; a_ease (0-1) is how much
static inline float EaseInOut(float a_fraction, float a_ease) {
    float cosine = cos(3.1415927f * a_fraction);
    return a_ease * ((-0.5f * cosine + 0.5f) - a_fraction) + a_fraction;
}

// 0x800407A4
void IMoveSpline::Update(float a_dt) {
    IMove::Update(a_dt);
    Spline* path = GetSpline();
    if (path == 0) {
        return;
    }
    if (m_isGoing) {
        // Going to the target
        float left = m_hasSignalledDone ? 0.0f : path->GetDistanceBetween(m_splinePosition, m_targetPosition);
        float dist = fabsf(left);
        if (dist > 0.0f) {
            if (left * m_currentSpeed < 0.0f) {
                // Going the wrong way: slows down
                if (m_deceleration < 0.001f) {
                    m_currentSpeed = 0.0f;
                } else if (m_currentSpeed < 0.0f) {
                    m_currentSpeed += m_deceleration * a_dt;
                } else {
                    m_currentSpeed -= m_deceleration * a_dt;
                }
            } else {
                bool stopping = false;
                if (m_deceleration > 0.0f) {
                    // Slows down if it'd overshoot otherwise
                    float place = fabsf(m_currentSpeed) / m_deceleration;
                    if (dist <= place * fabsf(m_currentSpeed) - place * ((0.5f * m_deceleration) * place)) {
                        stopping = true;
                        if (m_currentSpeed < 0.0f) {
                            m_currentSpeed += m_deceleration * a_dt;
                        } else {
                            m_currentSpeed -= m_deceleration * a_dt;
                        }
                    }
                }
                if (!stopping) {
                    float top = m_speed;
                    if (fabsf(m_currentSpeed) < top) {
                        if (m_acceleration > 0.0f) {
                            if (left < 0.0f) {
                                m_currentSpeed -= m_acceleration * a_dt;
                                if (m_currentSpeed < -m_speed) {
                                    m_currentSpeed = -m_speed;
                                }
                            } else {
                                m_currentSpeed += m_acceleration * a_dt;
                                if (m_currentSpeed > m_speed) {
                                    m_currentSpeed = m_speed;
                                }
                            }
                        } else {
                            if (left < 0.0f) {
                                top = -top;
                            }
                            m_currentSpeed = top;
                        }
                    } else if (fabsf(m_currentSpeed) - top > 1e-6f) {
                        if (left < 0.0f) {
                            top = -top;
                        }
                        m_currentSpeed = top;
                    }
                }
            }
            path->Advance(m_currentSpeed * a_dt, &m_splinePosition);
            if (left * path->GetDistanceBetween(m_splinePosition, m_targetPosition) <= 0.0f) {
                m_splinePosition = m_targetPosition;
                Send("DONE");
                m_hasSignalledDone = true;
            }
        }
    } else {
        m_waitLeft -= a_dt;
        float top = m_speed;
        if (top > 0.001f && m_waitLeft < 0.0f) {
            if (fabsf(top - fabsf(m_currentSpeed)) > 0.0001f) {
                float accel = m_acceleration;
                if (accel < 0.01f) {
                    if (m_currentSpeed < 0.0f) {
                        top = -top;
                    }
                    m_currentSpeed = top;
                } else {
                    if (m_currentSpeed < 0.0f) {
                        top = -top;
                    }
                    if (m_currentSpeed < top) {
                        m_currentSpeed += accel * a_dt;
                        if (m_currentSpeed > top) {
                            m_currentSpeed = top;
                        }
                    } else {
                        m_currentSpeed -= accel * a_dt;
                        if (m_currentSpeed < top) {
                            m_currentSpeed = top;
                        }
                    }
                }
            }
            if (!path->Advance(m_currentSpeed * a_dt, &m_splinePosition)) {
                // Ran off an end: it comes back
                m_currentSpeed = -m_currentSpeed;
                Send("BOUNCE");
                if (HasFlags(MOVE_STATE_SPLINE_BOUNCE)) {
                    m_waitLeft = m_waitTime;
                } else {
                    m_speed = 0.0f;
                }
            }
        }
    }
    float place;
    if (!path->m_closed && m_ease > 0.01f) {
        float fraction = path->GetDistanceTo(m_splinePosition) / GetSplineLength(path);
        place = path->GetPlaceAt(EaseInOut(fraction, m_ease) * GetSplineLength(path));
    } else {
        place = m_splinePosition;
    }
    GameObject* object = IComponent::m_owner;
    Matrix matrix;
    matrix.flags = 0;
    if (m_turnsWithPath) {
        RtQuat rotation;
        Vector3 point;
        Vector3 dir;
        Vector3 up(0.0f, 1.0f, 0.0f);
        path->GetPosition(place, &point);
        path->GetDirection(place, &dir);
        QuatFromAxisAngle(&rotation, (RwV3d*)&dir, path->GetAngle(place), 1);
        Rotate(up, rotation);
        
        const Vector3& ahead = point + dir;
        TransformLookAt((Transform*)&matrix, &point, &ahead, &up);
        if (fabsf(m_angles.y) > 0.001f) {
            TurnAboutY(matrix, GetAngle(m_angles.y));
        }
        if (fabsf(m_angles.x) > 0.001f) {
            TurnAboutX(matrix, GetAngle(m_angles.x));
        }
        if (fabsf(m_angles.z) > 0.001f) {
            TurnAboutZ(matrix, GetAngle(m_angles.z));
        }
        matrix.right.x *= m_scale.x;
        matrix.right.y *= m_scale.x;
        matrix.right.z *= m_scale.x;
        matrix.up.x *= m_scale.y;
        matrix.up.y *= m_scale.y;
        matrix.up.z *= m_scale.y;
        matrix.at.x *= m_scale.z;
        matrix.at.y *= m_scale.z;
        matrix.at.z *= m_scale.z;
    } else {
        Vector3 point;
        path->GetPosition(place, &point);
        CopyMatrix(matrix, object->m_frame->modelling);
        matrix.pos.x = point.x;
        matrix.pos.y = point.y;
        matrix.pos.z = point.z;
    }
    ICollide* collision = IComponent::m_owner->m_collide;
    if (collision != 0) {
        collision->Move(&matrix, m_turnsWithPath, false);
    } else {
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(object->m_frame, &matrix, 0);
    }
}

// Named after their script functions (real); the gmf prefix is made up

// 0x80041138
// IMoveSplineSetSpline(name)
int gmfIMoveSplineSetSpline(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 4)) {
        GM_CHECK_STRING_PARAM(name, 0);
        static_cast<IMoveSpline*>(object->m_move)->SetSpline(name);
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004121C
// IMoveSplineSetPosition(place): a point's index plus the fraction to the next
int gmfIMoveSplineSetPosition(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 4)) {
        GM_CHECK_FLOAT_PARAM(place, 0);
        static_cast<IMoveSpline*>(object->m_move)->SetSplinePosition(place);
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80041334
// IMoveSplineSetNormalisedPosition(fraction): puts it that far along the path
int gmfIMoveSplineSetNormalisedPosition(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 4)) {
        GM_CHECK_FLOAT_PARAM(fraction, 0);
        IMoveSpline* part = static_cast<IMoveSpline*>(object->m_move);
        Spline* path = part->GetSpline();
        if (path != 0) {
            float place = 0.0f;
            path->Advance(fraction * path->m_length, &place);
            part->SetSplinePosition(place);
            a_thread->PushInt(1);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x80041518
// IMoveSplineGoto(place, speed, accel = -1, decel = -1): sends it to a place on the path. Returns
// the part, which signals "GOTO", then "DONE" when it gets there.
int gmfIMoveSplineGoto(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 4)) {
        IMoveSpline* part = static_cast<IMoveSpline*>(object->m_move);
        GM_CHECK_FLOAT_PARAM(place, 0);
        float speed = a_thread->ParamFloat(1, part->m_speed);
        float accel = a_thread->ParamFloat(2, -1.0f);
        float decel = a_thread->ParamFloat(3, -1.0f);
        part->m_isGoing = true;
        part->m_targetPosition = place;
        part->m_speed = speed;
        part->m_acceleration = accel > s_minSplineStartAcceleration ? accel : s_minSplineStartAcceleration;
        part->m_deceleration = decel > s_minSplineDeceleration ? decel : s_minSplineDeceleration;
        part->Send("GOTO");
        part->m_hasSignalledDone = false;
        a_thread->PushUser(part->GetUserObject());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004178C
// IMoveSplineStart(speed = 1, accel = -1, ease = 1, bounce = 1, wait = 0): starts it running along
// the path (backwards if speed is negative)
int gmfIMoveSplineStart(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 4)) {
        float speed = a_thread->ParamFloat(0, 1.0f);
        float accel = a_thread->ParamFloat(1, -1.0f);
        float ease = a_thread->ParamFloat(2, 1.0f);
        int bounce = a_thread->ParamInt(3, 1);
        float wait = a_thread->ParamFloat(4, 0.0f);
        IMoveSpline* part = static_cast<IMoveSpline*>(object->m_move);
        part->m_isGoing = false;
        part->m_speed = fabsf(speed);
        if (fabsf(part->m_currentSpeed) < 0.01f) {
            part->m_currentSpeed = 0.01f;
        }
        if (speed < 0.0f) {
            part->m_currentSpeed = -part->m_currentSpeed;
        }
        part->m_acceleration = accel > s_minSplineAcceleration ? accel : s_minSplineAcceleration;
        part->m_ease = ease;
        part->ClearFlags(MOVE_STATE_SPLINE_BOUNCE);
        if (bounce != 0) {
            part->SetFlags(MOVE_STATE_SPLINE_BOUNCE);
        }
        part->m_waitTime = wait;
        part->Send("START");
        a_thread->PushUser(part->GetUserObject());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80041AF4
// IMoveSplineStop(time = 0): brings it to a stop over the given time
int gmfIMoveSplineStop(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 4)) {
        float time = a_thread->ParamFloat(0, 0.0f);
        IMoveSpline* part = static_cast<IMoveSpline*>(object->m_move);
        part->m_isGoing = true;
        part->m_speed = 0.0f;
        part->m_targetPosition = part->m_splinePosition;
        if (fabsf(part->m_currentSpeed) > 0.001f) {
            Spline* path = part->GetSpline();
            //! @bug: the path isn't checked for NULL (Update and the others do check it). Doesn't happen in
            //! the game: both scripts that call this have a path set
#if FIX_BUGS
            // Without a path it stops where it is
            if (path != 0) {
                path->Advance(part->m_currentSpeed * time, &part->m_targetPosition);
            }
#else
            path->Advance(part->m_currentSpeed * time, &part->m_targetPosition);
#endif
            float decel;
            if (time < 0.01f) {
                decel = 0.0f;
            } else {
                decel = fabsf(part->m_currentSpeed) / time;
            }
            part->m_deceleration = decel;
        } else {
            part->m_currentSpeed = 0.0f;
        }
        part->Send("STOP");
        part->m_hasSignalledDone = false;
        a_thread->PushUser(part->GetUserObject());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80041D50
// IMoveSplineSetSpeed(speed = 1)
int gmfIMoveSplineSetSpeed(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 4)) {
        float speed = a_thread->ParamFloat(0, 1.0f);
        static_cast<IMoveSpline*>(object->m_move)->SetSpeed(speed);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry s_IMoveSplineLib[] = {
    {"IMoveSplineSetSpline", gmfIMoveSplineSetSpline},
    {"IMoveSplineSetPosition", gmfIMoveSplineSetPosition},
    {"IMoveSplineSetNormalisedPosition", gmfIMoveSplineSetNormalisedPosition},
    {"IMoveSplineGoto", gmfIMoveSplineGoto},
    {"IMoveSplineStart", gmfIMoveSplineStart},
    {"IMoveSplineStop", gmfIMoveSplineStop},
    {"IMoveSplineSetSpeed", gmfIMoveSplineSetSpeed},
};

// 0x80041E40
void BindIMoveSplineLib(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, s_IMoveSplineLib, ARRAY_SIZE(s_IMoveSplineLib));
}
