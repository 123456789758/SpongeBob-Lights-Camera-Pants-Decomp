#ifndef ENGINE_IMOVEJITTER_H
#define ENGINE_IMOVEJITTER_H

#include "engine/EngineTypes.h"

class gmMachine;
struct gmFunctionEntry;
class CollisionObject;
struct CollisionHit;
class ICollide;
class IMove;

// The file name is made up (the original's isn't known).
// Collision part functions (ICollide.cpp), and the movement parts' jitter (IMove.cpp). The
// names are made up; unknown things keep their address names.

// Whether the first part's collision object has touched the second's this frame
bool IsTouching(ICollide* a_first, ICollide* a_second);
// Tells the script of a collision object's part that it was touched (OnReact) or crushed (OnSquash)
void ICollideTouched(CollisionObject* a_self, CollisionObject* a_other, int a_touch, CollisionHit* a_hit);
void BindICollideLib(gmMachine* a_machine, int a_type);

// Shakes the object's model by a random offset, fading in and out
struct IMoveJitter {
#if AVOID_UB
    // without FIX_BUGS m_lastOffset is otherwise read before it's set when m_interval is below 0.01
    IMoveJitter() {
        m_time = -1.0f;
        m_lastOffset.x = m_lastOffset.y = m_lastOffset.z = 0.0f;
    }
#else
    IMoveJitter() { m_time = -1.0f; }
#endif

    /* 0x00 */ float m_time;  // how long it has run; below 0 when stopped
    /* 0x04 */ float m_fadeInTime;
    /* 0x08 */ float m_fadeOutTime;
    /* 0x0C */ float m_endTime;     // below 0 for never
    /* 0x10 */ float m_offsetTime;  // time since the offset was picked
    /* 0x14 */ float m_interval;    // how often it's picked
    /* 0x18 */ float m_smoothness;  // how much it eases between picks
    // The size on each axis, in steps of 2^m_sizeShift / 25500
    /* 0x1C */ unsigned char m_sizeX;
    /* 0x1D */ unsigned char m_sizeY;
    /* 0x1E */ unsigned char m_sizeZ;
    /* 0x1F */ unsigned char m_sizeShift;
    /* 0x20 */ RwV3d m_offset;
    /* 0x2C */ RwV3d m_lastOffset;
};

// Returns false once it has stopped
bool UpdateJitter(IMoveJitter* a_jitter, float a_dt);
// Starts a part's jitter, running for a_time (forever if below 0) with offsets up to a_size
void Jitter(IMove* a_movement, float a_fadeIn, float a_time, float a_fadeOut, float a_interval,
            float a_smooth, const Vector3* a_size);
// Steps a part's jitter and moves its object's model by it
void UpdateMoveJitter(IMove* a_movement, float a_dt);

// The script functions of all movement parts
extern gmFunctionEntry s_IMoveLib[];

#endif
