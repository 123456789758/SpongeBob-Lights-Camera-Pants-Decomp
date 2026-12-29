// The file name is made up (the original's isn't known).
// The movement part that follows key frames: it runs along the keys (looping, or there and back),
// or goes to a key when a script says so, moving, turning and scaling the object between them. Then
// its script functions.
// The gmf functions' names are real (scripts); the other names are made up, and the functions whose
// purpose is unknown keep their address names.
#include "engine/objects/parts/IMoveFrame.h"
#include "engine/objects/parts/MoveHelpers.h"
#include "engine/macros.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/MatrixUtil.h"
#include "engine/math/Vector3Normalize.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>

// What the object's data gives the part
struct IMoveFrameData {
    /* 0x00 */ int m_kind;
    /* 0x04 */ bool m_loops;  // otherwise it goes there and back
    /* 0x05 */ bool m_isRunning;
    /* 0x08 */ float m_speed;
    /* 0x0C */ float m_waitTime;
    /* 0x10 */ float m_ease;
    /* 0x14 */ float m_rotSpeed;
    /* 0x18 */ IMoveUpdateData m_update;
};

struct IMoveFrameKeysChunk : public ObjectDataChunk {
    /* 0x08 */ int m_count;
    /* 0x0C */ IMoveFrameKeyData* m_keys;
};

// 0x8003A04C
IMove* CreateIMoveFrame(GameObject* a_object, PartData* a_data, ObjectData* a_objectData) {
    IMoveFrame* part = (IMoveFrame*)MemAlloc(sizeof(IMoveFrame), 0);
    new (part) IMoveFrame;
    part->SetOwner(a_object);
    if (a_data != 0) {
        IMoveFrameData* data = reinterpret_cast<IMoveFrameData*>(a_data);
        part->SetSpeed(data->m_speed);
        part->SetWaitTime(data->m_waitTime);
        part->SetRotSpeed(data->m_rotSpeed);
        if (!data->m_loops) {
            part->SetScriptFlags(MOVE_OPT_THERE_AND_BACK);
        }
        IMoveFrameKeysChunk* keys = static_cast<IMoveFrameKeysChunk*>(a_objectData->FindChunk(0xA0005));
        if (keys != 0) {
            part->SetKeys(keys->m_keys, keys->m_count);
        } else {
            part->SetKeys(0, 0);
        }
        if (!data->m_isRunning) {
            part->SetGoing(true);
        }
        part->SetEase(data->m_ease);
        part->SetUpdateData(&data->m_update);
    }
    return part;
}

// 0x8003A200
void IMoveFrame::Release() {
    if (m_keys != 0) {
        MemFree(m_keys);
    }
    IMove::Release();
}

// 0x8003A240
IMoveFrame::IMoveFrame() {
    unk80 = 0.0f;
    m_speed = 0.0f;
    m_waitTime = -1.0f;
    m_waitLeft = 0.0f;
    m_ease = 0.0f;
    m_keyCount = 0;
    m_keys = 0;
    m_isGoing = false;
    m_distance = 0.0f;
    m_length = 0.0f;
    m_returnLength = 0.0f;
    m_rotSpeed = 1.0f;
    m_targetDistance = 0.0f;
    m_acceleration = -1.0f;
    m_deceleration = -1.0f;
    m_currentSpeed = 0.0f;
    m_hasSignalledDone = true;
    m_bounce = 0.0f;
    m_bouncesLeft = 0;
    m_isPlaced = false;
}

// 0x8003A2F0
void IMoveFrame::SetFactor(float a_factor) {
    float length;
    if (!HasScriptFlags(MOVE_OPT_THERE_AND_BACK)) {
        length = m_length + m_returnLength;
    } else {
        length = 2.0f * m_length;
    }
    m_distance = m_targetDistance = length * a_factor;
}

