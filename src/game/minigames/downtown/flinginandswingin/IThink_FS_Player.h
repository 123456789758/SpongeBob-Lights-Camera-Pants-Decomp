#ifndef GAME_ITHINK_FS_PLAYER_H
#define GAME_ITHINK_FS_PLAYER_H

#include "engine/macros.h"
#include "game/players/IThinkPlayer.h"
#include "game/minigames/bonus/tetheredandweathered/FSM.h"
#include "game/minigames/downtown/flinginandswingin/FSClimbingHoldManager.h"
#include "game/minigames/downtown/flinginandswingin/FSPlayer.h"
#include "game/minigames/downtown/flinginandswingin/FSPlayerConnection.h"

// Flingin' & Swingin': A player's think part: it hangs from the climbing holds, joined to its
// partner, swings from one to the next, falls and respawns.
// The file name is made up (the original's isn't known). IThink_FS_Player (its state table's name)
// and the script part of the gmf name are real; the other names are made up; unknown things keep
// their address names.

class gmMachine;
class gmThread;
class IThink_FS_ClimbingHold;
class IThink_FS_PlayerConnection;
class SoundInstance;
struct Vector2f;

// A timer
struct FSPlayerTimer {
    FSPlayerTimer() {
        m_elapsed = 0.0f;
        unk4 = 0.0f;
        m_duration = 0.0f;
    }
    void Start(float a_duration) {
        m_elapsed = 0.0f;
        m_duration = a_duration;
    }
    bool IsDone() const {
        if (unk4 + m_elapsed >= m_duration) {
            return true;
        }
        return false;
    }

    /* 0x00 */ float m_elapsed;
    /* 0x04 */ float unk4;  // added to m_elapsed in IsDone, always 0
    /* 0x08 */ float m_duration;
};

// A hold a player is after
struct FSPlayerTarget {
    FSPlayerTarget() { m_hold.m_value = 0; }
    /* 0x00 */ GameObjectHandle m_hold;
};

class IThink_FS_Player : public IThinkPlayer, public FSM {  // real (string)
public:
    // m_anims
    enum {
        ANIM_HANG,
        ANIM_FALL,
        ANIM_SWING_LEFT,
        ANIM_SWING_RIGHT,
        ANIM_SWING_IDLE_LEFT,
        ANIM_SWING_IDLE_RIGHT,
        ANIM_GRAB,
        ANIM_MISS,
        ANIM_HOLD_HANG,
        ANIM_COUNT
    };
    // For GetHoldObject and GetHold
    enum {
        HOLD_PREVIOUS,
        HOLD_CURRENT,
        HOLD_NEXT
    };
    // m_grabState
    enum {
        GRAB_READY,
        GRAB_REACHING,
        GRAB_MISSED
    };
    // How a computer player pushes the stick (m_swingStyle)
    enum {
        SWING_PUMP,    // with the swing
        SWING_RANDOM,  // weakly, at random
        SWING_LEFT     // always left
    };
    // GetCurveValue's curves
    enum {
        CURVE_FLING,
        CURVE_SWING_SKILL,
        CURVE_GRAB_SKILL
    };
    // The game actions it reads
    enum {
        ACTION_GRAB = 0x20,            // A: held to hang on
        ACTION_DROP_PARTNER_B = 0x21,  // B: makes a computer partner let go
        ACTION_DROP_PARTNER_X = 0x22   // X
    };

