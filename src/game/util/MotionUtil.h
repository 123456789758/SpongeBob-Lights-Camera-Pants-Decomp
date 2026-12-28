#ifndef GAME_MOTIONUTIL_H
#define GAME_MOTIONUTIL_H

#include "engine/EngineTypes.h"

// The file name is made up (the original's isn't known).
// Helpers the game code shares (MotionUtil.cpp): animations, sounds, random flips, range and
// angle tests, and moving or turning points and objects. The names are made up.

struct RwMatrixTag;
struct Transform;
struct CollisionObject;
struct AnimControllerEntry;
union GameObjectHandle;
class GameObject;
class SoundInstance;
class IMove;
class AnimController;
class IAnimate;

// Steps the animation to its end; true once it's there
bool StepAnimToEnd(AnimControllerEntry* a_entry, bool* a_started, float* a_phase);
// Maps a_value from the in range to the out range, clamped
float RemapClamped(float a_value, float a_inMin, float a_inMax, float a_outMin, float a_outMax);
// Returns a_sound if it has that name, else stops it and plays the named sound on the object
SoundInstance* PlaySoundOnObject(GameObject* a_object, SoundInstance* a_sound, const char* a_name);
// Moves the animation on by a_step seconds, to at most the phase a_limit; returns the phase
float StepAnim(AnimControllerEntry* a_entry, float a_step, float a_limit);
// Plays the animation at once, from a_phase
void PlayAnimFromPhase(AnimController* a_controller, AnimControllerEntry* a_entry, IAnimate* a_animate, float a_phase);
// The object's world position
Vector3 GetFramePosition(GameObject* a_object);
// The movement target in the world
Vector3 GetMoveTarget(IMove* a_move);
// The squared distance from a_position to the object (all axes, and flat)
float DistanceSqToObject(const GameObjectHandle* a_handle, const Vector3* a_position);
float FlatDistanceSqToObject(const GameObjectHandle* a_handle, const Vector3* a_position);
// The object's radius, from its collision object
float GetObjectRadius(GameObject* a_object);
float GetCollisionRadius(CollisionObject* a_collision);
// Random flips of a truth value (RandomFlipToTrue: whether it flipped)
bool RandomFlipToTrue(float a_firstChance, float a_secondChance);
bool RandomFlipToFalse(float a_firstChance, float a_secondChance);
bool RandomFlip(bool a_value, float a_firstChance, float a_secondChance);
// Whether a_point is ahead of a_position, within a_range and at most a_width to the side
bool IsAheadWithin(const Vector3* a_position, const Vector3* a_direction, const Vector3* a_point,
                   float a_range, float a_width);
float AngleBetween(const Vector3* a_first, const Vector3* a_second);
// Turns a vector by the matrix (no translation)
void RotateVector(const RwMatrixTag* a_matrix, Vector3* a_vector);
// Moves a_position towards a_target by at most a_step
void MovePointTowards(Vector3* a_position, const Vector3* a_target, float a_step);
// Turns the object to look along a_at
void LookAlong(GameObject* a_object, Vector3 a_at, Vector3 a_up);
void LookAlongTransform(Transform* a_matrix, Vector3 a_at, Vector3 a_up);

#endif
