#ifndef ENGINE_IMOVE_H
#define ENGINE_IMOVE_H

#include "engine/objects/GameObject.h"
#include "engine/math/Quaternion.h"

// The file name is made up (the original's isn't known).
// IMove, the base of every object's movement part (IMove.cpp). The names are made up; unknown
// things keep their address names.

struct IMoveJitter;

// How a part's data says to update it
struct IMoveUpdateData {
    /* 0x00 */ int m_room;      // shifted to an UPDATE_ flag: 0 always, 1 loaded zone, 2 shown zone, 4 by owner
    /* 0x04 */ int m_interval;  // every this many frames
    /* 0x08 */ bool m_onlyIfDrawn;
};

// The part's rotation and position types, which are copied member by member
struct IMoveQuat : public RtQuat {
    IMoveQuat() {}
    IMoveQuat(const IMoveQuat& a_other) {
        imag.x = a_other.imag.x;
        imag.y = a_other.imag.y;
        imag.z = a_other.imag.z;
        real = a_other.real;
    }
};
struct IMovePos : public RwV3d {
    IMovePos() {}
    IMovePos(const IMovePos& a_other) {
        x = a_other.x;
        y = a_other.y;
        z = a_other.z;
    }
    IMovePos& operator=(const RwV3d& a_other) {
        x = a_other.x;
        y = a_other.y;
        z = a_other.z;
        return *this;
    }
};

// IMove::m_flags: what a mover is doing. Which bits are used depends on the kind of mover.
enum MoveStateFlags {
    MOVE_STATE_TO_TARGET = 0x1,       // biped, fly: going to its target (MoveToTarget)
    MOVE_STATE_TURN_TO_TARGET = 0x2,  // biped, fly: turning to its target (TurnToTarget)
    MOVE_STATE_STOP_TO_TURN = 0x4,    // biped: the target is too far round to walk and turn
    MOVE_STATE_HARD_BRAKE = 0x8,      // biped: too fast for that, so it brakes hard
    MOVE_STATE_SPLINE_BOUNCE = 0x40,  // spline: runs back from an end, else it stops there
    MOVE_STATE_FRAME_UNK40 = 0x40     // frame: set by IMoveFrameStart without FIX_BUGS, never read
};

// IMove::m_scriptFlags: how a mover moves
enum MoveOptFlags {
    MOVE_OPT_DIRECTION = 0x1,        // biped, fly: the target is a direction (IMoveFlyTargetIsDirection)
    MOVE_OPT_STOP_AT_TARGET = 0x2,   // biped, fly: slows down to stop at the target
    MOVE_OPT_UNK4 = 0x4,             // never set (a fly mover would stop dead on arriving)
    MOVE_OPT_TOP_SPEED = 0x8,        // biped: doesn't brake for the target; fly: top speed at once
    MOVE_OPT_ROOT_MOVE = 0x10,       // biped, physics: moved by the animation's root
    MOVE_OPT_ROOT_TURN = 0x20,       // biped, physics: turned by the animation's root
    MOVE_OPT_THERE_AND_BACK = 0x40,  // frame: goes back along its keys rather than looping
    MOVE_OPT_SPLINE_UNK40 = 0x40,    // spline: set from the object's data without FIX_BUGS, never read
    MOVE_OPT_PATH_SEARCH = 0x80,     // biped: goes along waypoints (IMoveBiPedEnablePathSearching)
    MOVE_OPT_UNK100 = 0x100,         // never set (a biped would give up with "CLOSE ENOUGH")
    MOVE_OPT_NO_FACING = 0x200,      // fly: straight to the target without turning to it
    MOVE_OPT_UNSCALED = 0x400        // biped, fly: the object's scale doesn't change its speed
};

// An object's movement part. Each kind has its own file. Scripts see it through its Signal handle.
class IMove : public IThink, public Signal {
public:
    IMove();
    // 0x80032F0C
    virtual ~IMove() {}
    virtual void Update(float a_dt);
    virtual void Release();
    // 0x80032F8C
    // Its kind
    virtual int GetType() { return 0; }
    // 0x80032F94
    virtual int GetFlags() { return m_flags; }
    // 0x80032F9C
    virtual void SetFlags(unsigned int a_flags) { m_flags = a_flags; }
    // 0x80032FA4
    virtual void ClearFlags(unsigned int a_flags) { m_flags &= ~a_flags; }
    // 0x80032FB4
    virtual bool HasFlags(unsigned int a_flags) { return (m_flags & a_flags) == a_flags; }
    // 0x80032FCC
    virtual unsigned int GetScriptFlags() { return m_scriptFlags; }
    // 0x80032FD4
    virtual void SetScriptFlags(unsigned int a_flags) { m_scriptFlags = a_flags; }
    // 0x80032FDC
    virtual void AddScriptFlags(unsigned int a_flags) { m_scriptFlags |= a_flags; }
    // 0x80032FEC
    virtual void ClearScriptFlags(unsigned int a_flags) { m_scriptFlags &= ~a_flags; }
    // 0x80032FFC
    virtual bool HasScriptFlags(unsigned int a_flags) { return (m_scriptFlags & a_flags) == a_flags; }
    // 0x80033014
    virtual IMoveQuat GetRotation() { return m_rotation; }
    // 0x80033038
    virtual IMovePos GetPosition() { return m_position; }
    // Sets how it's updated
    virtual void SetUpdateData(IMoveUpdateData* a_data);

    /* 0x38 */ unsigned int m_flags;  // MOVE_STATE_ flags
    /* 0x3C */ unsigned int m_scriptFlags;  // MOVE_OPT_ flags
    /* 0x40 */ IMoveQuat m_rotation;
    /* 0x50 */ IMovePos m_position;          // position
    /* 0x5C */ RwV3d m_rootMove;        // the animation's last root movement
    /* 0x68 */ RtQuat m_rootTurn;       // the animation's last root turn
    /* 0x78 */ IMoveJitter* m_jitter;   // NULL when it isn't shaking
    /* 0x7C */ bool m_isRootTurnCleared;  // never set false, so the movers' reset of m_rootTurn never runs
    /* 0x7D */ bool m_isRootMoveCleared;
};

// Whether the object has a movement part of the given kind (any kind if 0)
bool HasMovePart(GameObject* a_object, int a_kind);

#endif