// 0x8003A370
void IMoveFrame::GotoFactor(float a_factor) {
    float length;
    if (!HasScriptFlags(MOVE_OPT_THERE_AND_BACK)) {
        length = m_length + m_returnLength;
    } else {
        length = 2.0f * m_length;
    }
    m_targetDistance = length * a_factor;
}

// 0x8003A3EC
void IMoveFrame::SetGoing(bool a_isGoing) {
    m_isGoing = a_isGoing;
}

// 0x8003A3F4
void IMoveFrame::MoveKeys(const RwMatrixTag* a_matrix) {
    if (m_keyCount == 0) {
        return;
    }
    Matrix first;
    first.flags = 0;
    MatrixFromQuat(&first, &m_keys[0].m_rotation);
    first.pos = m_keys[0].m_position;
    Matrix offset;
    offset.flags = 0;
    TransformInvertMultiply((Transform*)&offset, (Transform*)&first, (const Transform*)a_matrix);
    for (int i = 0; i < m_keyCount; i++) {
        Matrix keyMatrix;
        keyMatrix.flags = 0;
        MatrixFromQuat(&keyMatrix, &m_keys[i].m_rotation);
        keyMatrix.pos = m_keys[i].m_position;
        MatrixAppend(&keyMatrix, &offset);
        QuatFromMatrix(&m_keys[i].m_rotation, &keyMatrix, 1);
        m_keys[i].m_position = keyMatrix.pos;
    }
    ClearedMatrix matrix;
    matrix = IComponent::m_owner->m_frame->modelling;
    MatrixFromQuat(&matrix, &m_keys[0].m_rotation);
    matrix.pos = m_keys[0].m_position;
    PlaceObject(IComponent::m_owner, &matrix);
}

