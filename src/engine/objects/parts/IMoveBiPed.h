#ifndef ENGINE_IMOVEBIPED_H
#define ENGINE_IMOVEBIPED_H

#include "engine/objects/parts/IMoveFrame.h"
#include "engine/world/WaypointGraph.h"

// The file name is made up (the original's isn't known).
// IMoveBiPed, the movement part of objects that walk (IMoveBiPed.cpp). The names are made up;
// unknown things keep their address names.

class gmMachine;

// A color. Adding and scaling leave the alpha alone.
struct TintColor {
    TintColor() {}
    TintColor(float a_red, float a_green, float a_blue, float a_alpha)
        : m_red(a_red), m_green(a_green), m_blue(a_blue), m_alpha(a_alpha) {}
    TintColor operator-(const TintColor& a_other) const {
        return TintColor(m_red - a_other.m_red, m_green - a_other.m_green, m_blue - a_other.m_blue,
                         m_alpha - a_other.m_alpha);
    }
    TintColor& operator+=(const TintColor& a_other) {
        m_red += a_other.m_red;
        m_green += a_other.m_green;
        m_blue += a_other.m_blue;
        return *this;
    }
    TintColor& operator*=(float a_scale) {
        m_red *= a_scale;
        m_green *= a_scale;
        m_blue *= a_scale;
        return *this;
    }

    /* 0x00 */ float m_red;
    /* 0x04 */ float m_green;
    /* 0x08 */ float m_blue;
    /* 0x0C */ float m_alpha;
};

