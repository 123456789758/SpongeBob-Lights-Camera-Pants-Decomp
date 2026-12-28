#ifndef GAME_ITHINK_FI_CAR_H
#define GAME_ITHINK_FI_CAR_H

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/memory/EngineHeap.h"
#include "game/players/IThinkPlayer.h"

class gmMachine;
class gmThread;
class FICar;

// Floor It: The think part of a car (a boatcar): how it drives, what it collides with and its
// script functions.
// The file name is made up (the original's isn't known), as are the names; unknown things keep
// their address names.

// The game actions it reads
enum {
    FI_ACTION_ACCELERATE = 0x60,  // A
    FI_ACTION_BRAKE = 0x61,       // B
    FI_ACTION_BRAKE_ALT = 0x62    // X
};

// The car's animations, after their names
enum FICarAnim {
    FI_ANIM_IDLE,
    FI_ANIM_TURN_L,
    FI_ANIM_TURN_R,
    FI_ANIM_FAST_IDLE,
    FI_ANIM_FAST_TURN_L,
    FI_ANIM_FAST_TURN_R,
    FI_ANIM_SPINNING,
    FI_ANIM_COUNT
};

// The difficulty curves, after the names of the ones the game's data gives
enum FICarCurve {
    FI_CURVE_SIDE_GRIP,
    FI_CURVE_BOT_OVERSTEER,
    FI_CURVE_BOT_SPEED
};

// One of the spheres the car collides with
struct FI_CarSphere {
    FI_CarSphere();

    /* 0x00 */ Vector3 m_offset;  // on the car
    /* 0x0C */ Vector3 m_from;    // in the world, now
    /* 0x18 */ Vector3 m_to;      // and after this step
    /* 0x24 */ float m_radius;
    /* 0x28 */ bool m_isMovingForwards;  // only these collide
};

// A transform: the rows of RwMatrixTag, but its flags start clear and it's copied as one block
#pragma cpp_extensions on
struct IThink_FI_CarMatrix {
    IThink_FI_CarMatrix() { m_flags = 0; }

    union {
        struct {
            /* 0x00 */ RwV3d m_right;
            /* 0x0C */ unsigned int m_flags;  // MATRIX_ flags
            /* 0x10 */ RwV3d m_up;
            /* 0x1C */ unsigned int m_pad1;
            /* 0x20 */ RwV3d m_at;
            /* 0x2C */ unsigned int m_pad2;
            /* 0x30 */ RwV3d m_pos;
            /* 0x3C */ unsigned int m_pad3;
        };
        /* 0x00 */ RwMatrixTag rw;  // for RenderWare
    };
};
#pragma cpp_extensions reset

// How a car is moving
struct IThink_FI_CarMotion {
    IThink_FI_CarMotion()
        : m_velocity(0.0f, 0.0f, 0.0f), m_spinSpeed(0.0f), m_turnSpeed(0.0f), m_targetSteering(0.0f),
          m_steering(0.0f), m_forwardSpeed(0.0f), m_sideSpeed(0.0f), m_wallSphere(-1),
          m_wallNormal(0.0f, 0.0f, 0.0f), m_carSphere(-1), m_hitRacer(-1), m_boostTime(-1.0f), unk40(0),
          m_bobPhase1(0.0f), m_bobPhase2(3.1415927f), m_powerSlideTime(0.0f), m_forcedSpin(0.0f),
          m_forcedSpinTime(0.0f), m_isThrottleEnabled(true) {}

    /* 0x00 */ Vector3 m_velocity;
    /* 0x0C */ float m_spinSpeed;       // spinning out, radians a second
    /* 0x10 */ float m_turnSpeed;       // steered, radians a second
    /* 0x14 */ float m_targetSteering;  // where the steering is heading
    /* 0x18 */ float m_steering;        // a turn speed
    /* 0x1C */ float m_forwardSpeed;
    /* 0x20 */ float m_sideSpeed;
    /* 0x24 */ int m_wallSphere;  // the sphere that hit a wall, or -1
    /* 0x28 */ Vector3 m_wallNormal;
    /* 0x34 */ int m_carSphere;    // the sphere that hit a car, or -1
    /* 0x38 */ int m_hitRacer;     // that car's number in the race
    /* 0x3C */ float m_boostTime;  // left
    /* 0x40 */ int unk40;          // counted up each lap, never read
    /* 0x44 */ float m_bobPhase1;  // of the body's bobbing
    /* 0x48 */ float m_bobPhase2;
    /* 0x4C */ float m_gooDrag;
    /* 0x50 */ float m_offRoadDrag;  // also on a ripple strip, halved
    /* 0x54 */ float m_offRoadBobScale;
    /* 0x58 */ float m_powerSlideTime;  // left
    /* 0x5C */ float m_forcedSpin;      // added to the spin speed each frame
    /* 0x60 */ float m_forcedSpinTime;  // left
    /* 0x64 */ bool m_isBraking;
    /* 0x65 */ bool m_isThrottleEnabled;
};