// 0x8003A614
void IMoveFrame::Update(float a_dt) {
    float lastDistance = m_distance;
    IMove::Update(a_dt);
    if (m_keyCount < 2 || m_length < 0.001f) {
        m_isPlaced = true;
        return;
    }
    Matrix matrix = IComponent::m_owner->m_frame->modelling;
    QuatFromMatrix(&m_rotation, &matrix, 1);
    m_position = matrix.pos;
    // Whether it's between the last key and the first
    bool back = false;
    float pos;
    if (m_isGoing) {
        // Going to the target
        float left = fabsf(m_distance - m_targetDistance);
        if (left > 0.001f || m_bouncesLeft != 0) {
            float stop = -1.0f;
            if (m_deceleration > 0.0f) {
                float fraction = m_currentSpeed / m_deceleration;
                stop = m_currentSpeed * fraction - 0.5f * (fraction * (m_deceleration * fraction));
            }
            if (left > stop) {
                if (m_currentSpeed < m_speed) {
                    if (m_acceleration > 0.0f) {
                        m_currentSpeed += m_acceleration * a_dt;
                    } else {
                        m_currentSpeed = m_speed;
                    }
                }
                if (m_currentSpeed > m_speed) {
                    m_currentSpeed = m_speed;
                }
            } else {
                m_currentSpeed -= m_deceleration * a_dt;
                if (m_currentSpeed < 0.0f) {
                    m_currentSpeed = 0.0f;
                }
            }
            float prev = m_distance;
            if (prev < m_targetDistance) {
                m_distance = m_currentSpeed * a_dt + prev;
                if (m_distance >= m_targetDistance) {
                    m_distance = m_targetDistance;
                    if (m_bouncesLeft != 0 && m_bounce > 0.001f) {
                        m_currentSpeed *= -m_bounce;
                        m_bouncesLeft--;
                        m_distance = m_distance - 0.01f;
                    } else {
                        m_currentSpeed = 0.0f;
                    }
                }
            } else {
                m_distance = prev - m_currentSpeed * a_dt;
                if (m_distance <= m_targetDistance) {
                    m_distance = m_targetDistance;
                    if (m_bouncesLeft != 0 && m_bounce > 0.001f) {
                        m_currentSpeed *= -m_bounce;
                        m_bouncesLeft--;
                        m_distance += 0.01f;
                    } else {
                        m_currentSpeed = 0.0f;
                    }
                }
            }
        } else {
            m_targetDistance = m_distance;
            m_currentSpeed = 0.0f;
            if (!m_hasSignalledDone) {
                m_hasSignalledDone = true;
                Send("DONE");
            }
        }
        pos = m_distance;
        if (HasScriptFlags(MOVE_OPT_THERE_AND_BACK)) {
            if (pos > m_length) {
                pos = 2.0f * m_length - pos;
            }
        } else if (pos > m_length) {
            pos = pos - m_length;
            back = true;
        }
    } else {
        if (!m_hasSignalledDone) {
            m_hasSignalledDone = true;
            Send("DONE");
        }
        float step = a_dt;
        if (m_waitLeft > 0.001f) {
            m_waitLeft -= a_dt;
            if (m_waitLeft < 0.0f) {
                step = -m_waitLeft;
            } else {
                return;
            }
        }
        float prev = m_distance;
        m_distance = m_speed * step + prev;
        if (HasScriptFlags(MOVE_OPT_THERE_AND_BACK)) {
            // There and back
            m_distance = fmod(m_distance, 2.0f * m_length);
            if (prev > m_distance && m_waitTime > 0.0f) {
                m_waitLeft = m_waitTime;
                m_distance = 0.0f;
            }
            pos = m_distance;
            if (pos > m_length) {
                if (prev < m_length && m_waitTime > 0.0f) {
                    m_waitLeft = m_waitTime;
                    pos = m_length;
                }
                pos = 2.0f * m_length - pos;
            }
            // Waits at each key it passes
            if (m_waitTime > 0.0f) {
                if (prev > m_length) {
                    prev = 2.0f * m_length - prev;
                }
                int keyNow = -1;
                int keyThen = -1;
                for (int i = 1; i < m_keyCount; i++) {
                    if (keyNow < 0) {
                        if (keyNow < 0 && m_keys[i].m_distance > pos - 0.001f) {
                            keyNow = i;
                        }
                        if (keyThen < 0 && m_keys[i].m_distance > prev - 0.001f) {
                            keyThen = i;
                        }
                    }
                }
#if AVOID_UB
                // a long step can leave keyThen at -1
                if (keyNow != keyThen && (keyThen >= 0 || m_distance > m_length))
#else
                if (keyNow != keyThen)
#endif
                {
                    if (m_distance > m_length) {
                        pos = m_keys[keyNow].m_distance;
                    } else {
                        pos = m_keys[keyThen].m_distance;
                    }
                    m_waitLeft = m_waitTime;
                }
            }
        } else {
            // Looping
            m_distance = fmod(m_distance, m_length + m_returnLength);
            if (prev > m_distance && m_waitTime > 0.0f) {
                m_waitLeft = m_waitTime;
                m_distance = 0.0f;
            }
            pos = m_distance;
            if (pos > m_length) {
                if (prev < m_length && m_waitTime > 0.0f) {
                    m_waitLeft = m_waitTime;
                    pos = m_length;
                }
                back = true;
                pos = pos - m_length;
            }
            if (m_waitTime > 0.0f && m_distance < m_length) {
                int keyNow = -1;
                int keyThen = -1;
                for (int i = 1; i < m_keyCount; i++) {
                    if (keyNow < 0) {
                        if (keyNow < 0 && m_keys[i].m_distance > pos - 0.001f) {
                            keyNow = i;
                        }
                        if (keyThen < 0 && m_keys[i].m_distance > prev - 0.001f) {
                            keyThen = i;
                        }
                    }
                }
                //! @bug: on the frame it wraps round, keyThen stays -1 and m_keys[-1] is read. Nothing uses
                //! this: no path in the game has a wait time
#if AVOID_UB || FIX_BUGS
                if (keyNow != keyThen && keyThen >= 0)
#else
                if (keyNow != keyThen)
#endif
                {
                    pos = m_keys[keyThen].m_distance;
                    m_waitLeft = m_waitTime;
                }
            }
        }
    }
    if (!m_isPlaced || !(fabsf(m_distance - lastDistance) < 0.001f)) {
        int from = 0;
        int to = 0;
        float fraction;
        if (back) {
            to = 0;
            fraction = pos / m_returnLength;
            from = m_keyCount - 1;
        } else {
            for (int i = 1; i < m_keyCount; i++) {
                if (m_keys[i].m_distance > pos - 0.001f) {
                    from = i - 1;
                    to = i;
                    break;
                }
            }
            float start = m_keys[from].m_distance;
            fraction = (pos - start) / (m_keys[to].m_distance - start);
        }
        if (m_ease > 0.0001f) {
            float linear = fraction;
            fraction = (1.0f - cosf(3.14159f * fraction)) / 2.0f;
            fraction *= m_ease;
            fraction += linear * (1.0f - m_ease);
        }
        const IMoveFrameKey* toKey = &m_keys[to];
        const IMoveFrameKey* fromKey = &m_keys[from];
        RwV3d position;
        position.x = fraction * (toKey->m_position.x - fromKey->m_position.x) + fromKey->m_position.x;
        position.y = fraction * (toKey->m_position.y - fromKey->m_position.y) + fromKey->m_position.y;
        position.z = fraction * (toKey->m_position.z - fromKey->m_position.z) + fromKey->m_position.z;
        RtQuat rotation;
        QuatSlerp(&rotation, &fromKey->m_rotation, &toKey->m_rotation, fraction);
        MatrixFromQuat(&matrix, &rotation);
        matrix.pos = position;
        const RwV3d* fromScale;
        const RwV3d* toScale;
        toScale = &m_keys[to].m_scale;
        fromScale = &m_keys[from].m_scale;
        float scaleX = fraction * (toScale->x - fromScale->x) + fromScale->x;
        float scaleY = fraction * (toScale->y - fromScale->y) + fromScale->y;
        float scaleZ = fraction * (toScale->z - fromScale->z) + fromScale->z;
        matrix.right.x *= scaleX;
        matrix.right.y *= scaleX;
        matrix.right.z *= scaleX;
        matrix.up.x *= scaleY;
        matrix.up.y *= scaleY;
        matrix.up.z *= scaleY;
        matrix.at.x *= scaleZ;
        matrix.at.y *= scaleZ;
        matrix.at.z *= scaleZ;
        ICollide* collision = IComponent::m_owner->m_collide;
        if (collision != 0) {
            if (m_distance != lastDistance) {
                collision->Move(&matrix, false, false);
            }
        } else {
            PlaceObject(IComponent::m_owner, &matrix);
        }
        m_isPlaced = true;
    }
}

