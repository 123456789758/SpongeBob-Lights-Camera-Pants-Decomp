#ifndef GAME_ITHINK_PH_PLAYER_H
#define GAME_ITHINK_PH_PLAYER_H

#include "engine/physics/CollisionObject.h"
#include "engine/macros.h"
#include "game/players/IThinkPlayer.h"
#include "game/minigames/boatingschool/pedalofhonor/IThink_PH_Manager.h"

// Pedal of Honor: The player's think part: a bike that keeps to a lane, jumps off ramps and does
// tricks.
// The file name is made up (the original's isn't known), as are the names; unknown things keep
// their address names.

class IMoveBiPed;
class IAnimate;

// The game actions it reads
enum {
    PH_ACTION_PEDAL = 0x58,        // A
    PH_ACTION_TRICK_SMALL = 0x59,  // B
    PH_ACTION_TRICK_LONG = 0x5A,   // X
    PH_ACTION_TRICK_MEDIUM = 0x5B  // Y
};

// What the player is doing
enum PHPlayerState {
    PH_STATE_RIDING,
    PH_STATE_SCRIPTED,
    PH_STATE_CRASHING
};

enum PHJumpStage {
    PH_JUMP_NONE,
    PH_JUMP_APPROACH,  // on the ramp, before the take-off point
    PH_JUMP_TAKE_OFF,  // going up, still on the floor
    PH_JUMP_AIR
};

enum PHTrick {
    PH_TRICK_NONE = -1,
    PH_TRICK_SMALL,
    PH_TRICK_MEDIUM,
    PH_TRICK_LONG,
    PH_TRICK_COUNT
};

// The animations, after their names
enum PHPlayerAnim {
    PH_ANIM_IDLE,
    PH_ANIM_PEDAL_SLOW,
    PH_ANIM_PEDAL_LEFT_SLOW,
    PH_ANIM_PEDAL_RIGHT_SLOW,
    PH_ANIM_PEDAL_FAST,
    PH_ANIM_PEDAL_LEFT_FAST,
    PH_ANIM_PEDAL_RIGHT_FAST,
    PH_ANIM_PEDAL_ROUGH,
    PH_ANIM_TREE_HIT,
    PH_ANIM_WALL_HIT,
    PH_ANIM_JUMP_IDLE,
    PH_ANIM_TRICK_SMALL,
    PH_ANIM_TRICK_MEDIUM,
    PH_ANIM_TRICK_LONG,
    PH_ANIM_JUMP_LAND,
    PH_ANIM_JUMP_STACK,
    PH_ANIM_UNUSED,  // given no name, never played
    PH_ANIM_COUNT
};

// The difficulty curves, after the names of the ones the game's data gives
enum PHCurve {
    PH_CURVE_BOT_BOOST_INTELLIGENCE = 1,  // how likely a computer player fits its tricks in a jump
    PH_CURVE_MAX_SPEED_MODIFIER = 3,
    PH_CURVE_BOOST_HARMONIC = 4  // how a boost comes in
};

// What the think part is made from
struct IThink_PH_PlayerData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_managerName;  // the ramp manager object
    /* 0xC8 */ int m_lane;
    /* 0xCC */ const char* m_cameraTargetName;
    /* 0xD0 */ float m_sideSpeed;
    /* 0xD4 */ float m_maxSpeed;
    /* 0xD8 */ float m_acceleration;
    /* 0xDC */ float m_friction;
    /* 0xE0 */ float m_slowFriction;
    /* 0xE4 */ float m_slowFactor;
    /* 0xE8 */ float m_treeSpeedScale;
    /* 0xEC */ float m_treeSlowTime;
    /* 0xF0 */ float m_consecutiveJumpTime;
    /* 0xF4 */ int m_consecutiveJumpPoints;
    /* 0xF8 */ Vector3 m_crashImpulse;
    /* 0x104 */ float m_trickAnimSpeedEasy;
    /* 0x108 */ float m_trickAnimSpeedMedium;
    /* 0x10C */ float m_trickAnimSpeedHard;
};

