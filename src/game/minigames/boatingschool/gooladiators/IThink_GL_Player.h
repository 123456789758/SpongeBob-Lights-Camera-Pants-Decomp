#ifndef GAME_ITHINK_GL_PLAYER_H
#define GAME_ITHINK_GL_PLAYER_H

#include "engine/EngineTypes.h"
#include "engine/macros.h"
#include "engine/objects/GameObject.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/parts/IMove.h"
#include "engine/files/ResourceSystem.h"
#include "game/players/IThinkPlayer.h"

// Goo-ladiators: the rider on a unicycle. A pad, a computer player or a script steers it; it fires
// goo, bumps into others, can be knocked off the arena and is brought back by the hook.
// The file name is made up (the original's isn't known). The names are made up; the members named
// after the script's properties use their real names. Unknown things keep their address names.

class gmMachine;
class CollisionObject;
class SoundInstance;
class IThink_GL_Manager;
class IThink_GL_Launcher;
class IThink_GL_Stream;
class GL_ComputerPlayer;
struct GL_FloorVector;

// The game actions a rider reads
enum {
    GL_ACTION_CHARGE = 0x40,    // A: held to charge the goo
    GL_ACTION_BRAKE = 0x41,     // B
    GL_ACTION_BRAKE_ALT = 0x42  // X
};

enum GL_RiderState {
    GL_RIDER_RIDING,
    GL_RIDER_RINGOUT,  // falling off the arena into the goo
    GL_RIDER_HOOKED,
    GL_RIDER_DROPPING  // let go by the hook
};

// What pushed a rider last
enum GL_PushType {
    GL_PUSH_NONE,
    GL_PUSH_GOO,
    GL_PUSH_BUMP  // ran into by another rider
};

// The kinds of impulse ApplyImpulse takes
enum GL_ImpulseType {
    GL_IMPULSE_NONE,
    GL_IMPULSE_PINBALL,  // from a script (GL_ApplyPinballImpulse)
    GL_IMPULSE_RIDER,
    GL_IMPULSE_BRAKE,
    GL_IMPULSE_STEER
};

enum GL_RiderAnim {
    GL_ANIM_IDLE,
    GL_ANIM_RIDE_FORWARD,
    GL_ANIM_RIDE_BACK,
    GL_ANIM_RIDE_LEFT,
    GL_ANIM_RIDE_RIGHT,
    GL_ANIM_RING_OUT,
    GL_ANIM_LIFE_LINE,  // hanging from the hook
    GL_ANIM_LINE_DROP,
    GL_ANIM_BUMP_FORWARD,
    GL_ANIM_BUMP_LEFT,
    GL_ANIM_BUMP_RIGHT,
    GL_ANIM_GOO_LAUNCH,
    GL_ANIM_COUNT
};

// The data of the rider's object
struct GLPlayerData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_managerName;
    /* 0xC8 */ const char* m_hookBoneName;      // the hook holds the rider by it
    /* 0xCC */ const char* m_launcherBoneName;  // the goo launcher is attached to it
    /* 0xD0 */ float m_dropHeight;              // how high above the start the hook lets go
    /* 0xD4 */ float m_drag;
    /* 0xD8 */ const char* m_launcherName;
    /* 0xDC */ float m_fireDelay;
    /* 0xE0 */ float m_maxFireSpeed;
    /* 0xE4 */ float unkE4;    // only copied to unk62C
    /* 0xE8 */ float m_fullBumpStrength;
    /* 0xEC */ float m_fullBumpSpeed;
    /* 0xF0 */ float m_minCounterToFire;
    /* 0xF4 */ float m_fallDepth;
    /* 0xF8 */ float m_fallSpeed;
    // The computer player's (IThink_GL_PlayerSkill)
    /* 0xFC */ float m_itemDelay;
    /* 0x100 */ float m_itemRange;
    /* 0x104 */ float m_edgeMargin;
    /* 0x108 */ float unk108;  // only copied to unk14
    /* 0x10C */ float m_maxChaseTime;
    /* 0x110 */ float m_maxPauseTime;
    /* 0x114 */ float m_pauseInterval;
    /* 0x118 */ float m_aimError;
    /* 0x11C */ float m_reactionTime;
};

