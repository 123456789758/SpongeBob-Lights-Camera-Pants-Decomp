#ifndef GAME_ITHINK_IP_PLAYER_H
#define GAME_ITHINK_IP_PLAYER_H

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include "engine/physics/CollisionObject.h"
#include "game/players/IThinkPlayer.h"
#include "game/util/Rotation.h"
#include "game/minigames/goolagoon/inflatablepants/IP_Bot.h"
#include "game/minigames/goolagoon/inflatablepants/IPPlayer.h"
#include "game/system/CallScriptFunction.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include "engine/macros.h"

// Inflatable Pants: The player's think part (IThink_IP_Player.cpp): pumping up the pants to fly,
// steering with the air let out, running back in, colliding, and the settings it's made with.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

class gmMachine;
class gmThread;
class Gamepad;
class IMoveBiPed;
class IPPlayer;
class SoundInstance;
struct Plane;

// The game actions it reads
enum {
    IP_ACTION_PUMP = 0x51,        // A
    IP_ACTION_RELEASE = 0x52,     // B: held to let the air out
    IP_ACTION_RELEASE_ALT = 0x53  // X
};

// The player's animations
enum IP_Anim {
    IP_ANIM_IDLE,
    IP_ANIM_WALK,
    IP_ANIM_RUN,
    IP_ANIM_FLOAT,
    IP_ANIM_FLOAT_FORWARD,
    IP_ANIM_FLOAT_BACKWARD,
    IP_ANIM_FLOAT_EXPLODED,
    IP_ANIM_FLOAT_INFLATE,
    IP_ANIM_FLOAT_BUMP_UP,
    IP_ANIM_FLOAT_BUMP_DOWN,
    IP_ANIM_JUMP,
    IP_ANIM_UNUSED_11,  // never named, so never loaded
    IP_ANIM_UNUSED_12,
    IP_ANIM_COUNT
};

// Indices into IP_PlayerParams::m_moveTuning
enum IP_MoveTuning {
    IP_TUNE_JUMP_SPEED,          // upward speed at take-off
    IP_TUNE_LIFT_PER_HEIGHT,     // pull toward the float height, per metre away
    IP_TUNE_LIFT_UP,             // added to it going up,
    IP_TUNE_LIFT_DOWN,           // and going down
    IP_TUNE_MAX_FALL_SPEED,
    IP_TUNE_EXPLODE_TURN_RATE,   // degrees a second
    IP_TUNE_EXPLODE_SPEED,
    IP_TUNE_EXPLODE_ACCEL,
    IP_TUNE_EXPLODE_NEAR_Z,      // the z it flies out to (made negative)
    IP_TUNE_EXPLODE_RETURN_X,    // where it comes back from the screen's left edge
    IP_TUNE_EXPLODE_LOOP_RATE,   // loops a second
    IP_TUNE_UNUSED_11,
    IP_TUNE_DRAG_FULL,           // the drag's multiplier when full
    IP_TUNE_DRAG_PER_SPEED,
    IP_TUNE_DRAG,
    IP_TUNE_MAX_TILT,            // degrees, with the stick right over
    IP_TUNE_TILT_RATE,           // degrees a second
    IP_TUNE_STICK_ACCEL_X,
    IP_TUNE_STICK_ACCEL_Y,
    IP_TUNE_STEER_SPEED_LIMIT,   // the least the speed limit is while steering,
    IP_TUNE_RELEASE_SPEED_LIMIT, // and while air is let out
    IP_TUNE_COUNT
};

// Indices into IP_PlayerParams::m_otherTuning
enum IP_OtherTuning {
    IP_TUNE_RUN_SPEED_SCALE,
    IP_TUNE_ANIM_SHARE,        // the part of an animation played over the others that counts
    IP_TUNE_MAX_SLIDE_SPEED,   // of the slide during such an animation
    IP_TUNE_SLIDE_PER_SPEED,
    IP_TUNE_DEFLATE_SOUND_MIN_TIME,
    IP_TUNE_DEFLATE_SOUND_TIME_SCALE,
    IP_OTHER_TUNE_COUNT
};

