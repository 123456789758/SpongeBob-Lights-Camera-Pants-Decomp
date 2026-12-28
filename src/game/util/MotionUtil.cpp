// The file name is made up (the original's isn't known).
// Helpers the game code shares: animations, sounds, random flips, range and angle tests, and moving
// or turning points and objects. The names are made up.
#include "game/util/MotionUtil.h"
#include "game/util/ObjectUtil.h"
#include "game/players/IThinkPlayer.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/objects/GameObject.h"
#include "engine/physics/Transform.h"
#include "engine/physics/CollisionObject.h"
#include "engine/physics/CollisionMeshData.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMove.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/sound/SoundManager.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/parts/Module.h"
#include "engine/math/MatrixUtil.h"
#include "engine/math/VectorSet.h"
#include <math.h>

inline Vector3::Vector3() {}

extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* a_matrix, const void* a_tolerance);
double acos(double a_value);
}

#pragma explicit_zero_data on
static float s_minCosine = 0.0f;
static float s_maxCosine = 1.0f;
#pragma explicit_zero_data reset

// 0x8019B028
// Steps the animation to its end; true once it's there
bool StepAnimToEnd(AnimControllerEntry* a_entry, bool* a_started, float* a_phase)
{
    if (*a_started) {
        if (a_entry->m_blend == 0 || a_entry->GetPhase() >= 0.999999f) {
            if (a_phase != 0) {
                *a_phase = 1.0f;
            }
            return true;
        }
        if (a_phase != 0) {
            *a_phase = a_entry->GetPhase();
        }
        a_entry->m_weight = 1.0f;
    } else {
        if (a_phase != 0) {
            *a_phase = 0.0f;
        }
        a_entry->m_weight = 1.0f;
    }
    *a_started = true;
    return false;
}

// 0x8019B0E4
// Maps a_value from the in range to the out range, clamped
float RemapClamped(float a_value, float a_inMin, float a_inMax, float a_outMin, float a_outMax)
{
    float range = a_inMax - a_inMin;
    if (a_inMax < a_inMin) {
        a_value = ClampToRange(a_value, a_inMax, a_inMin);
    } else {
        a_value = ClampToRange(a_value, a_inMin, a_inMax);
    }
    return (a_value - a_inMin) / range * (a_outMax - a_outMin) + a_outMin;
}

// 0x8019B150
// Returns a_sound if it has that name, else stops it and plays the named sound on the object
SoundInstance* PlaySoundOnObject(GameObject* a_object, SoundInstance* a_sound, const char* a_name)
{
    if (a_name == 0) {
        return 0;
    }
    if (a_sound != 0) {
        int diff = strcmp(GetSoundName(a_sound).m_chars, a_name);
        if (diff != 0) {
            a_sound->SetCallback(0, 0);
            a_sound->Stop(0.0f, false);
            a_sound = 0;
        }
    }
    if (a_sound == 0 && a_object != 0) {
        a_sound = a_object->GetOrCreateSound()->Play(String(a_name), false, 0.0f);
    }
    return a_sound;
}

// 0x8019B244
// Moves the animation on by a_step seconds, to at most the phase a_limit; returns the phase
float StepAnim(AnimControllerEntry* a_entry, float a_step, float a_limit)
{
    float phase = a_entry->GetPhase();
    float duration = a_entry->m_anim != 0 ? a_entry->m_anim->m_duration : 0.0f;
    float newPhase = phase + a_step / duration;
    a_limit = a_limit < newPhase ? a_limit : newPhase;
    if (a_entry->m_blend != 0) {
        a_entry->m_blend->m_jumpTime = a_limit * a_entry->m_blend->m_anim->m_duration;
    }
    a_entry->m_flags |= ANIM_JUMP;
    if (a_entry->m_blend != 0) {
        a_entry->m_blend->m_flags |= ANIM_JUMP;
    }
    return a_limit;
}