class IThink_PH_Player : public IThinkPlayer {
public:
    IThink_PH_Player();
    virtual ~IThink_PH_Player();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    // 0x801D76F8
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ARRAY_SIZE(m_anims);
        return m_anims;
    }
    virtual void NameAnimations();
    virtual void OnAnimationEvent(AnimControllerEntry* a_anim, const char* a_event);

    // Takes a PHPlayerState
    void SetState(int a_state);
    // A frame of each state
    void UpdateRiding(float a_dt);
    void UpdateScripted(float a_dt);
    void UpdateCrashing(float a_dt);
    // A computer player steers itself; a_pedal is set when it can pedal
    void SteerComputer(float a_dt, bool* a_pedal);
    // A computer player's next trick
    int PickTrick();
    // Also tells the script; the score stays 0 or more
    void AddToScore(int a_points);
    // NULL if it's gone
    IThink_PH_Manager* GetRampManager();
    void UpdateAnimations(IMoveBiPed* a_mover, IAnimate* a_animate);
    // Crashes into something solid, hits a coral tree or rides onto slow terrain (gravel, goo)
    void HandleCollision(GameObject* a_other, CollisionHit* a_hit);
    // Which way (-1, 0, 1) to steer on the way to a_target
    int ChooseSide(Vector3Inline* a_target);
    // Takes off from the ramp the player is on; a_rampLength is for telling when it has passed it
    void ActivateRamp(float a_rampLength);

    /* 0x39C */ int m_state;       // a PHPlayerState
    /* 0x3A0 */ bool m_isScripted;  // the scripts are in charge
    /* 0x3A1 */ char unk3A1[3];     // never used
    /* 0x3A4 */ bool m_needsNewTricks;
    /* 0x3A8 */ int m_botTricks[10];  // a computer player's tricks for this jump
    /* 0x3D0 */ int m_botTrickIndex;
    /* 0x3D4 */ int m_score;
    /* 0x3D8 */ Vector3 m_velocity;  // x along the lane, y up, z across
    /* 0x3E4 */ float m_speedScale;  // on the top speed: a boost above 1, a coral tree below
    /* 0x3E8 */ bool m_isOnGround;   // false from a ramp until landing; never read
    /* 0x3E9 */ bool m_isSpeedScaled;
    /* 0x3EC */ float m_speedScaleTime;
    /* 0x3F0 */ float m_speedScaleDuration;
    /* 0x3F4 */ float m_speedScaleStart;
    /* 0x3F8 */ float m_speedScaleTarget;
    /* 0x3FC */ float m_jumpSpeedFraction;  // of the top speed, when it took the ramp
    /* 0x400 */ bool m_isPedalling;
    /* 0x404 */ float m_jumpSpeed;  // upwards
    /* 0x408 */ float m_takeOffX;
    /* 0x40C */ int m_jumpStage;  // a PHJumpStage
    /* 0x410 */ int m_rampType;   // -1 before the first ramp
    /* 0x414 */ float m_jumpDuration;
    /* 0x418 */ float m_airTime;
    /* 0x41C */ bool m_hasStacked;              // landed in the middle of a trick
    /* 0x420 */ float m_consecutiveJumpTime;    // a jump this soon after the last one scores more
    /* 0x424 */ int m_consecutiveJumpPoints;
    /* 0x428 */ float m_timeSinceLanding;
    /* 0x42C */ bool m_isOnSlowTerrain;
    /* 0x42D */ bool m_isTouchingSlowTerrain;  // this frame
    /* 0x430 */ String m_slowTerrainName;
    /* 0x434 */ float m_sideSpeed;
    /* 0x438 */ float m_maxSpeed;
    /* 0x43C */ float m_acceleration;
    /* 0x440 */ float m_friction;
    /* 0x444 */ float m_slowFriction;  // on slow terrain
    /* 0x448 */ float m_slowFactor;    // on the speeds there
    /* 0x44C */ float m_treeSpeedScale;
    /* 0x450 */ float m_treeSlowTime;
    /* 0x454 */ Vector3 m_crashImpulse;
    /* 0x460 */ float m_trickAnimSpeedEasy;  // by the difficulty; computer players use the medium one
    /* 0x464 */ float m_trickAnimSpeedMedium;
    /* 0x468 */ float m_trickAnimSpeedHard;
    /* 0x46C */ const char* m_managerName;
    /* 0x470 */ GameObjectHandle m_rampManager;
    /* 0x474 */ int m_lane;
    /* 0x478 */ const char* m_cameraTargetName;
    /* 0x47C */ GameObjectHandle m_cameraTarget;
    // The collision callback it replaced
    /* 0x480 */ void (*m_prevOnTouch)(CollisionObject* a_self, CollisionObject* a_other, int a_touch,
                                      CollisionHit* a_hit);
    /* 0x484 */ bool m_isHitByTree;
    /* 0x485 */ bool m_hasJustLanded;
    /* 0x488 */ int m_trick;          // a PHTrick
    /* 0x48C */ float m_inputCutOff;  // how far through a trick the next one can start
    /* 0x490 */ AnimControllerEntry m_anims[PH_ANIM_COUNT];
    /* 0x7C0 */ float m_rampLength;  // of the activated ramp, or -1; named after the script's m_rampLength
    /* 0x7C4 */ float m_rampStartX;  // the player's x when it activated it
};

IThink* CreateIThink_PH_Player(GameObject* a_object, ObjectData* a_data);
void BindPHPlayerLib(gmMachine* a_machine);

#endif