// What a car's think part keeps about its effects and the ground
struct IThink_FI_CarState {
    IThink_FI_CarState() {
        m_throttleEffect = 0;
        m_shadow = 0;
        m_propeller = 0;
        m_gooCount = 0;
        m_propellerAngle = 0.0f;
        m_maxPropellerSpeed = 24.0f;
        m_propellerSpeed = 0.0f;
        m_isThrottleOpen = false;
        m_isOffRoad = false;
        m_isOnRippleStrip = false;
        m_aiSkill = 1.1f;
    }

    /* 0x00 */ float m_aiSkill;                    // scales the computer's acceleration
    /* 0x04 */ GameObjectHandle m_throttleEffect;  // particles while the throttle is open
    /* 0x08 */ GameObjectHandle m_shadow;
    /* 0x0C */ GameObjectHandle m_propeller;
    /* 0x10 */ int m_gooCount;  // puddles it's in; stays 0, as no script sets it
    /* 0x14 */ const char* m_shadowTemplateName;
    /* 0x18 */ float m_propellerAngle;
    /* 0x1C */ float m_propellerSpeed;
    /* 0x20 */ float m_maxPropellerSpeed;
    /* 0x24 */ bool m_isThrottleOpen;
    /* 0x25 */ bool m_isOffRoad;
    /* 0x26 */ bool m_isOnRippleStrip;
};

// What a car's think part is made from (the object type's data). Angles are in degrees.
struct IThink_FI_CarData : public IThinkPlayerData {
    /* 0x0C4 */ const char* m_managerName;  // the race's object
    /* 0x0C8 */ float m_halfLength;
    /* 0x0CC */ float m_width;
    /* 0x0D0 */ float m_noseLength;
    /* 0x0D4 */ float m_centerOffset;
    /* 0x0D8 */ float m_pivotOffset;
    /* 0x0DC */ int m_isHeavy;
    /* 0x0E0 */ float m_acceleration;
    /* 0x0E4 */ float m_throttleGrip;
    /* 0x0E8 */ float m_brakeDeceleration;
    /* 0x0EC */ float m_maxTurnSpeed;
    /* 0x0F0 */ float m_steerSpeed;
    /* 0x0F4 */ float m_fullGripSpeed;
    /* 0x0F8 */ float m_rollingFriction;
    /* 0x0FC */ float m_forwardDrag;
    /* 0x100 */ float m_sideFriction;
    /* 0x104 */ float m_turnSlowdown;
    /* 0x108 */ float m_spinFriction;
    /* 0x10C */ float m_spinDrag;
    /* 0x110 */ float m_velocityTurnRatio;
    /* 0x114 */ float m_powerSlideDuration;
    /* 0x118 */ float m_slideGripScale;
    /* 0x11C */ float m_slideSpin;
    /* 0x120 */ float m_slideExitPush;
    /* 0x124 */ float m_wallBounce;
    /* 0x128 */ float m_wallSpin;
    /* 0x12C */ float m_wallPush;
    /* 0x130 */ float m_carBounce;
    /* 0x134 */ float m_carSpin;
    /* 0x138 */ float m_carPush;
    /* 0x13C */ float m_heavyPush;
    /* 0x140 */ int unk140;    // only copied to unk56C
    /* 0x144 */ int unk144;    // only copied to unk570
    /* 0x148 */ float m_boostAcceleration;
    /* 0x14C */ float m_boostDuration;
    /* 0x150 */ float unk150;  // only copied to unk584
    /* 0x154 */ float m_rollPerSideSpeed;
    /* 0x158 */ float m_bobRate1;
    /* 0x15C */ float m_bobRate2;
    /* 0x160 */ float m_bobSize;
    /* 0x164 */ float m_gooDrag;
    /* 0x168 */ const char* m_shadowTemplateName;
    /* 0x16C */ float m_offRoadDrag;
    /* 0x170 */ float m_offRoadBobScale;
};

// A car's think part
class IThink_FI_Car : public IThinkPlayer {
public:
    IThink_FI_Car();
    virtual ~IThink_FI_Car();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();
    virtual AnimControllerEntry* GetAnimations(int* a_count);
    virtual void NameAnimations();