// 0x8019B2DC
// Plays the animation at once, from a_phase
void PlayAnimFromPhase(AnimController* a_controller, AnimControllerEntry* a_entry, IAnimate* a_animate, float a_phase)
{
    a_controller->BeginUpdate(a_animate);
    a_controller->FadeOutAll(0.0f);
    if (a_phase > 0.0f) {
        a_entry->m_weight = 1.0f;
    }
    a_controller->EndUpdate();
    if (a_phase != 0.0f) {
        if (a_entry->m_blend != 0) {
            a_entry->m_blend->SetPhase(a_phase);
        }
        a_animate->Update(0.01f);
    }
}

// 0x8019B3A8
// The object's world position
Vector3 GetFramePosition(GameObject* a_object)
{
    const RwV3d& position = RwFrameGetLTM(a_object->m_frame)->pos;
    return Vector3(position.x, position.y, position.z);
}

// 0x8019B3F0
// The movement target in the world (it is relative to the object with MOVE_OPT_DIRECTION)
Vector3 GetMoveTarget(IMove* a_move)
{
    if (a_move->HasScriptFlags(MOVE_OPT_DIRECTION)) {
        Vector3 pos(a_move->IComponent::m_owner->m_frame->modelling.pos);
        return pos + *static_cast<IMoveBiPed*>(a_move)->GetTarget();
    }
    return *static_cast<IMoveBiPed*>(a_move)->GetTarget();
}

// 0x8019B4F0
// The squared distance from a_position to the object
float DistanceSqToObject(const GameObjectHandle* a_handle, const Vector3* a_position)
{
    const RwV3d& objectPosition = GetObject(*a_handle)->m_frame->modelling.pos;
    return (reinterpret_cast<const Vector3&>(objectPosition) - *a_position).LengthSquared();
}

// 0x8019B578
// The squared flat distance from a_position to the object
float FlatDistanceSqToObject(const GameObjectHandle* a_handle, const Vector3* a_position)
{
    const RwV3d& objectPosition = GetObject(*a_handle)->m_frame->modelling.pos;
    float dz;
    float dx;
    dx = objectPosition.x - a_position->x;
    dz = objectPosition.z - a_position->z;
    return dx * dx + dz * dz;
}

// 0x8019B5D4
// The object's radius, from its collision object
float GetObjectRadius(GameObject* a_object)
{
    return GetCollisionRadius(a_object->m_collide->m_object);
}

// 0x8019B5FC
float GetCollisionRadius(CollisionObject* a_collision)
{
    switch (a_collision->m_kind) {
    case 1:
        return sqrtf(2.0f * (a_collision->m_extent.x * a_collision->m_extent.x));
    case 0:
        return a_collision->m_extent.x;
    }
    return 0.0f;
}

// 0x8019B71C
// Whether RandomFlip turns true into false
bool RandomFlipToTrue(float a_firstChance, float a_secondChance)
{
    return !RandomFlip(true, a_firstChance, a_secondChance);
}

// 0x8019B74C
// True unless the random flip happens
bool RandomFlipToFalse(float a_firstChance, float a_secondChance)
{
    return RandomFlip(true, a_firstChance, a_secondChance);
}

// 0x8019B770
// Turns a_value to false if a random number from 0 to 1 is over the larger chance
bool RandomFlip(bool a_value, float a_firstChance, float a_secondChance)
{
    if (a_value) {
        float random = RandRange(0.0f, 1.0f);
        if (random > (a_secondChance > a_firstChance ? a_secondChance : a_firstChance)) {
            return !a_value;
        }
    }
    return a_value;
}