static inline void CopyQuat(RtQuat* a_out, const RtQuat* a_quat) {
    a_out->imag.x = a_quat->imag.x;
    a_out->imag.y = a_quat->imag.y;
    a_out->imag.z = a_quat->imag.z;
    a_out->real = a_quat->real;
}

// 0x8003AF98
void IMoveFrame::SetKeys(IMoveFrameKeyData* a_keys, int a_count) {
    m_keys = (IMoveFrameKey*)MemAlloc(a_count * sizeof(IMoveFrameKey), 0);
    for (int i = 0; i < a_count; i++) {
        CopyQuat(&m_keys[i].m_rotation, &a_keys[i].m_rotation);
        m_keys[i].m_position = a_keys[i].m_position;
        m_keys[i].m_scale = a_keys[i].m_scale;
        AddKey(&m_keys[i]);
    }
    ClearedMatrix matrix;
    matrix = IComponent::m_owner->m_frame->modelling;
    if (a_count != 0) {
        MatrixFromQuat(&matrix, &m_keys[0].m_rotation);
        matrix.pos = m_keys[0].m_position;
        float scale = m_keys[0].m_scale.x;
        matrix.right.x *= scale;
        matrix.right.y *= scale;
        matrix.right.z *= scale;
        scale = m_keys[0].m_scale.y;
        matrix.up.x *= scale;
        matrix.up.y *= scale;
        matrix.up.z *= scale;
        scale = m_keys[0].m_scale.z;
        matrix.at.x *= scale;
        matrix.at.y *= scale;
        matrix.at.z *= scale;
        PlaceObject(IComponent::m_owner, &matrix);
    }
}