// The biped movement part (kind 3)
class IMoveBiPed : public IMove {
public:
    IMoveBiPed();
    // 0x80039F9C
    virtual ~IMoveBiPed() {}
    virtual void Update(float a_dt);
    virtual void Release();
    // 0x80039D38
    virtual int GetType() { return 3; }
    // 0x80039CB8
    // The target: as set (relative with MOVE_OPT_DIRECTION), in the world and relative.
    // SetTarget takes it as set; SetWorldTarget takes a world position.
    virtual Vector3* GetTarget() { return &m_target; }
    virtual Vector3 GetWorldTarget();
    virtual Vector3 GetRelativeTarget();
    virtual void SetTarget(const Vector3* a_target);
    virtual void SetWorldTarget(const Vector3* a_target);
    // 0x80039D40
    // Top speed, acceleration, deceleration, speed and turn speed
    virtual float GetTopSpeed() { return m_topSpeed; }
    // 0x80039CB0
    virtual void SetTopSpeed(float a_speed) { m_topSpeed = a_speed; }
    // 0x80039D48
    virtual float GetAcceleration() { return m_acceleration; }
    // 0x80039CA8
    virtual void SetAcceleration(float a_acceleration) { m_acceleration = a_acceleration; }
    // 0x80039D50
    virtual float GetDeceleration() { return m_deceleration; }
    // 0x80039CA0
    virtual void SetDeceleration(float a_deceleration) { m_deceleration = a_deceleration; }
    // 0x80039D58
    virtual float GetSpeed() { return m_speed; }
    // 0x80039D30
    virtual void SetSpeed(float a_speed) { m_speed = a_speed; }
    // 0x80039D60
    virtual float GetTurnSpeed() { return m_turnSpeed; }
    // 0x80039C98
    virtual void SetTurnSpeed(float a_speed) { m_turnSpeed = a_speed; }
    // 0x80039D68
    virtual RwMatrixTag* GetHeadingOffset() { return &m_headingOffset; }
    // 0x80039D70
    virtual void SetHeadingOffset(const RwMatrixTag* a_matrix) { m_headingOffset = *a_matrix; }
    // 0x80039DF4
    virtual float GetStopTurnAngle() { return m_stopTurnAngle; }
    // 0x80039C90
    virtual void SetStopTurnAngle(float a_degrees) { m_stopTurnAngle = a_degrees; }
    // 0x80039DFC
    virtual float GetHardBrakeSpeed() { return m_hardBrakeSpeed; }
    // 0x80039C88
    virtual void SetHardBrakeSpeed(float a_speed) { m_hardBrakeSpeed = a_speed; }
    // 0x80039C80
    virtual void SetHardDeceleration(float a_deceleration) { m_hardDeceleration = a_deceleration; }
    // 0x80039CE0
    // Grip, and the multiplier on it
    virtual void SetGrip(float a_grip) { m_grip = a_grip; }
    // 0x80039CE8
    virtual void SetGripMultiplier(float a_multiplier) { m_gripMultiplier = a_multiplier; }
    // 0x80039CC0
    virtual float GetTotalGrip() {
        float grip = m_grip * m_gripMultiplier;
        if (grip > 1.0f) {
            return 1.0f;
        }
        return grip;
    }
    // 0x80039E04
    virtual RwV3d* GetWantedVelocity() { return &m_wantedVelocity; }
    // 0x80039E0C
    virtual RwV3d* GetPendingMove() { return &m_pendingMove; }
    // 0x80039C64
    // Gravity
    virtual void SetGravityVector(const RwV3d* a_gravity) { m_gravity = *a_gravity; }
    // 0x80039E14
    virtual Vector3* GetGravityVector() { return &m_gravity; }
    // 0x80039E1C
    // Velocity
    virtual void SetVelocity(const RwV3d* a_velocity) { m_velocity = *a_velocity; }
    // 0x80039D20
    virtual RwV3d* GetVelocity() { return &m_velocity; }
    // 0x80039E38
    virtual Vector3* GetActualVelocity() { return &m_actualVelocity; }
    // 0x80039D28
    virtual Vector3* GetImpulse() { return &m_impulse; }
    // 0x80039E40
    // Whether it's on the floor
    virtual bool IsOnFloor() { return m_floorFrames > 0; }
    // 0x80039E54
    virtual bool CanMove() { return !m_isStuck; }
    // 0x80039E64
    // Something hit within this many degrees of straight ahead blocks it
    virtual void SetBlockedAngle(float a_degrees) { m_blockedCos = cos(0.017453292f * a_degrees); }
    // 0x80039EA0
    virtual bool IsBlocked() { return m_isBlocked; }
    // 0x80039EA8
    virtual void SetGravityEnabled(bool a_isEnabled) { m_isGravityEnabled = a_isEnabled; }
    // MoveBy without keeping the velocity
    void MoveBy(const Vector3& a_offset) { MoveBy(&a_offset, false); }
    // 0x80039EB0
    // Moves it next frame. a_keepsVelocity: that frame still counts as walking.
    virtual void MoveBy(const Vector3* a_offset, bool a_keepsVelocity) {
        m_hasMoveBy = true;
        m_moveBy.x += a_offset->x;
        m_moveBy.y += a_offset->y;
        m_moveBy.z += a_offset->z;
        m_moveByKeepsVelocity = a_keepsVelocity;
    }
    // 0x80039EF0
    virtual RwV3d* GetRootMove() { return &m_rootMove; }
    // 0x80039EF8
    virtual RtQuat* GetRootTurn() { return &m_rootTurn; }
    // 0x80039F00
    virtual void ResetRootMove() {
        m_rootMove.x = 0.0f;
        m_rootMove.y = 0.0f;
        m_rootMove.z = 0.0f;
        m_rootSkipCount = 2;
    }
    // Gives it an impulse
    virtual void ApplyPhysicsImpulse(const Vector3* a_impulse);
    // 0x80039D00
    // Stops the impulse and the velocity
    virtual void StopPhysics() {
        m_impulse.x = 0.0f;
        m_impulse.y = 0.0f;
        m_impulse.z = 0.0f;
        m_velocity.x = 0.0f;
        m_velocity.y = 0.0f;
        m_velocity.z = 0.0f;
    }
    // 0x80039F1C
    virtual void ClearImpulse() {
        m_impulse.x = 0.0f;
        m_impulse.y = 0.0f;
        m_impulse.z = 0.0f;
    }
    // 0x80039F30
    // Whether impulses move it
    virtual void SetTakesImpulses(bool a_takesImpulses) { m_takesImpulses = a_takesImpulses; }
    // 0x80039F38
    virtual RwV3d* GetPushVelocity() { return &m_pushVelocity; }
    // 0x80039CF0
    // When pushed faster than x, it gets an impulse along the push of y times the speed, z of it up
    virtual void SetPushAwayImpulseOnPush(float a_minSpeed, float a_forward, float a_up) {
        m_pushAwayImpulse.x = a_minSpeed;
        m_pushAwayImpulse.y = a_forward;
        m_pushAwayImpulse.z = a_up;
    }
    // 0x80039F40
    virtual float GetFloorNormalY() { return m_floorNormalY; }
    // 0x80039F48
    virtual bool IsFollowingPath() {
        bool isFollowing = false;
        if (m_path.m_path != 0 && (GetScriptFlags() & MOVE_OPT_PATH_SEARCH)) {
            isFollowing = true;
        }
        return isFollowing;
    }