// The player's settings, from its data
struct IP_PlayerParams {
    // Margins kept from the screen's right and top edges, besides the radius
    /* 0x00 */ float m_rightMargin;
    /* 0x04 */ float m_topMargin;
    // How far across the screen (0 to 1) a player running in takes off, by itself or with a pump
    /* 0x08 */ float m_autoTakeOffAt;
    /* 0x0C */ float m_takeOffAt;
    /* 0x10 */ float m_maxFloatHeight;  // over the ground, when full
    // The speed after bouncing off an object, and after bumping a player: speed * scale + add
    /* 0x14 */ float m_bounceAdd;
    /* 0x18 */ float m_bounceScale;
    /* 0x1C */ float m_bumpAdd;
    /* 0x20 */ float m_bumpScale;
    /* 0x24 */ float m_fullBumpSpeed;  // the speed change that plays the bump animation at full weight
    /* 0x28 */ float m_pumpDelay;      // between pumps
    /* 0x2C */ float m_pumpAmount;     // air per pump
    /* 0x30 */ float m_leftScreenDistance;  // past the left edge, where it counts as gone
    /* 0x34 */ float m_rightLimit;     // how far ahead of the camera it can get
    /* 0x38 */ const char* m_managerName;
    /* 0x3C */ float m_moveTuning[IP_TUNE_COUNT];        // IP_MoveTuning
    /* 0x90 */ float m_otherTuning[IP_OTHER_TUNE_COUNT];  // IP_OtherTuning
    /* 0xA8 */ const char* m_deflateSoundName;
};

// The data the think part's made from
struct IP_PlayerThinkData : public IThinkPlayerData {
    /* 0xC4 */ IPPlayerSettings m_playerSettings;  // the character's, for IPPlayer
    /* 0xE8 */ IP_PlayerParams m_params;
    /* 0x194 */ IP_PantsAirParams m_airParams;
    /* 0x1C8 */ float m_botRunSpeedScale;
    /* 0x1CC */ unsigned char m_startsScripted;
};

// A value that may not be set yet
template <class T>
struct IP_Optional {
    IP_Optional() : m_isSet(false) {}
    // Whether it's set to a_value
    bool operator==(const T& a_value) const { return m_isSet && m_value == a_value; }

    /* 0x00 */ T m_value;
    bool m_isSet;  // at sizeof(T)
};

// A cooldown: it can go off once a frame, and only when its time's run out
struct IP_Cooldown {
    IP_Cooldown() : m_timeLeft(0.0f), m_period(0.1f), m_isReady(true) {}
    bool TryGoOff() {
        if (m_isReady) {
            m_isReady = false;
            bool ran = !(m_timeLeft > 0.0f);
            m_timeLeft = m_period;
            return ran;
        }
        return false;
    }

    // Once a frame
    void Step(float a_dt) {
        m_isReady = true;
        if (GetTimeLeft() > 0.0f) {
            m_timeLeft -= a_dt;
        }
    }

    float GetTimeLeft() const {
        return m_timeLeft;
    }

    /* 0x00 */ float m_timeLeft;
    /* 0x04 */ float m_period;
    /* 0x08 */ bool m_isReady;  // it hasn't gone off this frame
};

// Something hit on the way
struct IP_Hit {
    IP_Hit()
        : m_object(0), m_point(0.0f, 0.0f, 0.0f), m_normal(0.0f, 0.0f, 0.0f), m_from(0.0f, 0.0f, 0.0f),
          m_fraction(-1.0f), m_isInside(false) {}

    /* 0x00 */ GameObject* m_object;  // NULL for the level
    /* 0x04 */ Vector3 m_point;
    /* 0x10 */ Vector3 m_normal;
    /* 0x1C */ Vector3 m_from;      // where the player was
    /* 0x28 */ float m_fraction;    // how far along the way (0-1)
    /* 0x2C */ bool m_isInside;     // it was already touching
};