    void UpdateAnimations();
    // Stops the car and takes its object's place again
    void ResetMotion();
    void OnNewLap();
    // Grip, drag, sliding, spinning and goo (goo never, see m_gooCount)
    void ApplyFriction(float a_dt);
    // Where the spheres are now and after a_dt (once a frame)
    void UpdateSpheres(float a_dt);
    // The time until it hits a wall (a_dt if it doesn't)
    float FindWallHit(float a_dt);
    // The time until it hits another car (a_time if no sooner than that)
    float FindCarHit(float a_time, float a_dt);
    // Sets it spinning from a push at a_point
    void SpinFromPush(Vector3* a_point, Vector3* a_push);
    // Moves it, bouncing off walls and cars
    void Move(float a_dt);
    // Sets its object's transform, leaning and bobbing
    void UpdateBody(float a_dt);
    // Places the shadow, and finds whether it's off the road or on a ripple strip
    void UpdateShadow();
    // By the pad, or for a computer's car by DriveComputer
    void Drive(float a_dt);
    // While the scripts have it
    void Coast(float a_dt);
    void DriveComputer(float a_dt);
    // Call a function of its object's script
    void CallScript(const char* a_name);
    void CallScriptWithFloat(const char* a_name, float a_value);
    void CallScriptWithObject(const char* a_name, GameObject* a_other, float a_value);

    // Moves the steering towards m_targetSteering
    void UpdateSteering(float a_dt);

    /* 0x39C */ AnimControllerEntry m_anims[FI_ANIM_COUNT];
    /* 0x4EC */ const char* m_managerName;  // the race's object
    /* 0x4F0 */ GameObjectHandle m_manager;
    /* 0x4F4 */ float m_halfLength;
    /* 0x4F8 */ float m_width;
    /* 0x4FC */ float m_noseLength;    // the front part, where the spheres get smaller
    /* 0x500 */ float m_centerOffset;  // how far behind the object's origin the car's middle is
    /* 0x504 */ float m_pivotOffset;   // where it turns round, along from the middle
    /* 0x508 */ int m_isHeavy;         // shoves the others aside; no car in the game's data is
    /* 0x50C */ float m_acceleration;
    /* 0x510 */ float m_throttleGrip;  // grip the throttle adds, 0 to 1
    /* 0x514 */ float m_brakeDeceleration;
    /* 0x518 */ float m_maxTurnSpeed;
    /* 0x51C */ float m_steerSpeed;       // how fast the steering moves
    /* 0x520 */ float m_fullGripSpeed;    // the forward speed that gives full grip
    /* 0x524 */ float m_rollingFriction;  // constant, against the forward speed
    /* 0x528 */ float m_forwardDrag;      // in proportion to it
    /* 0x52C */ float m_sideFriction;
    /* 0x530 */ float m_spinFriction;
    /* 0x534 */ float m_spinDrag;
    /* 0x538 */ float m_velocityTurnRatio;  // how much of a turn the velocity follows
    /* 0x53C */ float m_turnSlowdown;       // forward speed lost in a turn
    /* 0x540 */ float m_powerSlideDuration;
    /* 0x544 */ float m_slideGripScale;  // on the side grip while sliding or spinning
    /* 0x548 */ float m_slideSpin;       // spin the stick adds in a slide
    /* 0x54C */ float m_slideExitPush;   // side speed turned forwards when a slide is caught
    /* 0x550 */ float m_wallBounce;
    /* 0x554 */ float m_wallSpin;
    /* 0x558 */ float m_wallPush;
    /* 0x55C */ float m_carBounce;
    /* 0x560 */ float m_carSpin;
    /* 0x564 */ float m_carPush;
    /* 0x568 */ float m_heavyPush;
    /* 0x56C */ int unk56C;                // unk40's start value (unk40 is never read)
    /* 0x570 */ int unk570;                // added to unk40 each lap (unk40 is never read)
    /* 0x574 */ float m_boostAcceleration;
    /* 0x578 */ float m_boostDuration;
    /* 0x57C */ float m_defaultBoostAcceleration;
    /* 0x580 */ float m_defaultBoostDuration;
    /* 0x584 */ float unk584;              // loaded from the level, never read
    /* 0x588 */ float m_rollPerSideSpeed;  // lean
    /* 0x58C */ float m_bobRate1;          // bobbing per distance driven
    /* 0x590 */ float m_bobRate2;
    /* 0x594 */ float m_bobSize;
    /* 0x598 */ IThink_FI_CarState m_engine;
    /* 0x5C0 */ IThink_FI_CarMatrix m_matrix;  // where it is, without the lean
    /* 0x600 */ FI_CarSphere m_spheres[12];
    /* 0x810 */ bool m_areSpheresUpdated;  // this frame
    /* 0x814 */ IThink_FI_CarMotion m_motion;
    /* 0x87C */ IThink_FI_CarMotion unk87C;  // never used
    /* 0x8E4 */ int m_scriptedState;         // 1 while the scripts have it
    /* 0x8E8 */ char unk8E8[8];              // never used
};

IThink_FI_Car* CreateIThink_FI_Car(FICar* a_object, IThink_FI_CarData* a_data);
void BindFICarLib(gmMachine* a_machine);

#endif