class IMoveBiPed;

// A computer player's settings, kept in its rider's think part
struct IThink_GL_PlayerSkill {
    /* 0x00 */ bool m_steersRoundWalls;
    /* 0x04 */ float m_pauseTime;       // waits this out before steering (only ever 0)
    /* 0x08 */ float m_edgeMargin;      // how far it keeps from the edge
    /* 0x0C */ float m_itemDelay;       // without a new target before it takes a far one
    /* 0x10 */ float m_itemRange;       // how near a target has to be before that
    /* 0x14 */ float unk14;             // loaded from the level, never read
    /* 0x18 */ float m_maxChaseTime;
    /* 0x1C */ float m_maxPauseTime;    // of the random pauses, for the worst player
    /* 0x20 */ float m_pauseInterval;
    /* 0x24 */ float m_aimError;
    /* 0x28 */ float m_reactionTime;    // at the start of the game
};

// The last push a rider got, for deciding who scores a ring out
struct IThink_GL_PlayerPush {
    /* 0x00 */ Vector3 m_velocity;          // the rider's, when pushed
    /* 0x0C */ Vector3 m_counter;           // impulses since then that work against it
    /* 0x18 */ GameObjectHandle m_source;   // who pushed
    /* 0x1C */ int m_type;                  // GL_PushType
    /* 0x20 */ unsigned int m_order;        // the later push has the higher number
    /* 0x24 */ bool m_isPassedOn;           // taken over from the rider that bumped it
};

// The bump animation that's playing
struct IThink_GL_PlayerBump {
    IThink_GL_PlayerBump() { Reset(); }
    void Reset() {
        m_strength = 0.0f;
        m_weight = 0.0f;
        m_anim = -1;
    }

    /* 0x00 */ int m_anim;  // -1 none
    /* 0x04 */ float m_weight;
    /* 0x08 */ float m_strength;  // the speeds of the bumps, added up
};

