// The file name is made up (the original's isn't known).
// IMove, the base of the movement parts, and its jitter (a random shake of the object's model,
// fading in and out). Then the script functions of all movement parts.
// The gmf functions' names are real (scripts); the other names are made up, and the functions whose
// purpose is unknown keep their address names.
#include "engine/objects/parts/IMove.h"
#include "engine/macros.h"
#include "engine/objects/parts/IMoveJitter.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IMoveFrame.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/memory/EngineHeap.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include <math.h>
#include <new>
#include <stdlib.h>

extern gmType GM_GAMEOBJECT;

inline Vector3::Vector3() {}

// 0x80031DC8
IMove::IMove() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    m_flags = 0;
    m_scriptFlags = 0;
    m_isRootTurnCleared = true;
    m_isRootMoveCleared = true;
    m_rootMove.x = m_rootMove.y = m_rootMove.z = 0.0f;
    m_rootTurn.imag.x = m_rootTurn.imag.y = m_rootTurn.imag.z = 0.0f;
    m_rootTurn.real = 1.0f;
    m_jitter = 0;
    m_position.x = m_position.y = m_position.z = 0.0f;
}

// 0x80031EA8
void IMove::Release() {
    if (m_jitter != 0) {
        MemFree(m_jitter);
    }
    this->~IMove();
    MemFree(this);
}

// 0x80031F00
void IMove::Update(float a_dt) {
    UpdateMoveJitter(this, a_dt);
}

// The limits of a jitter's fade in, fade out, interval and smoothing
#pragma explicit_zero_data on
float s_minJitterFadeIn = 0.0f;
float s_minJitterFadeOut = 0.0f;
float s_minJitterInterval = 0.0f;
float s_minJitterSmoothness = 0.0f;
#pragma explicit_zero_data off
float s_maxJitterSmoothness = 1.0f;

// Sets a jitter's times and starts it. Inlined everywhere, like SetJitterSize.
void SetJitterTimes(IMoveJitter* a_jitter, float a_fadeIn, float a_time, float a_fadeOut, float a_interval,
                    float a_smooth) {
    float fadeInTime = s_minJitterFadeIn > a_fadeIn ? s_minJitterFadeIn : a_fadeIn;
    float fadeOutTime = s_minJitterFadeOut > a_fadeOut ? s_minJitterFadeOut : a_fadeOut;
    // No fade in if it's running already
    a_jitter->m_fadeInTime = a_jitter->m_time >= 0.0f ? 0.0f : fadeInTime;
    a_jitter->m_fadeOutTime = fadeOutTime;
    a_jitter->m_endTime = a_time < 0.0f ? -1.0f : fadeOutTime + (fadeInTime + a_time);
    a_jitter->m_time = 0.0f;
    float period = a_interval > s_minJitterInterval ? a_interval : s_minJitterInterval;
    a_jitter->m_interval = period;
    a_jitter->m_offsetTime = period;
    a_jitter->m_smoothness = a_interval > 0.1f ? Clamp(a_smooth, s_minJitterSmoothness, s_maxJitterSmoothness) :
        0.0f;
}

void SetJitterSize(IMoveJitter* a_jitter, const Vector3* a_size) {
    // The step is picked so that the largest axis fits in a byte
    int axis = a_size->DominantAxis();
    unsigned int largest = 100.0f * fabsf((*a_size)[axis]);
    unsigned char bits = 0;
    while (largest >>= 1) {
        bits++;
    }
    a_jitter->m_sizeShift = bits + 1;
    float scale = 100.0f / (float)(1 << a_jitter->m_sizeShift);
    a_jitter->m_sizeX = scale * (255.0f * fabsf(a_size->x));
    a_jitter->m_sizeY = scale * (255.0f * fabsf(a_size->y));
    a_jitter->m_sizeZ = scale * (255.0f * fabsf(a_size->z));
    a_jitter->m_offset.z = 0.0f;
    a_jitter->m_offset.y = 0.0f;
    a_jitter->m_offset.x = 0.0f;
}

static inline void RandomOffset(RwV3d* a_out, const Vector3& a_size, float a_scale) {
    a_out->x = a_scale * RandRange(-a_size.x, a_size.x);
    a_out->y = a_scale * RandRange(-a_size.y, a_size.y);
    a_out->z = a_scale * RandRange(-a_size.z, a_size.z);
}