    // Eases towards the floor's tint and writes the color to use
    void UpdateTint(unsigned char* a_rgba);
    // Turns towards the target, or the next waypoint on its path
    void Turn(float a_dt);
    void Walk(float a_dt);
    void Brake(float a_dt);
    void BrakeHard(float a_dt);
    void Accelerate(float a_dt);
    // Adds momentum, impulses and root motion, then moves the object and its collision object
    void ApplyMovement(float a_dt);
    void ApplyRootMotion();
    // Stands it on the floor it touches, or lets it fall
    void UpdateFloor(float a_dt);
    void UpdateFloorTint(float a_dt);
    // Works out how it moved last frame, and what pushed or blocked it
    void UpdatePushes(float a_dt);
    void FindPath(const Vector3* a_target);
    void StopPath();

    /* 0x80 */ ClearedMatrix m_matrix;  // the frame's matrix, during Update
    /* 0xC0 */ Vector3 m_target;
    /* 0xCC */ float m_speed;
    /* 0xD0 */ float m_topSpeed;
    /* 0xD4 */ float m_acceleration;
    /* 0xD8 */ float m_deceleration;
    /* 0xDC */ float m_turnSpeed;
    /* 0xE0 */ float m_stopTurnAngle;
    /* 0xE4 */ float m_hardBrakeSpeed;
    /* 0xE8 */ float m_hardDeceleration;
    /* 0xF0 */ ClearedMatrix m_headingOffset;
    /* 0x130 */ RwV3d m_momentum;
    /* 0x13C */ float m_grip;
    /* 0x140 */ float m_gripMultiplier;
    /* 0x144 */ int m_rootSkipCount;
    /* 0x148 */ float m_squareUpTime;
    /* 0x14C */ bool m_isBrakingToTurn;
    /* 0x150 */ RwV3d m_velocity;
    /* 0x15C */ Vector3 m_gravity;
    /* 0x168 */ bool m_isGravityEnabled;
    /* 0x169 */ bool m_isStuck;
    /* 0x16C */ int m_floorFrames;
    /* 0x170 */ float m_maxSlope;
    /* 0x174 */ float m_slopeSpeedScale;
    /* 0x178 */ float m_floorNormalY;
    /* 0x17C */ RwV3d m_pendingMove;
    /* 0x188 */ Vector3 m_actualVelocity;
    /* 0x194 */ RwV3d m_wantedVelocity;
    /* 0x1A0 */ float m_lastDt;
    /* 0x1A4 */ float m_blockedCos;
    /* 0x1A8 */ bool m_isBlocked;
    /* 0x1AC */ RwV3d m_moveBy;  // applied next frame
    /* 0x1B8 */ bool m_hasMoveBy;
    /* 0x1B9 */ bool m_moveByKeepsVelocity;
    /* 0x1BA */ bool m_isVelocityValid;
    /* 0x1BB */ bool m_wasMovedBy;
    /* 0x1BC */ Vector3 m_impulse;
    /* 0x1C8 */ float m_impulseDrag;
    /* 0x1CC */ float m_impulseBounce;
    /* 0x1D0 */ RwV3d m_pushVelocity;
    /* 0x1DC */ RwV3d m_pushAwayImpulse;
    /* 0x1E8 */ bool m_takesImpulses;
    /* 0x1E9 */ bool m_useFloorTint;
    /* 0x1EC */ TintColor m_floorTint;
    /* 0x1FC */ TintColor m_tint;
    /* 0x20C */ float m_floorTintTime;
    /* 0x210 */ unsigned char m_tintMultiplier[4];
    /* 0x214 */ int m_targetWaypoint;
    /* 0x218 */ int m_pathIndex;
    /* 0x21C */ bool m_isFindingPath;
    /* 0x220 */ WaypointPath m_path;
    /* 0x234 */ int unk234[3];   // never used
};

// Registers the script functions of all movement parts, and of IMoveBiPed
void BindIMoveLib(gmMachine* a_machine, int a_type);
void BindIMoveBiPedLib(gmMachine* a_machine, int a_type);

// The object's mover, which must be a biped one
static inline IMoveBiPed* GetBiPed(const GameObject* a_object) {
    return static_cast<IMoveBiPed*>(a_object->m_move);
}

#endif