class IThink_GL_Player : public IThinkPlayer {
public:
    IThink_GL_Player();
    virtual ~IThink_GL_Player();
    virtual void Update(float a_dt);
    // Also finds the manager, makes the goo launcher and, with no pad, a computer player
    virtual bool Activate();
    virtual int SetProperty(const char* a_name, const char* a_value);
    virtual void Release();
    virtual void Deactivate();
    // The animations and their number
    // 0x8015B4A4
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ARRAY_SIZE(m_anims);
        return m_anims;
    }
    // Names the animations
    virtual void NameAnimations();

    IThink_GL_Manager* GetManager();
    // Hangs it on the hook, or (NULL) lets it go, downwards at a_dropSpeed
    void SetHook(const GameObjectHandle* a_hook, float a_dropSpeed);
    // a_state is a GL_RiderState; a_force starts it over if it's the current one
    void SetState(int a_state, bool a_force);
    // Takes the control away from the pad or gives it back
    void SetScriptedState(bool a_isScripted);
    bool CanBeHit() const;
    // Turns collisions with the other riders on or off
    void SetBumping(bool a_isOn);
    void UpdateRideSound(float a_dt);
    void StepDropping(float a_dt);
    void StepRingOut(float a_dt);
    void StepRiding(float a_dt);
    bool HasFallen() const;
    float GetBallRadius() const;
    bool IsOutsideArena() const;
    // Moves by the velocity, stopping at what it hits. Returns the time left if a_isRestReturned, else 0
    float MoveAndBounce(Array<CollisionObject*>* a_colliders, bool a_isRestReturned, float a_dt);
    bool IsGooOut();
    void CallOnGooLaunchComplete();
    // The hook has let it go over the arena
    void DropIntoRing();
    // Fires goo charged by a_charge (0 to 1)
    void ThrowGoo(float a_charge);
    void FireGoo(bool a_isInstant);
    void ReadScriptProperties();
    IThink_GL_Launcher* GetLauncher();
    void StepControls(float a_dt);
    // While scripted: brakes, walks to the script's point and turns
    void StepScripted(float a_dt);
    // 0 to 1
    float GetSkill();
    void StepHooked(float a_dt);
    // Starts the invincibility again when it has run out
    void KeepInvincible();
    void UpdateAnimations(IMoveBiPed* a_mover, IAnimate* a_animate, float a_dt);
    // Collides with another rider; a_position and a_otherPosition are the centres of the two
    void Bump(GameObject* a_other, const Vector3* a_position, const Vector3* a_otherPosition);
    // Gives the other rider the part of a_direction along a_axis, and takes it off itself
    void ShareBump(const Vector3* a_axis, const Vector3* a_direction, IThink_GL_Player* a_other, float a_speed);
    // a_type is a GL_ImpulseType; a_source is the pinball of a pinball's impulse
    void ApplyImpulse(const Vector3* a_impulse, int a_type, GameObject* a_source);
    bool fn_80155CEC() const;
    // Drops the charge (a_isReset), or blocks it until the button is let go
    void StopCharging(bool a_isReset);
    void ReadPad(float a_dt);
    void Brake(float a_dt);
    // Charges while held and fires when let go; true if it fired
    bool UpdateCharge(bool a_isHeld, float a_dt);
    void CallOnLauncherChargeEnd();
    // 0 to 1
    float GetCharge() const;
    // Another rider's goo: pushed by the side of it, or hit by its tip
    void PushByGoo(IThink_GL_Stream* a_stream);
    void HitByGoo(IThink_GL_Stream* a_stream);
    void ClearPush();
    // Sends the script's OnPinballReact
    void ReactToPinball(GameObject* a_pinball);
    void SetPushVelocity();
    // Records a hit of type a_type by a_source (a_otherPush is the other rider's last push)
    void SetPush(int a_type, const GameObjectHandle* a_source, const IThink_GL_PlayerPush* a_otherPush,
                 float a_speed, float a_otherSpeed);
    // Takes over the push another rider had
    void CopyPush(const IThink_GL_PlayerPush* a_push);
    // Whether it's outside the arena; a_keepTime is how long the push then still counts
    bool IsPastEdge(float* a_keepTime);
    // Forgets the push if this impulse shows it has got away from it
    void TryClearPush(const Vector3* a_impulse);
    bool HasLeftPush(const Vector3* a_impulse);
    // How much of the push has been worked against (negative)
    float GetPushCounter() const;
    // Sets the velocity along the floor and plays the bump
    void SetFloorVelocity(const GL_FloorVector* a_velocity);
    void PlayBump(const GL_FloorVector* a_velocity);
    void StartBumpAnimation(int a_anim, float a_weight, float a_strength);
    // Its goo stream has met another rider's
    void CollideStreams(IThink_GL_Stream* a_stream, IThink_GL_Player* a_other, IThink_GL_Stream* a_otherStream,
                        const Vector3Inline& a_contact, float a_fraction, float a_otherFraction);
    // How much speed the drag takes off in a_dt
    float GetDrag(float a_dt) const;
    float GetAcceleration();
    // Copies the goo's m_gooForce, m_gooLength and m_gooColour to the script, or reads them back
    void Invalidate(bool a_isToScript);
    // Casts down from the point to find g_glFloorHeight, once
    void FindFloorHeight(const Vector3* a_position) const;
    // Calls the script's function of that name, if it has one
    void CallScriptFloat(const char* a_name, float a_value);
    void CallScript(const char* a_name);
    void StepComputer(float a_dt);

    GameObject* GetOwnerObject() const { return IComponent::m_owner; }

    /* 0x39C */ AnimControllerEntry m_anims[GL_ANIM_COUNT];
    /* 0x5DC */ IThink_GL_PlayerBump m_bump;
    /* 0x5E8 */ IThink_GL_PlayerSkill m_skill;
    /* 0x614 */ const char* m_managerName;
    /* 0x618 */ const char* m_launcherName;
    /* 0x61C */ float m_drag;
    /* 0x620 */ float m_fireDelay;  // between two goo shots
    /* 0x624 */ float m_fireDelayLeft;
    /* 0x628 */ float m_maxFireSpeed;  // it can't fire while going this fast
    /* 0x62C */ float unk62C;          // loaded from the level, never read
    /* 0x630 */ float m_fullBumpSpeed;
    /* 0x634 */ float m_fullBumpStrength;  // above this only the bump animation plays
    /* 0x638 */ float m_minCounterToFire;  // how much of a push it must counter before firing
    /* 0x63C */ float m_fallDepth;
    /* 0x640 */ float m_fallSpeed;
    /* 0x644 */ GameObjectHandle m_managerObject;
    /* 0x648 */ GameObjectHandle m_hook;
    /* 0x64C */ GameObjectHandle m_launcher;
    /* 0x650 */ GameObjectHandle m_lastHit;  // the object last moved into
    /* 0x654 */ Vector3 m_velocity;
    /* 0x660 */ Vector3 m_padVelocity;  // what the pad asks for
    /* 0x66C */ Vector3 m_heading;
    /* 0x678 */ Vector3 m_fireVelocity;  // the velocity when the goo was fired
    /* 0x684 */ IThink_GL_PlayerPush m_push;
    /* 0x6AC */ float m_pushTime;  // time spent outside the arena since the push
    /* 0x6B0 */ float m_fallen;    // how far it has sunk (negative)
    /* 0x6B4 */ int m_state;       // GL_RiderState
    /* 0x6B8 */ Vector3 m_walkTarget;
    /* 0x6C4 */ bool m_isWalking;
    /* 0x6C5 */ char unk6C5[3];     // never used
    /* 0x6C8 */ bool m_isStopping;  // brakes before walking
    /* 0x6CC */ Vector3 m_walkDirection;
    /* 0x6D8 */ Vector3 m_faceDirection;  // turns to it once there
    /* 0x6E4 */ bool m_isScripted;
    /* 0x6E8 */ unsigned int m_stateStep;
    /* 0x6EC */ bool m_isBumping;
    /* 0x6ED */ bool m_isLaunchAnimStarted;
    /* 0x6EE */ bool m_isChargeStarted;  // OnLauncherChargeEnd is still owed
    /* 0x6EF */ bool m_isCharging;
    /* 0x6F0 */ bool m_isChargeInterrupted;
    /* 0x6F4 */ float m_chargeTime;
    /* 0x6F8 */ int unk6F8;      // set to 0, never read
    /* 0x6FC */ bool m_isFireHeld;
    /* 0x700 */ GL_ComputerPlayer* m_computer;  // NULL when a pad steers it
    /* 0x704 */ SoundInstance* m_rideSound;
    /* 0x708 */ SoundInstance* m_chargeSound;
    /* 0x70C */ float m_ramSoundDelay;
    /* 0x710 */ float m_time;
    /* 0x714 */ float m_lastGooHitTime;
    /* 0x718 */ Signal m_doneSignal;  // for GL_ReturnToStartPos
    // Named after the script's properties (real names there)
    /* 0x728 */ float m_fireTimeAutoRelease;  // fires by itself after this; below 0 never
    /* 0x72C */ float m_fireWindupPitchMin;
    /* 0x730 */ float m_fireWindupPitchMax;
    /* 0x734 */ float m_fireTimeMax;  // the charge time for full strength
    /* 0x738 */ float m_soundRideMinSpeed;
    /* 0x73C */ float m_soundRideMaxSpeed;
    /* 0x740 */ float m_soundRideMinVolume;
    /* 0x744 */ float m_soundRideMaxVolume;
    /* 0x748 */ float m_soundRideMinPitch;
    /* 0x74C */ float m_soundRideMaxPitch;
    /* 0x750 */ float m_soundRamMinImpactSpeed;
    /* 0x754 */ float m_soundRamMaxImpactSpeed;
    /* 0x758 */ float m_soundRamMinVolume;
    /* 0x75C */ float m_soundRamMaxVolume;
    /* 0x760 */ float m_gooStrengthMin;
    /* 0x764 */ float m_gooStrengthMax;
    /* 0x768 */ float m_gooLengthMin;
    /* 0x76C */ float m_gooLengthMax;
    /* 0x770 */ const char* m_gooChargeSoundName;
    /* 0x774 */ bool m_hasReadProperties;  // the script's; never read
};

// The height of the arena's floor, found below its centre (FLT_MAX until it's found)
extern float g_glFloorHeight;

IThink_GL_Player* CreateIThink_GL_Player(GameObject* a_object, GLPlayerData* a_data);
void BindGLPlayerLib(gmMachine* a_machine);

#endif
