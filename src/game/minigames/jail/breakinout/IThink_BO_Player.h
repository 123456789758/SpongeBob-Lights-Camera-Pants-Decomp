#ifndef GAME_ITHINK_BO_PLAYER_H
#define GAME_ITHINK_BO_PLAYER_H

// Breakin' Out: the think part of a player (IThink_BO_Player.cpp). Its trolley is the scripts'
// "wheelie".
// The file name and the names are made up; the script functions' names after the gmf prefix are
// real. Unknown things keep their address names.

#include "engine/files/ResourceSystem.h"
#include "game/players/IThinkPlayer.h"
#include "game/minigames/jail/breakinout/IThink_BO_Manager.h"
#include "game/util/RenderMatrix.h"
#include "game/minigames/jail/breakinout/BO_ComputerPlayer.h"

class IThink_BO_Watchlight;
class IMoveBiPed;
class SoundInstance;
class BOManager;

// The game actions it reads
enum {
    BO_ACTION_PRIMARY = 0x68,     // A: collects or releases an inmate
    BO_ACTION_WIND_UP = 0x69,     // B: held to wind up a dash
    BO_ACTION_WIND_UP_ALT = 0x6A  // X
};

// A place in the trolley: where the inmate in it sits, the spot it jumps out to, and the inmate
struct BO_TrolleySlot {
    BO_TrolleySlot(const Vector3& a_position, const Vector3& a_jumpPosition)
        : m_position(a_position), m_jumpPosition(a_jumpPosition) {}

    /* 0x00 */ Vector3 m_position;
    /* 0x0C */ Vector3 m_jumpPosition;
    /* 0x18 */ GameObjectHandle m_inmate;
};

// Whether its computer player last said it can walk, and a wait before it's steered again that's
// only ever 0
struct BO_ComputerSteering {
    /* 0x00 */ bool m_canWalk;
    /* 0x04 */ float m_delay;
};

// The data the think part is made from
struct IThink_BO_PlayerData : public IThinkPlayerData {
    /* 0x0C4 */ float m_dockDistance;  // how near a rope it can snap from
    /* 0x0C8 */ float m_dockSpeed;     // the fastest it snaps at
    /* 0x0CC */ float unkCC;  // only copied to unk57C
    /* 0x0D0 */ float m_windUpTime;
    /* 0x0D4 */ float m_dashSpeed;
    /* 0x0D8 */ float m_slotHeight;
    /* 0x0DC */ float m_slotRadius;
    /* 0x0E0 */ float m_jumpRadius;
    /* 0x0E4 */ float m_jumpHeight;
    /* 0x0E8 */ float m_walkSpeed;
    /* 0x0EC */ float m_runSpeed;
    /* 0x0F0 */ float m_catchTime;
    /* 0x0F4 */ float m_slotStretch;
    /* 0x0F8 */ float m_trolleyOffsetX;
    /* 0x0FC */ float m_trolleyOffsetY;
    /* 0x100 */ float m_trolleyOffsetZ;
    /* 0x104 */ const char* m_trolleyBoneName;
    /* 0x108 */ const char* m_managerName;
    /* 0x10C */ float m_runSoundMinSpeed;
    /* 0x110 */ float m_runSoundMaxSpeed;
    /* 0x114 */ float m_runSoundMinVolume;
    /* 0x118 */ float m_runSoundMaxVolume;
    /* 0x11C */ float m_runSoundMinPitch;
    /* 0x120 */ float m_runSoundMaxPitch;
};