static inline float GetDistanceBetween(Vector3 a_first, const Vector3& a_second) {
    a_first -= a_second;
    return sqrtf(a_first.LengthSquared());
}

// The angle between two unit axes
static inline float GetAngle(const RwV3d& a_first, const RwV3d& a_second) {
    float dot = a_first.x * a_second.x + a_first.y * a_second.y + a_first.z * a_second.z;
    if (dot > 1.0f) {
        dot = 1.0f;
    }
#if AVOID_UB
    // rounding can take it below -1 too, where acos has no answer
    if (dot < -1.0f) {
        dot = -1.0f;
    }
#endif
    return acos(dot);
}

// 0x8003B1E8
void IMoveFrame::AddKey(IMoveFrameKey* a_key) {
    if (m_keyCount != 0) {
        // The length from the last key
        IMoveFrameKey* last = &m_keys[m_keyCount - 1];
        Vector3 lastPos = last->m_position;
        RtQuat from;
        CopyQuat(&from, &last->m_rotation);
        Vector3 pos = a_key->m_position;
        RtQuat to;
        CopyQuat(&to, &a_key->m_rotation);
        float distance = GetDistanceBetween(pos, lastPos);
        if (distance < 0.001f) {
            Matrix fromMatrix;
            fromMatrix.flags = 0;
            MatrixFromQuat(&fromMatrix, &from);
            Matrix toMatrix;
            toMatrix.flags = 0;
            MatrixFromQuat(&toMatrix, &to);
            float turn = GetAngle(fromMatrix.at, toMatrix.at);
            float right = GetAngle(fromMatrix.right, toMatrix.right);
            float up = GetAngle(fromMatrix.up, toMatrix.up);
            if (turn < right) {
                turn = right;
            }
            if (turn < up) {
                turn = up;
            }
            turn /= m_rotSpeed;
            if (turn > 0.0f) {
                m_length += turn;
            } else {
                m_length += GetDistanceBetween(a_key->m_scale, m_keys[m_keyCount - 1].m_scale);
            }
        } else {
            m_length += distance;
        }
        // The length back to the first key
        IMoveFrameKey* first = m_keys;
        Vector3 firstPos = first->m_position;
        CopyQuat(&from, &first->m_rotation);
        Vector3 endPos = a_key->m_position;
        CopyQuat(&to, &a_key->m_rotation);
        distance = GetDistanceBetween(endPos, firstPos);
        if (distance < 0.001f) {
            Matrix fromMatrix;
            fromMatrix.flags = 0;
            MatrixFromQuat(&fromMatrix, &from);
            Matrix toMatrix;
            toMatrix.flags = 0;
            MatrixFromQuat(&toMatrix, &to);
            float turn = GetAngle(fromMatrix.at, toMatrix.at);
            float right = GetAngle(fromMatrix.right, toMatrix.right);
            float up = GetAngle(fromMatrix.up, toMatrix.up);
            if (turn < right) {
                turn = right;
            }
            if (turn < up) {
                turn = up;
            }
            turn /= m_rotSpeed;
            if (turn > 0.0f) {
                m_returnLength = turn;
            } else {
                m_returnLength = GetDistanceBetween(a_key->m_scale, m_keys->m_scale);
            }
        } else {
            m_returnLength = distance;
        }
    }
    a_key->m_distance = m_length;
    m_keyCount++;
}