// 0x80031F20
bool UpdateJitter(IMoveJitter* a_jitter, float a_dt) {
    if (!(a_jitter->m_time >= 0.0f)) {
        return false;
    }
    a_jitter->m_time += a_dt;
    float time = a_jitter->m_time;
    if (a_jitter->m_endTime >= 0.0f && time >= a_jitter->m_endTime) {
        a_jitter->m_time = -1.0f;
        return false;
    }
    if (a_jitter->m_interval >= 0.01f) {
        // Picks a new offset only every m_interval
        a_jitter->m_offsetTime += a_dt;
        if (a_jitter->m_offsetTime < a_jitter->m_interval) {
            return true;
        }
        a_jitter->m_offsetTime = 0.0f;
        a_jitter->m_lastOffset.x = a_jitter->m_offset.x;
        a_jitter->m_lastOffset.y = a_jitter->m_offset.y;
        a_jitter->m_lastOffset.z = a_jitter->m_offset.z;
        time += a_jitter->m_interval;
    }
    // time becomes how far it has faded in, from 0 to 1
    if (time <= a_jitter->m_fadeInTime) {
        time = time / a_jitter->m_fadeInTime;
    } else if (a_jitter->m_endTime < 0.0f) {
        time = 1.0f;
    } else if (time > a_jitter->m_endTime) {
        a_jitter->m_interval += a_jitter->m_endTime - time;
        time = 0.0f;
    } else if (time > a_jitter->m_endTime - a_jitter->m_fadeOutTime) {
        time = (a_jitter->m_endTime - time) / a_jitter->m_fadeOutTime;
    } else {
        time = 1.0f;
    }
    // A new offset, not too near the last one
    Vector3 size(a_jitter->m_sizeX, a_jitter->m_sizeY, a_jitter->m_sizeZ);
    size *= (float)(1 << a_jitter->m_sizeShift) / 25500.0f;
    float minDistSq = time * (time * (0.36f * size.LengthSquared()));
#if FIX_BUGS
    // Without an interval, the last offset is last frame's
    if (a_jitter->m_interval < 0.01f) {
        a_jitter->m_lastOffset.x = a_jitter->m_offset.x;
        a_jitter->m_lastOffset.y = a_jitter->m_offset.y;
        a_jitter->m_lastOffset.z = a_jitter->m_offset.z;
    }
#endif
    //! @bug: with an interval below 0.01, m_lastOffset is read here but was never set. Nothing a
    //! player can see: at worst another random offset is picked
    do {
        RandomOffset(&a_jitter->m_offset, size, time);
    } while (Vector3(a_jitter->m_lastOffset.x - a_jitter->m_offset.x, a_jitter->m_lastOffset.y - a_jitter->m_offset.y,
                     a_jitter->m_lastOffset.z - a_jitter->m_offset.z).LengthSquared() < minDistSq);
    return true;
}

// 0x80032290
void Jitter(IMove* a_movement, float a_fadeIn, float a_time, float a_fadeOut, float a_interval,
            float a_smooth, const Vector3* a_size) {
    if (a_movement->m_jitter == 0) {
        void* memory = MemAlloc(sizeof(IMoveJitter), 0);
        a_movement->m_jitter = (IMoveJitter*)memory;
        new (a_movement->m_jitter) IMoveJitter;
    }
    IMoveJitter* jitter = a_movement->m_jitter;
    SetJitterTimes(jitter, a_fadeIn, a_time, a_fadeOut, a_interval, a_smooth);
    SetJitterSize(jitter, a_size);
    UpdateJitter(jitter, 0.0f);
}

// 0x8003256C
void UpdateMoveJitter(IMove* a_movement, float a_dt) {
    if (a_movement->m_jitter == 0) {
        return;
    }
    Vector3 offset;
    if (UpdateJitter(a_movement->m_jitter, a_dt)) {
        IMoveJitter* jitter = a_movement->m_jitter;
        if (jitter->m_time >= 0.0f) {
            if (jitter->m_interval >= 0.01f) {
                // Eases from the last offset to the new one
                float fraction;
                float smooth = jitter->m_smoothness;
                fraction = jitter->m_offsetTime / jitter->m_interval;
                if (smooth > 0.001f) {
                    float cosine = cos(3.1415927f * fraction);
                    fraction = smooth * ((0.5f - 0.5f * cosine) - fraction) + fraction;
                }
                offset.x = fraction * (jitter->m_offset.x - jitter->m_lastOffset.x) + jitter->m_lastOffset.x;
                offset.y = fraction * (jitter->m_offset.y - jitter->m_lastOffset.y) + jitter->m_lastOffset.y;
                offset.z = fraction * (jitter->m_offset.z - jitter->m_lastOffset.z) + jitter->m_lastOffset.z;
            } else {
                offset.x = jitter->m_offset.x;
                offset.y = jitter->m_offset.y;
                offset.z = jitter->m_offset.z;
            }
        } else {
            offset.x = offset.y = offset.z = 0.0f;
        }
    } else {
        offset.x = offset.y = offset.z = 0.0f;
        a_movement->Send("JITTER");
        MemFree(a_movement->m_jitter);
        a_movement->m_jitter = 0;
    }
    IRender* render = a_movement->IComponent::m_owner->m_render;
    if (render != 0 && (render->GetType() == 1 || render->GetType() == 2)) {
        static_cast<IRenderModel*>(render)->MoveModel(&offset);
    }
}

