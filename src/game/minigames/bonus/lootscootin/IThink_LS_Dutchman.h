#ifndef GAME_ITHINK_LS_DUTCHMAN_H
#define GAME_ITHINK_LS_DUTCHMAN_H

// Loot Scootin': The think part of the Flying Dutchman's arm (IThink_LS_Dutchman.cpp): it moves
// about over the deck and prods it. It also has a chase that grabs a player, which nothing starts.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

#include "engine/EngineTypes.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/animation/AnimControllerEntry.h"

class IThink_LSPlayer;
class Spline;
class gmMachine;

// What the Dutchman is doing
enum LSDutchmanState {
    LS_DUTCHMAN_HIDDEN,
    LS_DUTCHMAN_APPEARING,
    LS_DUTCHMAN_CHASING,   // never reached
    LS_DUTCHMAN_LIFTING,   // never reached
    LS_DUTCHMAN_PATROLLING,
    LS_DUTCHMAN_MOVING_TO_PROD,
    LS_DUTCHMAN_PRODDING,
    LS_DUTCHMAN_LEAVING,
};

// The think part's tuning from the object data
struct LSDutchmanParams {
    /* 0x00 */ float m_patrolSpeed;
    /* 0x04 */ float m_chaseSpeed;    // also the speed to a prod point, and the grabbing range
    /* 0x08 */ float m_waitTimeMin;   // how long it patrols or chases
    /* 0x0C */ float m_waitTimeMax;
    /* 0x10 */ float m_grabSpeed;
    /* 0x14 */ float m_leaveSpeed;
    /* 0x18 */ float m_leadTime;      // how far ahead of the player it aims, in seconds
    /* 0x1C */ float m_prodRadius;    // players this near a prod are knocked down
    /* 0x20 */ const char* m_prodPointPrefix;
    /* 0x24 */ const char* m_animSetName;
    /* 0x28 */ const char* m_managerName;
    /* 0x2C */ const char* m_pathName;    // the patrol path
};

struct LSDutchmanData : public ScriptedObjectData {
    /* 0x78 */ LSDutchmanParams m_params;
};

class IThink_LS_Dutchman : public IThink {
public:
    enum {
        ANIM_IDLE,
        ANIM_GRAB_SPONGEBOB,  // the grabs follow the characters' order
        ANIM_GRAB_SQUIDWARD,
        ANIM_GRAB_SANDY,
        ANIM_GRAB_PLANKTON,
        ANIM_GRAB_PATRICK,
        ANIM_GRAB_KRABS,
        ANIM_PROD_DECK,
        ANIM_COUNT,
    };

    IThink_LS_Dutchman();
    virtual ~IThink_LS_Dutchman();
    virtual void Release();
    virtual bool Activate();
    virtual void Deactivate();
    virtual void Update(float a_dt);

    GameObject* GetDutchman() const { return IComponent::m_owner; }

    GameObject* GetTargetObject();
    // How long it goes on rising or sinking after it comes on or off the screen
    void PickTurnDelay();
    // NULL if none
    IThink_LSPlayer* GetTargetPlayer();
    // Appears, patrols and prods the deck four times
    void StartAttack();
    bool IsOnScreen();
    static void SetUpAnimations(void* a_data);
    static void OnAnimationEvent(void* a_data, AnimControllerEntry* a_anim, const char* a_event);
    void LoadAnimations();
    Vector3 GetVelocity();
    void AbandonTarget();
    void LetGo();
    void ProdDeck();
    // a_isForced: enter the state even if it's the current one
    void SetState(int a_state, bool a_isForced);
    void MoveTarget(const Vector3* a_delta);
    void UpdateAppearing(float a_dt);
    // Where the target's hands are from the grip
    Vector3 GetHandsOffset();
    void UpdateChasing(float a_dt);
    void TakeHold(const GameObjectHandle& a_target);
    // True once it faces the way the target does
    bool TurnToTarget(float a_dt);
    // True once it's at the target's hands
    bool CloseOnTarget(float a_dt, float a_speed);
    void Move(const Vector3& a_delta);
    void EnterLifting();
    void UpdateLifting(float a_dt);
    void EnterPatrolling();
    void UpdatePatrolling(float a_dt);
    void PickProdPoint();
    void UpdateMovingToProd(float a_dt);
    void UpdateProdding(float a_dt);
    void EnterLeaving();
    void UpdateLeaving(float a_dt);
    void HideWhenGone();
    void UpdateAnimations(float a_dt);
    GameObject* GetManagerObject();
    Spline* GetPath();

    /* 0x028 */ GameObjectHandle m_target;  // the player it's after
    /* 0x02C */ int m_state;                // an LSDutchmanState
    /* 0x030 */ int unk30;                  // never used
    /* 0x034 */ float m_closestGap;         // to the target's hands
    /* 0x038 */ float m_turnLeft;
    /* 0x03C */ Vector3 m_gripOffset;       // where the target hangs, in the Dutchman's space
    /* 0x048 */ float m_pathDistance;
    /* 0x04C */ Vector3 m_prodPoint;        // where it's going
    /* 0x058 */ unsigned int m_prodsLeft;
    /* 0x05C */ Vector3 m_heading;
    /* 0x068 */ Vector3 m_frameMove;        // how far it moved this step
    /* 0x074 */ Vector3 m_velocity;
    /* 0x080 */ float m_closingSpeed;
    /* 0x084 */ GameObjectHandle m_grabTarget;
    /* 0x088 */ float m_stateTime;
    /* 0x08C */ float m_onScreenTime;
    /* 0x090 */ float m_offScreenTime;
    /* 0x094 */ float m_turnDelay;
    /* 0x098 */ bool m_isRising;
    /* 0x099 */ bool m_isGrabPending;       // the player hasn't been told yet
    /* 0x09A */ bool m_isStopped;           // nothing sets it
    /* 0x09C */ GameObjectHandle m_gripObject;  // the child object that players hang from
    /* 0x0A0 */ float m_speedScale;         // faster for a more skilful player
    /* 0x0A4 */ bool m_isAnimStarted;
    /* 0x0A8 */ float m_waitTime;
    /* 0x0AC */ Vector3 m_startPosition;
    /* 0x0B8 */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x238 */ int m_grabAnim;
    /* 0x23C */ AnimController m_animController;
    /* 0x314 */ LSDutchmanParams m_params;
    /* 0x344 */ Array<GameObjectHandle> m_prodPoints;
    /* 0x354 */ GameObjectHandle m_manager;
    /* 0x358 */ GameObjectHandle m_path;
};

// Makes a_object's think part
IThink* CreateIThink_LS_Dutchman(GameObject* a_object, LSDutchmanData* a_data);
// Would add the Dutchman's script functions; there are none
void BindLSDutchmanLib(gmMachine* a_machine);
bool LS_CanGrab(const GameObjectHandle* a_player, IThink_LS_Dutchman* a_dutchman);
// The flat distance to the player, counting what's ahead of the Dutchman as nearer
float LS_GrabDistance(const GameObjectHandle* a_player, IThink_LS_Dutchman* a_dutchman);

#endif