    IThink_FS_Player();
    virtual ~IThink_FS_Player();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();
    // 0x80143C18
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ARRAY_SIZE(m_anims);
        return m_anims;
    }
    virtual void NameAnimations();
    // Also calls the script's On<state> function
    virtual void SetState(const String& a_name, bool a_keepIfCurrent, float a_delay);

    FSPlayer* GetFSPlayer() const {
        return static_cast<FSPlayer*>(IComponent::m_owner);
    }
    // The think part of a handle's object (NULL if the object's gone)
    static IThink* GetThinkOf(const GameObjectHandle& a_handle) {
        GameObject* object = LookUpHandle(a_handle);
        if (object != 0) {
            return object->m_think;
        }
        return 0;
    }
    static bool IsObjectAlive(const GameObjectHandle& a_handle) {
        return a_handle.m_value && LookUpHandle(a_handle);
    }
    FSClimbingHoldManager* GetHoldManager() const {
        return static_cast<FSClimbingHoldManager*>(LookUpHandle(m_holdManager));
    }
    FSPlayerConnection* GetConnectionObject() const {
        return static_cast<FSPlayerConnection*>(LookUpHandle(m_connection));
    }
    IThink_FS_PlayerConnection* GetConnection() const;
    Vector3 GetPosition() const;
    Vector3 GetHandPosition() const;
    // The same, copying the whole frame matrix first
    Vector3 GetHandPositionFromMatrix() const;
    // Whether a computer player should stop to think before the next swing
    bool ShouldContemplate();
    // Whether the swing is at the angle to let go towards the target
    bool IsLinedUp();
    // m_grabState's steps for a player reaching for a hold, and for one that missed
    void StepReaching(GameObject* a_object);
    void StepMissed(GameObject* a_object);
    void TakeNextHold();
    void LetGo();
    void SetTarget(GameObjectHandle a_hold) { m_target.m_hold = a_hold; }
    // Like GetConnection, but not inline
    IThink_FS_PlayerConnection* GetConnectionThink();
    IThink_FS_Player* GetPartner();
    // a_which is HOLD_PREVIOUS, HOLD_CURRENT or HOLD_NEXT
    GameObject* GetHoldObject(int a_which);
    IThink_FS_ClimbingHold* GetHold(int a_which);
    bool IsHolding();
    bool HasGoal();
    bool IsOnSlingshotHold();
    void SetInputDisabled(bool a_disabled);

    // Calls a function of the object's script
    void CallScript(const String& a_name, GameObject* a_first, GameObject* a_second, bool a_isDelayed);
    void MoveTo(const Vector3& a_position);
    // Forgets its holds and targets (and the partner's targets)
    void Respawn();
    // The effects: creating them, and keeping them in place
    void CreateSwingEffects();
    void UpdateSwingEffects();
    void CreateSwish();
    void UpdateSwish();
    void CreateShadow();
    void UpdateShadow();
    // The hold to swing to next
    GameObjectHandle PickNextTarget();
    // A hold for a computer pair to work towards
    GameObjectHandle PickGoal();
    void CreateCursor();
    // Sends a computer partner to the hold the stick points at
    void AimPartner(const Vector2f& a_aim, float a_dt);
    // Whether a computer player should let go now to fling the pair towards its goal
    bool ShouldFling(float a_dt);

    // The states, named after the states' names
    void EnterFrozen();
    void StepFrozen(float a_dt);
    void EnterHangNoAction();
    void StepHangNoAction(float a_dt);
    void EnterAnchorRespawn();
    void StepAnchorRespawn(float a_dt);
    void EnterAnchorHoldWaiting();
    void StepAnchorHoldWaiting(float a_dt);
    void EnterAnchorHoldContemplatingNextTarget();
    void StepAnchorHoldContemplatingNextTarget(float a_dt);
    void EnterAnchorHold();
    void LeaveAnchorHold();
    void StepAnchorHold(float a_dt);
    void EnterSwinging();
    void LeaveSwinging();
    void StepSwinging(float a_dt);
    void EnterFreefall();
    void LeaveFreefall();
    void StepFreefall(float a_dt);
    void EnterSlingshot();
    void LeaveSlingshot();
    void StepSlingshot(float a_dt);

    /* 0x3B8 */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x568 */ String unk568;  // never used
    /* 0x56C */ int unk56C;     // set to 0, never read
    /* 0x570 */ GameObjectHandle m_holdManager;
    /* 0x574 */ GameObjectHandle m_connection;
    /* 0x578 */ GameObjectHandle m_previousHold;
    /* 0x57C */ GameObjectHandle m_currentHold;
    /* 0x580 */ GameObjectHandle m_nextHold;  // being grabbed
    // The effects
    /* 0x584 */ GameObjectHandle m_swoosh;       // while swinging
    /* 0x588 */ GameObjectHandle m_brakeEffect;  // while braking
    /* 0x58C */ GameObjectHandle m_swish;        // in the air
    /* 0x590 */ GameObjectHandle m_shadow;
    /* 0x594 */ FSPlayerTimer m_letGoTimer;  // before it can grab the hold it left
    /* 0x5A0 */ float m_holdTime;            // hanging in AnchorHold
    /* 0x5A4 */ float m_timeSinceGrab;
    /* 0x5A8 */ float m_timeSinceLetGo;
    /* 0x5AC */ int m_grabState;
    /* 0x5B0 */ bool m_hasGoal;
    /* 0x5B4 */ FSPlayerTarget m_target;          // the next hold to swing to
    /* 0x5B8 */ FSPlayerTarget m_goal;            // where a computer pair wants to get to
    /* 0x5BC */ GameObjectHandle m_partnerHold;   // a computer player lets go if the partner leaves it
    // Aiming a computer partner
    /* 0x5C0 */ bool m_hasSentPartner;
    /* 0x5C4 */ float m_aimTime;
    /* 0x5C8 */ GameObjectHandle m_aimedHold;
    /* 0x5CC */ GameObjectHandle m_cursor;  // marks the hold it's sent to
    // A computer player flinging the pair
    /* 0x5D0 */ float m_flingCheckTime;
    /* 0x5D4 */ bool m_isFlinging;  // swinging up to let go
    /* 0x5D8 */ Vector3 m_flingDirection;
    /* 0x5E4 */ float m_swingTime;
    /* 0x5E8 */ int m_swingStyle;
    /* 0x5EC */ FSPlayerTimer m_contemplateTimer;
    /* 0x5F8 */ bool m_isHoldingRespawn;
    /* 0x5FC */ FSPlayerTimer m_respawnTimer;
    /* 0x608 */ bool m_isClimbingUp;  // grabbing on after a respawn
    /* 0x609 */ bool m_isPumping;     // it has started a swing
    /* 0x60A */ bool m_isInputDisabled;
    /* 0x60C */ SoundInstance* m_fallSound;
    /* 0x610 */ bool m_hasPlayedSwingSound;
    /* 0x611 */ bool m_hasPlayedLeftSound;
    /* 0x612 */ bool m_isOnSlingshotHold;
};

IThink* CreateIThink_FS_Player(GameObject* a_object, IThinkPlayerData* a_data);

// Named after its script function (real); the gmf prefix is made up
int gmfFS_Player_DisableInput(gmThread* a_thread);
void BindFSPlayerLib(gmMachine* a_machine);

#endif