// The player: it pushes a trolley about, collects inmates in it, gets them onto springpads, and
// bumps into the other players
class IThink_BO_Player : public IThinkPlayer {
public:
    // 5 isn't used
    enum {
        STATE_SCRIPTED,
        STATE_NORMAL,
        STATE_WIND_UP,    // winding up a dash
        STATE_CAPTURED,   // held by a police arm
        STATE_CONTAINED,  // in the containment pen
        STATE_COLLECTING = 6
    };
    enum {
        ANIM_IDLE,
        ANIM_WALK,
        ANIM_RUN,
        ANIM_TURN,
        ANIM_PULL_SHEET_LEFT,
        ANIM_PULL_SHEET_RIGHT,
        ANIM_WINDUP_DASH_LEADIN,
        ANIM_WINDUP_DASH_IDLE,
        ANIM_WINDUP_DASH_RUN,
        ANIM_WINDUP_DASH_BUMPED,
        ANIM_INMATE_RELEASE,
        ANIM_CAPTURE_INTRO,
        ANIM_CAPTURE_IDLE,
        ANIM_CONFINEMENT_LAND,
        ANIM_CONFINEMENT_IDLE,
        ANIM_COUNT
    };
    // Why the inmates get out; EVICT_OTHER is never used
    enum { EVICT_OTHER, EVICT_SPOTLIGHT, EVICT_CAUSE_COUNT };
    // OnPrimaryButtonPressedCannotCollectInmate's reasons (the script also knows 1, a light, which
    // the game never gives)
    enum { CANNOT_COLLECT_NO_INMATE = 2, CANNOT_COLLECT_FULL = 3 };
    // The jump down BOJumpToGround asks for
    enum { JUMP_DOWN_NONE, JUMP_DOWN_LANDING, JUMP_DOWN_LANDED };