// 0x8019B82C
// Whether a_point is ahead of a_position, within a_range and at most a_width to the side
bool IsAheadWithin(const Vector3* a_position, const Vector3* a_direction, const Vector3* a_point,
                   float a_range, float a_width)
{
    Vector3 offset(a_point->x - a_position->x, a_point->y - a_position->y, a_point->z - a_position->z);
    if (Dot(offset, *a_direction) >= 0.0f) {
        if (sqrtf(offset.LengthSquared()) <= a_range) {
            Vector3 side(-a_direction->z, 0.0f, a_direction->x);
            Normalize(side);
            Plane plane(side, *a_position);
            if (fabsf(plane.DistanceTo(*a_point)) <= a_width) {
                return true;
            }
        }
    }
    return false;
}

// 0x8019BAF8
float AngleBetween(const Vector3* a_first, const Vector3* a_second)
{
    float cosine = Dot(*a_first, *a_second) / Length(*a_first) / Length(*a_second);
    return acos(Clamp(cosine, s_minCosine, s_maxCosine));
}

// The point transformed by the matrix
static inline Vector3 TransformPoint(const RwMatrixTag* a_matrix, const Vector3& a_point)
{
    Vector3 result;
    result.x = a_point.x * a_matrix->right.x + a_point.y * a_matrix->up.x + a_point.z * a_matrix->at.x +
               a_matrix->pos.x;
    result.y = a_point.x * a_matrix->right.y + a_point.y * a_matrix->up.y + a_point.z * a_matrix->at.y +
               a_matrix->pos.y;
    result.z = a_point.x * a_matrix->right.z + a_point.y * a_matrix->up.z + a_point.z * a_matrix->at.z +
               a_matrix->pos.z;
    return result;
}

// 0x8019BD48
// Turns a vector by the matrix (no translation)
void RotateVector(const RwMatrixTag* a_matrix, Vector3* a_vector)
{
    Vector3 origin = TransformPoint(a_matrix, Vector3(0.0f, 0.0f, 0.0f));
    *a_vector = TransformPoint(a_matrix, *a_vector);
    *a_vector -= origin;
}

// 0x8019BE64
// Moves a_position towards a_target by at most a_step
void MovePointTowards(Vector3* a_position, const Vector3* a_target, float a_step)
{
    if (IsDifferentVector(*a_position, *a_target)) {
        Vector3 delta = *a_target - *a_position;
        if (sqrtf(delta.LengthSquared()) <= a_step) {
            *a_position = *a_target;
        } else {
            Normalize(&delta);
            delta *= a_step;
            *a_position += delta;
        }
    }
}

// 0x8019C114
// Turns the object to look along a_at
void LookAlong(GameObject* a_object, Vector3 a_at, Vector3 a_up)
{
    Matrix matrix = a_object->m_frame->modelling;
    LookAlongTransform((Transform*)&matrix, a_at, a_up);
    RwMatrixOptimize(&matrix, 0);
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(a_object->m_frame, &matrix, 0);
}

// 0x8019C238
// Turns the matrix to look along a_at, keeping its position and scale
void LookAlongTransform(Transform* a_matrix, Vector3 a_at, Vector3 a_up)
{
    Normalize(a_at);
    Normalize(a_up);
    Vector3 pos;
    pos.x = a_matrix->m_pos.x;
    pos.y = a_matrix->m_pos.y;
    pos.z = a_matrix->m_pos.z;
    Vector3 scale;
    MatrixGetScale((const RwMatrixTag*)a_matrix, &scale);
    Vector3 target = pos + a_at;
    TransformLookAt(a_matrix, &pos, &target, &a_up);
    a_matrix->m_right.x *= scale.x;
    a_matrix->m_right.y *= scale.x;
    a_matrix->m_right.z *= scale.x;
    a_matrix->m_up.x *= scale.y;
    a_matrix->m_up.y *= scale.y;
    a_matrix->m_up.z *= scale.y;
    a_matrix->m_at.x *= scale.z;
    a_matrix->m_at.y *= scale.z;
    a_matrix->m_at.z *= scale.z;
    a_matrix->m_pos.x = pos.x;
    a_matrix->m_pos.y = pos.y;
    a_matrix->m_pos.z = pos.z;
}