// 0x8003272C
void IMove::SetUpdateData(IMoveUpdateData* a_data) {
    IThink::m_skipSteps = 0;
    if (a_data->m_interval <= 1) {
        unk20 = 0;
    } else {
        unk20 = 1;
        IThink::m_skipSteps = a_data->m_interval - 1;
    }
    m_updateFlags = UPDATE_ALWAYS << a_data->m_room;
    if (a_data->m_onlyIfDrawn) {
        m_updateFlags |= UPDATE_IF_DRAWN;
    }
}

// 0x80032788
bool HasMovePart(GameObject* a_object, int a_kind) {
    if (a_object != 0 && a_object->m_move != 0) {
        if (a_kind != 0) {
            return a_object->m_move->GetType() == a_kind;
        }
        return true;
    }
    return false;
}

// Named after their script functions (real); the gmf prefix is made up

// 0x800327F8
// IMoveType(): the kind of the object's movement part (0 if none)
int gmfIMoveType(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        IMove* movement = object->m_move;
        if (movement != 0) {
            a_thread->PushInt(movement->GetType());
        } else {
            a_thread->PushInt(0);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800328D0
// IMoveJitter(size, fadeIn = 0, time = -1, fadeOut = 0, interval = 0, smooth = 0): shakes the
// object's model. Returns the part, which signals "JITTER" when done.
int gmfIMoveJitter(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && object->m_move != 0 && object->m_render != 0) {
        GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, size, 0);
        Jitter(object->m_move, a_thread->ParamFloat(1, 0.0f), a_thread->ParamFloat(2, -1.0f),
               a_thread->ParamFloat(3, 0.0f), a_thread->ParamFloat(4, 0.0f),
               a_thread->ParamFloat(5, 0.0f), size);
        a_thread->PushUser(object->m_move->GetUserObject());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80032B68
// IMoveSetJitter(fadeIn, size, interval = 0, smooth = 0): shakes the object's model until stopped
int gmfIMoveSetJitter(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && object->m_move != 0 && object->m_render != 0) {
        GM_CHECK_NUM_PARAMS(2);
        float fadeIn = a_thread->ParamFloat(0, 0.0f);
        Vector3 size(0.0f, 0.0f, 0.0f);
        if (GM_NUM_PARAMS > 1) {
            GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, vector, 1);
            size = *vector;
        }
        float interval = a_thread->ParamFloat(2, 0.0f);
        float smooth = a_thread->ParamFloat(3, 0.0f);
        Jitter(object->m_move, fadeIn, -1.0f, 0.0f, interval, smooth, &size);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80032D8C
// IMoveStopJitter(fadeOut): fades the shaking out, and returns the part
int gmfIMoveStopJitter(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && object->m_move != 0) {
        GM_CHECK_NUM_PARAMS(1);
        float fadeOut = a_thread->ParamFloat(0, 0.0f);
        IMove* movement = object->m_move;
        IMoveJitter* jitter = movement->m_jitter;
        if (jitter != 0 && jitter->m_time >= 0.0f) {
            jitter->m_endTime = jitter->m_time + fadeOut;
            jitter->m_fadeOutTime = fadeOut;
        }
        a_thread->PushUser(object->m_move->GetUserObject());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry s_IMoveLib[] = {
    {"IMoveType", gmfIMoveType},
    {"IMoveJitter", gmfIMoveJitter},
    {"IMoveSetJitter", gmfIMoveSetJitter},
    {"IMoveStopJitter", gmfIMoveStopJitter},
};

// 0x80032EE0
void BindIMoveLib(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, s_IMoveLib, ARRAY_SIZE(s_IMoveLib));
}