class IThink_IP_Player : public IThinkPlayer {
public:
    IThink_IP_Player();
    virtual ~IThink_IP_Player();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();
    virtual int SetProperty(const char* a_name, const char* a_value);
    // 0x801CDD34
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ARRAY_SIZE(m_anims);
        return m_anims;
    }
    virtual void NameAnimations();

    // Changes between being in control (0) and running back in (1)
    void SetRunInSequence(int a_state, bool a_force);
    void ClearVelocity();
    // Calls OnFinishLineCrossed, once
    void CheckFinishLine();
    // Plays the sound of air being let out
    void UpdateDeflateSound(float a_dt);
    // Keeps it from going through obstacles again too soon, and from sinking into players below
    void UpdateSolidity(float a_dt);
    // Cuts a push short sideways and at the screen's right edge
    Vector3 LimitPush(Vector3 a_push);
    bool IsExploding();
    void CallOnReleaseValveStateChange(bool a_isOpen);
    void CallOnOverInflated();
    // Makes the object pass through things, or (if a_isSolid and there's room) solid again
    static bool SetSolid(GameObject* a_object, bool a_isSolid, int a_group, unsigned int a_blockMask);
    void SteerInAir(float a_dt, float a_stickX, float a_stickY);
    // Flies or runs by the pad's stick
    void SteerByPad(float a_dt, GameObject* a_camera, Gamepad* a_pad, IMoveBiPed* a_mover);
    // Whether it moves by m_velocity rather than by its mover's walking
    bool IsFlying();
    // Lets air out, pushing it along; while exploding, flies it instead
    void ReleaseAir(float a_dt);
    void SetGravityOff(bool a_isOff);
    // Its own movement: floating, turning, drag
    void UpdateMovement(float a_dt);
    // The animation played over the others (NULL if none)
    AnimControllerEntry* GetOverAnim();
    bool HasOverAnim();
    void Land();
    // Hands it back to its mover
    void StopFlying();
    // 0 at the screen's left edge, 1 at the right
    float GetScreenPosX();
    // How far it (or a_position) is from as far right, or as high, as it can be
    float GetRoomRight();
    float GetRoomRightOf(const Vector3& a_position);
    float GetRoomAbove(const Vector3& a_position);
    void SetAirborne(bool a_isAirborne);
    // Calls OnPlayerLeftScreen once off the left edge, and starts it running back in
    void CheckLeftScreen(bool a_isExploded);
    // Keeps it on its line and on the screen, and turns it during an animation played over the others
    void KeepOnScreen(float a_dt);
    // Puts it back left of the screen, above the ground
    void PutBackOnScreen();
    void StartRunIn();
    // Running on the ground until it takes off
    void UpdateRunIn(float a_dt);
    float GetRunSpeed();
    // The camera's view planes
    Plane GetScreenTop();
    Plane GetScreenRight();
    Plane GetScreenLeft();
    GameObject* GetCamera();
    // a_axis: 0 across, 1 up, 2 forward
    void TurnAboutAxis(float a_angle, int a_axis);
    void SetExploding(bool a_isExploding);
    float GetRadius();
    void MoveByVelocity(float a_dt);
    // Moves it by a_delta, cut off at the screen's right and top edges
    void MoveOnScreen(Vector3* a_delta);
    // What it would hit going from a_from to a_to
    bool FindHit(const Vector3* a_from, const Vector3* a_to, const Array<GameObjectHandle>* a_touched,
                 IP_Hit* a_result);
    bool HitFromInside(float a_radius, const Vector3* a_from, CollisionObject* a_found,
                       const Array<GameObjectHandle>* a_touched, IP_Hit* a_result);
    // Takes the part of the velocity going into a surface out of it
    bool SlideAlong(const Vector3* a_normal, IP_Hit* a_result);
    // Fills a_result for a hit (slides along the object if it was touched last step)
    bool FillHit(const Vector3* a_from, const CollisionHit* a_hit, const Array<GameObjectHandle>* a_touched,
                 IP_Hit* a_result, bool* a_wasTouched);
    void BounceOffObject(GameObject* a_object, const Vector3* a_point, Vector3 a_normal);
    void BumpPlayer(GameObject* a_other, const Vector3* a_point, const Vector3* a_from,
                    const Vector3* a_otherCenter);
    void HandleHit(const IP_Hit* a_hit);
    void ShareBump(float a_speed, const Vector3* a_normal, const Vector3* a_direction,
                   IThink_IP_Player* a_other);
    // Adds to its velocity (not on the ground); a_keepsSpeed: it can't get faster
    void AddPush(const Vector3* a_push, bool a_keepsSpeed);
    void StartBumpAnim(float a_strength, int a_anim);
    float GetMaxFallSpeed();
    // How high over the ground the air in it holds it
    float GetFloatHeight();
    // How much it slows down this step
    float GetDrag(float a_dt);
    // Pumps in more air, if it can
    bool Pump();
    // Take-off (true), or back to running
    void SetJumping(bool a_isJumping);
    bool IsJumping();
    void TurnToFace(float a_dt, float a_rate, const Vector3* a_direction);
    // The flight after the pants explode (nothing starts it)
    void UpdateExplodeFlight(float a_dt);
    // Calls OnEntityCollide when it starts touching an obstacle
    void CheckObstacles();
    bool IsOnGround() { return m_isPlayerOnGround; }
    // By pad, by the bot or by the scripts
    void UpdateSteering(float a_dt);
    IPPlayer* GetIPPlayer();
    GameObject* GetManagerObject();
    void SteerByBot(float a_dt);
    void UpdateFlyingAnims(float a_dt);
    void UpdateAnims(float a_dt, IMoveBiPed* a_mover, IAnimate* a_animate);
    // Knocked spinning, or no longer
    void OnDebrisCollision(bool a_isHit);
    // The difficulty curve's value, 0 to 1
    float GetSkill();

    /* 0x39C */ AnimControllerEntry m_anims[IP_ANIM_COUNT];
    /* 0x60C */ int m_isInRunInSequence;  // 0 in control, 1 running back in
    /* 0x610 */ Vector3 m_velocity;
    /* 0x61C */ Vector3 m_lastVelocity;
    /* 0x628 */ Vector3 m_gravityVelocity;       // the part of it gravity has given,
    /* 0x634 */ Vector3 m_frameGravityVelocity;  // and gave this frame
    /* 0x640 */ float m_pumpWait;                // until it can pump again
    /* 0x644 */ float m_sincePump;
    /* 0x648 */ bool m_isAutoReleasing;  // air is let out by itself, a while after a pump
    /* 0x64C */ float m_overInflatedTime;  // the bot reads it, but nothing counts it up
    /* 0x650 */ bool m_isGravityOn;
    /* 0x654 */ float m_gravityReturnTime;
    /* 0x658 */ bool m_isGravityReturning;  // gravity is fading back in
    /* 0x659 */ bool m_isPlayerOnGround;
    /* 0x65C */ Array<GameObjectHandle> m_touching;
    /* 0x66C */ bool m_hasHitGround;  // it has to land
    /* 0x670 */ AnimControllerEntry* m_morphAnim;  // the animation whose morph swells the pants
    /* 0x674 */ float m_bumpStrength;
    /* 0x678 */ float m_bumpTime;  // left of the bump animation
    /* 0x67C */ IP_Optional<int> m_bumpAnim;
    /* 0x684 */ float m_bumpSpeedLeft;  // how much extra speed bumps may still give; refills
    /* 0x688 */ bool m_isValveOpen;
    /* 0x689 */ bool m_scriptedState;  // the scripts move it
    /* 0x68C */ IP_Optional<int> m_overAnim;  // played over the others; nothing sets one
    /* 0x694 */ Vector3 m_landVelocity;       // its velocity when it landed
    /* 0x6A0 */ float m_faceTurnSpeed;
    /* 0x6A4 */ float m_standUpSpeed;
    /* 0x6A8 */ int m_faceTurnStage;  // of KeepOnScreen's turns: 0 not begun, 1 turning, 2 done
    /* 0x6AC */ int m_standUpStage;
    /* 0x6B0 */ bool m_isPumpAnimWanted;
    /* 0x6B1 */ bool m_isPumpAnimStarted;
    /* 0x6B2 */ bool m_isJumping;
    /* 0x6B3 */ bool m_isAnimStarted;  // of the jump or the animation played over the others
    /* 0x6B4 */ Vector3 m_turnDirection;  // the way it's turning to (zero: none)
    /* 0x6C0 */ unsigned char m_movedRightFrames;  // counts down after it moved right
    /* 0x6C4 */ float m_botRunSpeedScale;
    /* 0x6C8 */ bool m_isBotSteeringRound;  // the bot's running steers round things
    /* 0x6CC */ float m_botWaitTime;        // before the bot starts
    /* 0x6D0 */ IP_PlayerParams m_params;
    /* 0x77C */ char unk77C[0x784 - 0x77C];      // never used
    /* 0x784 */ Vector3 m_movement;              // this frame's
    /* 0x790 */ IP_PantsAir m_air;
    /* 0x7E8 */ SpinRotator unk7E8;              // never updated; only read into an unused sine
    /* 0x800 */ SpinRotator m_debrisSpin;
    /* 0x818 */ SpinRotator m_explodeSpin;
    /* 0x830 */ IP_Bot* m_bot;  // steers it when no pad does
    /* 0x834 */ float m_sequenceTime;  // since m_isInRunInSequence changed
    /* 0x838 */ float m_liftAccel;     // the pull toward the float height
    /* 0x83C */ Vector3 m_scriptedVelocity;
    /* 0x848 */ IP_Optional<Vector3> m_groundBelow;
    /* 0x858 */ IP_Optional<bool> m_isGravityOff;
    /* 0x85A */ bool m_isPassingThrough;  // it's to be made solid again once there's room
    /* 0x85C */ int m_solidBlockMask;
    /* 0x860 */ bool m_isMoverGravityOn;
    /* 0x864 */ float m_stickX;
    /* 0x868 */ Vector3 m_stick;
    /* 0x874 */ IP_Cooldown m_collideSoundCooldown;
    /* 0x880 */ int m_explodeStage;  // of the flight after exploding, 0 when not; nothing starts it
    /* 0x884 */ float m_explodeTime;
    /* 0x888 */ bool m_hasFinished;  // crossed the finish line
    /* 0x88C */ float m_debrisTime;
    /* 0x890 */ bool m_isHitByDebris;  // spinning from it
    /* 0x894 */ float m_standPull;     // gravity's share while standing on a player
    /* 0x898 */ bool unk898;           // cleared, never set
    /* 0x899 */ bool m_isPushingApart;
    /* 0x89A */ bool m_isPlankton;
    /* 0x89B */ bool m_isTouchingObstacle;
    /* 0x89C */ SoundInstance* m_deflateSound;  // plays while air comes out
    /* 0x8A0 */ float m_deflateSoundFade;
    /* 0x8A4 */ float m_releaseTime;  // how long air has been coming out
    /* 0x8A8 */ float m_deflateSoundTailTime;
    /* 0x8AC */ GameObjectHandle m_manager;
};

IThink_IP_Player* CreateIThink_IP_Player(GameObject* a_object, IP_PlayerThinkData* a_data);

// 0x801CD510
// Calls a_object's script function a_name with a flag
inline void IP_CallScriptWithFlag(const GameObject* a_object, const char* a_name, const bool& a_flag) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamInt(a_flag ? 1 : 0);
        gmCallScript::End();
    }
}

// 0x801CD788
// The same with the object collided with, the point and the speed change
inline void IP_CallScriptOnCollide(const GameObject* a_object, const char* a_name, GameObject* a_other,
                                   const Vector3& a_point, const float& a_speedChange) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamUser(a_other->m_script->GetUserObject());
        gmCallScript::AddParamUser(
            gmVector3_Create(gmCallScript::Thread()->GetMachine(), &a_point.x));
        gmCallScript::AddParamFloat(a_speedChange);
        gmCallScript::End();
    }
}

// 0x801CDAB4
// The same with another object
inline void IP_CallScriptWithObject(const GameObject* a_object, const char* a_name, GameObject* a_other) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamUser(a_other->m_script->GetUserObject());
        gmCallScript::End();
    }
}

#endif