    IThink_BO_Player();
    virtual ~IThink_BO_Player();
    virtual void Release();
    virtual bool Activate();
    virtual void Deactivate();
    virtual void Update(float a_dt);
    // 0x80242408
    // Its animations
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ANIM_COUNT;
        return m_anims;
    }
    virtual void NameAnimations();

    bool CanBeLitBy(IThink_BO_Watchlight* a_light);
    void SetCaptor(const GameObjectHandle* a_captor, float a_speed);
    Vector3 GetGrabPosition();
    Vector3 GetCurrentPosition();
    // Whether a watch light can send a police arm after it
    bool CanBeTargeted();
    Vector3 TakeContainmentPlace();
    void ReturnContainmentPlace();
    void SetInLight(IThink_BO_Watchlight* a_light, bool a_isAdd);
    bool IsInLightTooLong();
    Vector3 GetTrolleyOffset();
    Vector3 GetTrolleyPosition();
    bool HasInmatesJumpingIn();
    bool IsDocked();
    void SetWallCollision(bool a_on);
    float GetSkill();
    // Sets the walking and running animations' speeds (once, when they've loaded)
    void SetAnimationStrides();
    float GetTimeInLight();
    bool CanBeGrabbed();
    Matrix GetTrolleyBoneMatrix(bool a_isLocal);
    void EvictInmates(int a_cause);
    bool IsDashing();
    bool IsCapturedBy(const GameObjectHandle* a_captor);
    bool IsCaptured();
    void SetState(int a_state, bool a_isForced);
    void UpdateMovement(float a_dt);
    void SteerWithPad(float a_dt);
    void UpdateDocking(float a_dt);
    void DockAt(float a_dt, bool a_isForced, const Vector3* a_position, const BO_RopePlace* a_dock);
    void StopAgainstPush(float a_dt);
    void UpdateScripted(float a_dt);
    void UpdateCaptured(float a_dt);
    void UpdateWallCollision(float a_dt);
    void PreUpdate(float a_dt);
    void PostUpdate(float a_dt);
    void TakeInArrivedInmates();
    void OnPrimaryButton();
    void UpdateWindUp(float a_dt, bool a_isHeld);
    void SetDashing(bool a_isDashing);
    float GetWindUpAmount();
    bool IsAutoDocking();
    void CallOnPrimaryButtonPressedCannotCollectInmate(const BO_RopePlace* a_dock, int a_reason);
    bool CollectInmate();
    bool IsSpringpadInReach(GameObject* a_springpad);
    unsigned int ReleaseInmates();
    void PushAway(float a_dt, const Vector3* a_direction);
    void HandleContacts(float a_dt);
    Vector3 GetVelocity();
    float GetMaxSpeed();
    void BumpPlayer(float a_dt, GameObject* a_player);
    void BumpInmates(float a_dt, GameObject* a_inmate);
    void TouchSpringpad(float a_dt, GameObject* a_springpad);
    void ShoveInmate(float a_dt, float a_speed, GameObject* a_inmate, const Vector3* a_position,
                     const Vector3* a_forward);
    void ExchangeKnock(float a_speed, const Vector3* a_direction, const Vector3* a_forward,
                       bool a_isDashing, IThink_BO_Player* a_other, bool a_isOtherDashing);
    void ReceiveKnock(const Vector3* a_velocity, bool a_isOtherDashing, const Vector3* a_push);
    float LimitKnock(float a_speed, float a_scale, float a_add);
    void TrackFrameMovement();
    void AddTrolleySlot(float a_angle, float a_jumpAngle);
    BOManager* GetManager();
    void MoveOutOfWall(float a_dt, const Vector3* a_from);
    void SteerWithComputer(float a_dt);
    void UpdateRunSound(float a_dt);
    // Sets the animations' weights
    void UpdateAnimations();
    void UpdateWalkAnimations();
    // Plays an animation through once
    void PlayOnce(int a_anim);

    /* 0x39C */ int m_state;  // STATE_*
    /* 0x3A0 */ int m_jumpDownStep;  // JUMP_DOWN_*
    /* 0x3A4 */ float m_stateTime;  // time in its state
    /* 0x3A8 */ float m_dockingTime;  // time it has been snapping to the rope
    /* 0x3AC */ bool unk3AC;  // set to false, never read
    /* 0x3B0 */ Vector3 m_push;  // another player's push on it
    /* 0x3BC */ Vector3 m_lastPush;  // the push it got the update before
    /* 0x3C8 */ Vector3 m_framePush;  // the push it got this update
    /* 0x3D4 */ Vector3 m_velocity;  // its velocity last update
    /* 0x3E0 */ Vector3 m_trolleyOffset;  // where the trolley is, from the player
    /* 0x3EC */ Array<GameObjectHandle> m_touched;  // whom it has bumped this update
    /* 0x3FC */ Array<GameObjectHandle> m_touchedSpringpads;  // the springpads it touches
    /* 0x40C */ GameObjectHandle m_captor;  // the police arm holding it
    /* 0x410 */ BO_RopePlace m_nearDock;  // the rope it is near
    /* 0x424 */ bool m_isNearDock;
    /* 0x425 */ char m_pad425[3];
    /* 0x428 */ bool m_isTargeted;  // a police arm is after it
    /* 0x42C */ Array<GameObjectHandle> m_lights;  // the watch lights on it
    /* 0x43C */ bool m_isDashing;
    /* 0x440 */ float m_dashTime;
    /* 0x444 */ Array<BO_TrolleySlot> m_freeSlots;  // the empty places in the trolley
    /* 0x454 */ Array<BO_TrolleySlot> m_inmates;  // the places with an inmate
    /* 0x464 */ Array<BO_TrolleySlot> m_jumpingInmates;  // the places an inmate is jumping to
    /* 0x474 */ BO_RopePlace m_dock;  // the rope it has snapped to
    /* 0x488 */ bool m_isDocked;
    /* 0x489 */ char m_pad489[3];
    /* 0x48C */ bool m_dockExpires;  // unsnap unless DockAt clears this again
    /* 0x490 */ float m_knock;  // how hard it was knocked; not steered while above 0
    /* 0x494 */ float m_knockBudget;  // what LimitKnock may still add (up to 10)
    /* 0x498 */ float m_buttonCooldown;
    /* 0x49C */ float m_collideCooldown;  // before OnWindupDashCollide is called again
    /* 0x4A0 */ Vector3 m_steering;  // where it is steered to, at what speed
    /* 0x4B0 */ RenderMatrix m_lastFrame;  // its frame last update
    /* 0x4F0 */ RenderMatrix m_frameMovement;  // takes the last frame to the frame now
    /* 0x530 */ unsigned int m_group;  // its collision object's masks
    /* 0x534 */ unsigned int m_blockMask;
    /* 0x538 */ BO_IndexedPlace m_containmentPlace;  // its place in the pen
    /* 0x548 */ bool m_hasContainmentPlace;
    /* 0x549 */ char m_pad549[3];
    /* 0x54C */ bool m_isLeavingContainment;  // out of the pen, its place not given back yet
    /* 0x54D */ bool m_isRestoringCollision;  // waiting to be clear of the walls
    /* 0x54E */ bool m_isSolid;  // it collides with the walls
    /* 0x550 */ int m_onceAnim;  // ANIM_*, the animation playing through
    /* 0x554 */ bool m_isPlayingOnce;
    /* 0x555 */ char m_pad555[3];
    /* 0x558 */ bool m_isOnceStarted;
    /* 0x559 */ char m_pad559[3];
    /* 0x55C */ String m_runSoundName;
    /* 0x560 */ float m_time;  // time since it was made
    /* 0x564 */ float m_litSince;  // m_time when a watch light came on it
    /* 0x568 */ float m_autoDockTime;  // left to snap after the button was pressed near a rope
    /* 0x56C */ float m_autoDockDistance;  // the nearest it has got to the rope meanwhile
    /* 0x570 */ GameObjectHandle m_manager;
    /* 0x574 */ float m_dockDistance;  // how near a rope it can snap from
    /* 0x578 */ float m_dockSpeed;  // the fastest it snaps at
    /* 0x57C */ float unk57C;  // loaded from the level, never read
    /* 0x580 */ float m_windUpTime;  // the time a full wind up takes
    /* 0x584 */ float m_dashSpeed;
    /* 0x588 */ float m_slotHeight;  // the places' height in the trolley
    /* 0x58C */ float m_slotRadius;  // and their distance from its middle
    /* 0x590 */ float m_jumpRadius;  // how far out an inmate jumps from its place
    /* 0x594 */ float m_jumpHeight;  // and how high
    /* 0x598 */ float m_walkSpeed;
    /* 0x59C */ float m_runSpeed;
    /* 0x5A0 */ float m_catchTime;  // how long in a light before the inmates run
    /* 0x5A4 */ float m_slotStretch;  // stretches the ring of places sideways
    /* 0x5A8 */ float m_trolleyOffsetX;  // the trolley's offset from its bone
    /* 0x5AC */ float m_trolleyOffsetY;
    /* 0x5B0 */ float m_trolleyOffsetZ;
    /* 0x5B4 */ const char* m_trolleyBoneName;
    /* 0x5B8 */ const char* m_managerName;
    /* 0x5BC */ float m_runSoundMinSpeed;  // the running sound's volume and pitch follow the speed
    /* 0x5C0 */ float m_runSoundMaxSpeed;
    /* 0x5C4 */ float m_runSoundMinVolume;
    /* 0x5C8 */ float m_runSoundMaxVolume;
    /* 0x5CC */ float m_runSoundMinPitch;
    /* 0x5D0 */ float m_runSoundMaxPitch;
    /* 0x5D4 */ int m_trolleyBone;  // -1 if not found
    /* 0x5D8 */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x8A8 */ BO_ComputerSteering m_computerSteering;
    /* 0x8B0 */ BO_ComputerPlayer* m_computer;  // NULL if a person plays it
    /* 0x8B4 */ SoundInstance* m_runSound;
    /* 0x8B8 */ Signal m_signal;  // the signals scripts wait on
    /* 0x8C8 */ bool m_areStridesSet;
#if FIX_BUGS
    Vector3 m_frameStep;  // how far it moved in the last frame
#endif
};

IThink_BO_Player* CreateIThink_BO_Player(GameObject* a_object, ObjectData* a_data);

// Named after their script functions (real); the gmf prefix is made up
int gmfBOSetScriptedState(gmThread* a_thread);
int gmfBOGetInmateCount(gmThread* a_thread);
int gmfBOPlayerReleaseFromContainment(gmThread* a_thread);
int gmfBOJumpToGround(gmThread* a_thread);
void BindBOPlayerLib(gmMachine* a_machine);

#endif