// 0x8003B99C
void IMoveFrame::RecalculateLengths() {
    int count = m_keyCount;
    if (count != 0) {
        m_length = 0.0f;
        m_keyCount = 0;
        for (int i = 0; i < count; i++) {
            AddKey(&m_keys[i]);
        }
    }
}

// Named after their script functions (real); the gmf prefix is made up

// 0x8003BA20
// IMoveFrameSetFrame(key = 1): puts it at a key, counted from 1
int gmfIMoveFrameSetFrame(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 2)) {
        int key = a_thread->ParamInt(0, 1);
#if AVOID_UB
        // a key the path doesn't have is ignored
        if (key >= 1 && key <= static_cast<IMoveFrame*>(object->m_move)->m_keyCount) {
            static_cast<IMoveFrame*>(object->m_move)->SetFrame(key - 1);
        }
#else
        static_cast<IMoveFrame*>(object->m_move)->SetFrame(key - 1);
#endif
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003BB18
// IMoveFrameSetFactor(f = 1): puts it at a point along the path
int gmfIMoveFrameSetFactor(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 2)) {
        float factor = a_thread->ParamFloat(0, 1.0f);
        static_cast<IMoveFrame*>(object->m_move)->SetFactor(factor);
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003BC38
// IMoveFrameGoto(key = 1, speed, accel = -1, decel = -1, bounce = 0, bounces = 0): sends it to a
// key. Returns the part, which signals "GOTO", then "DONE" when it gets there.
int gmfIMoveFrameGoto(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 2)) {
        IMoveFrame* part = static_cast<IMoveFrame*>(object->m_move);
        int key = a_thread->ParamInt(0, 1);
        float speed = a_thread->ParamFloat(1, part->m_speed);
        float accel = a_thread->ParamFloat(2, -1.0f);
        float decel = a_thread->ParamFloat(3, -1.0f);
        float bounce = a_thread->ParamFloat(4, 0.0f);
        int bounces = a_thread->ParamInt(5, 0);
#if AVOID_UB
        // a key the path doesn't have is ignored
        if (key >= 1 && key <= part->m_keyCount) {
            part->Goto(key - 1);
        }
#else
        part->Goto(key - 1);
#endif
        part->m_speed = speed;
        part->m_acceleration = accel;
        part->m_deceleration = decel;
        part->m_bounce = bounce;
        part->m_bouncesLeft = bounces;
        part->Send("GOTO");
        part->m_hasSignalledDone = false;
        a_thread->PushUser(part->GetUserObject());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003BF98
// IMoveFrameGotoFactor(f = 0, speed, accel = -1, decel = -1, bounce = 0, bounces = 0): sends it to a
// point along the path
int gmfIMoveFrameGotoFactor(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 2)) {
        IMoveFrame* part = static_cast<IMoveFrame*>(object->m_move);
        float factor = a_thread->ParamFloat(0, 0.0f);
        float speed = a_thread->ParamFloat(1, part->m_speed);
        float accel = a_thread->ParamFloat(2, -1.0f);
        float decel = a_thread->ParamFloat(3, -1.0f);
        float bounce = a_thread->ParamFloat(4, 0.0f);
        int bounces = a_thread->ParamInt(5, 0);
        part->GotoFactor(factor);
        part->m_speed = speed;
        part->m_acceleration = accel;
        part->m_deceleration = decel;
        part->m_bounce = bounce;
        part->m_bouncesLeft = bounces;
        part->Send("GOTO");
        part->m_hasSignalledDone = false;
        a_thread->PushUser(part->GetUserObject());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003C320
// IMoveFrameStop(time = 0): brings it to a stop over the given time
int gmfIMoveFrameStop(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 2)) {
        float time = a_thread->ParamFloat(0, 0.0f);
        IMoveFrame* part = static_cast<IMoveFrame*>(object->m_move);
        if (!part->m_isGoing) {
            part->m_isGoing = true;
            part->m_currentSpeed = part->m_speed;
            part->m_targetDistance = part->m_length;
            if (part->m_distance > part->m_length) {
                if (part->HasScriptFlags(MOVE_OPT_THERE_AND_BACK)) {
                    part->m_distance = fmod(part->m_distance, 2.0f * part->m_length);
                    part->m_targetDistance = 0.0f;
                } else {
                    part->m_distance = 0.0f;
                }
            }
        }
        if (part->m_currentSpeed > 0.001f) {
            if (part->m_targetDistance > part->m_distance) {
                part->m_targetDistance = part->m_currentSpeed * time + part->m_distance;
                if (part->m_targetDistance > part->m_length) {
                    part->m_targetDistance = part->m_length;
                }
            } else {
                part->m_targetDistance = part->m_distance - part->m_currentSpeed * time;
                if (part->m_targetDistance < 0.0f) {
                    part->m_targetDistance = 0.0f;
                }
            }
            part->m_deceleration = part->m_currentSpeed / time;
        } else {
            part->m_targetDistance = part->m_distance;
            part->m_currentSpeed = 0.0f;
        }
        part->Send("STOP");
        part->m_hasSignalledDone = false;
        a_thread->PushUser(part->GetUserObject());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003C574
// IMoveFrameStart(speed = 1, ease = 1, loop = 1, wait = 0): starts it running along the path
int gmfIMoveFrameStart(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 2)) {
        float speed = a_thread->ParamFloat(0, 1.0f);
        float ease = a_thread->ParamFloat(1, 1.0f);
        int loop = a_thread->ParamInt(2, 1);
        float wait = a_thread->ParamFloat(3, 0.0f);
        IMoveFrame* part = static_cast<IMoveFrame*>(object->m_move);
        part->m_isGoing = false;
        part->m_speed = speed;
        part->m_ease = ease;
        //! @bug: loop does nothing: there-and-back is read from MOVE_OPT_THERE_AND_BACK, not this state flag.
        //! In The Tide Piper the cages, started with 0, go round the arena instead of back and forth
#if FIX_BUGS
        part->ClearScriptFlags(MOVE_OPT_THERE_AND_BACK);
        if (loop == 0) {
            part->AddScriptFlags(MOVE_OPT_THERE_AND_BACK);
        }
#else
        part->ClearFlags(MOVE_STATE_FRAME_UNK40);
        if (loop == 0) {
            part->SetFlags(MOVE_STATE_FRAME_UNK40);
        }
#endif
        part->m_waitTime = wait;
        part->Send("START");
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003C7D8
// IMoveFrameSetSpeed(speed = 1)
int gmfIMoveFrameSetSpeed(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 2)) {
        float speed = a_thread->ParamFloat(0, 1.0f);
        static_cast<IMoveFrame*>(object->m_move)->SetSpeed(speed);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003C8C8
// IMoveFrameSetRotSpeed(degrees = 1)
int gmfIMoveFrameSetRotSpeed(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && HasMovePart(object, 2)) {
        float degrees = a_thread->ParamFloat(0, 1.0f);
        static_cast<IMoveFrame*>(object->m_move)->SetRotSpeed(degrees);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry s_IMoveFrameLib[] = {
    {"IMoveFrameSetFrame", gmfIMoveFrameSetFrame},
    {"IMoveFrameSetFactor", gmfIMoveFrameSetFactor},
    {"IMoveFrameGoto", gmfIMoveFrameGoto},
    {"IMoveFrameGotoFactor", gmfIMoveFrameGotoFactor},
    {"IMoveFrameStop", gmfIMoveFrameStop},
    {"IMoveFrameStart", gmfIMoveFrameStart},
    {"IMoveFrameSetSpeed", gmfIMoveFrameSetSpeed},
    {"IMoveFrameSetRotSpeed", gmfIMoveFrameSetRotSpeed},
};

// 0x8003C9B8
void BindIMoveFrameLib(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, s_IMoveFrameLib, ARRAY_SIZE(s_IMoveFrameLib));
}
