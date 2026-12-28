#ifndef GAME_ITHINKHLCPLAYER_H
#define GAME_ITHINKHLCPLAYER_H

// Hook, Line & Cheddar: The fishing-line players' think part (IThinkHLCPlayer.cpp): a state machine
// for riding a line, swimming and being blown away, and the computer players' choices.
// The file name is made up (the original's isn't known). IThinkHLCPlayer (its state table's name)
// is real; the other names are made up. Unknown things keep their address names.

#include "engine/objects/GameObject.h"
#include "engine/physics/Transform.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/util/SharedString.h"
#include "game/players/IThinkPlayer.h"
#include "game/minigames/bonus/hooklineandcheddar/IThink_HLC_Manager.h"
#include "game/minigames/bonus/hooklineandcheddar/HLCPlayer.h"

class HLCLine;
class gmThread;
class IThink_HLC_PlayerPants;
class gmMachine;

// The player's animations
enum HLCPlayerAnim {
    HLC_ANIM_LINE_IDLE,
    HLC_ANIM_LINE_UP,
    HLC_ANIM_LINE_DOWN,
    HLC_ANIM_LINE_LOAD,
    HLC_ANIM_LINE_LOAD_IDLE,
    HLC_ANIM_LINE_HOOKED,
    HLC_ANIM_SWIM_TREAD_WATER,
    HLC_ANIM_BLOW_AWAY,
    HLC_ANIM_COUNT
};

// What a computer player is doing
enum HLCAIMode {
    HLC_AI_NONE = -1,
    HLC_AI_WANDER,
    HLC_AI_CHEESE,
    HLC_AI_ATTACK,  // holds the button, to hook another player
    HLC_AI_EVADE_MINES,
    HLC_AI_EVADE_HOOKING
};

class IThinkHLCPlayer : public IThinkPlayer, public FSM {  // real (string)
public:
    IThinkHLCPlayer();
    virtual ~IThinkHLCPlayer();
    virtual void Update(float dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();
    // 0x8028AE78
    virtual AnimControllerEntry* GetAnimations(int* a_count)  // the animations
    {
        *a_count = HLC_ANIM_COUNT;
        return m_anims;
    }
    virtual void NameAnimations();  // names them

    FSM& GetFSM() { return *this; }
    HLCPlayer* GetHLCPlayer() const
    {
        return static_cast<HLCPlayer*>(IComponent::m_owner);
    }
    // How far through an animation is
    float GetAnimPhase(int a_anim)
    {
        AnimInstance* animation = m_anims[a_anim].m_blend;
        return animation != 0 ? animation->GetPhase() : 0.0f;
    }

    // Shows one animation alone for this step
    void ShowAnim(int a_anim)
    {
        m_animController.BeginUpdate(GetHLCPlayer()->m_animate);
        m_anims[a_anim].m_weight = 1.0f;
        m_animController.EndUpdate();
    }
    // Picks a new point for the computer to go to, inside the play area
    void PickWanderTarget();

    // Calls a function of the object's script with up to two objects
    void CallScript(const String& a_name, GameObject* a_first, GameObject* a_second);

    // Objects and think parts behind the handles it keeps (NULL if gone)
    IThink_HLC_Manager* GetManager() const;
    HLCLine* GetLineObject() const;
    IThinkHLCLine* GetLine() const;
    IThinkHLCLine* GetHookingLine() const;
    GameObject* GetPantsObject() const;
    IThink_HLC_PlayerPants* GetPants() const;
    // Whether it's been off the screen for a few steps (call once a step)
    bool CheckOffScreen();
    Vector3 GetStick();
    bool IsButtonHeld() const;
    bool IsOnLine() const;
    // Whether a line can take it
    bool CanAttach();
    void AttachToLine(GameObject* a_line, bool a_attached, bool a_respawn);
    void DetachFromLine();  // drops it into the water
    bool IsHooked();
    void Hook(GameObject* a_line);
    bool CanLoad();
    void StartLoading();
    void ReleaseLine();  // lets the loaded line go and drops into the water
    bool IsLoadNearlyDone();
    float GetChargeTime();  // how long the button's been held past the delay
    bool IsBlownAway();
    void BlowAway(GameObject* a_source);
    void SetPosition(const Vector3& a_position);
    Vector3 GetPosition();
    Vector3 GetBonePosition(const String& a_bone);
    Vector2f GetCollisionSize() const;
    float GetRespawnScreenX() const;
    bool IsTreading() const;

    // The computer's choices
    void NoticeSeaMines(bool a_hasMines);
    void ConsiderEvadingHook(IThinkHLCPlayer* a_hooker);
    bool IsNearX(const Vector3& a_point);
    int GetAIMode() const;
    int ChooseAIMode();
    float GetReactionTime() const;
    void SetTargetLine(const GameObjectHandle& a_line);
    bool HasCheeseTarget();
    bool IsAtTargetLine();
    IThinkHLCLine* GetTargetLine() const;
    bool CanAttack(IThinkHLCPlayer* a_other);
    void SetTargetPlayer(const GameObjectHandle& a_player);
    bool HasValidTarget();
    bool IsReadyToStrike();
    Vector3 GetStrikePosition() const;  // under the target player
    IThinkHLCPlayer* GetTargetPlayer() const;
    bool CanReachLine(IThinkHLCLine* a_line);
    void SetSwimTarget(const GameObjectHandle& a_line);
    bool CanReachSwimTarget();
    IThinkHLCLine* GetSwimTargetLine() const;
    // Pushes the stick towards a point (wobbling if a_wave): returns the distance to it
    float SteerTowards(const Vector3& a_target, const Vector2f& a_limit, bool a_wave,
                       const Vector2f& a_amplitude);

    // The states
    void EnterLineAttaching();
    void StepLineAttaching(float dt);
    void EnterLineAttached();
    void StepLineAttached(float dt);
    void EnterLineLoading();
    void StepLineLoading(float dt);
    void EnterLineLoadingIdle();
    void StepLineLoadingIdle(float dt);
    void EnterLineLoaded();
    void StepLineLoaded(float dt);
    void EnterLineHookedPause();
    void StepLineHookedPause(float dt);
    void EnterLineHookedForceUp();
    void StepLineHookedForceUp(float dt);
    void EnterLineRespawn();
    void StepLineRespawn(float dt);
    void EnterTreadWater();
    void StepTreadWater(float dt);
    void EnterBlowAway();
    void StepBlowAway(float dt);
    void EnterAILineWanderingDumb();
    void StepAILineWanderingDumb(float dt);
    void EnterAILineWanderingPersuingCheese();
    void StepAILineWanderingPersuingCheese(float dt);
    void EnterAILineCheeseReaction();
    void StepAILineCheeseReaction(float dt);
    void EnterAILineCheeseMovement();
    void StepAILineCheeseMovement(float dt);
    void EnterAILineEvadeSeaMines();
    void StepAILineEvadeSeaMines(float dt);
    void EnterAILineEvadeHooking();
    void StepAILineEvadeHooking(float dt);

    /* 0x3B8 */ AnimControllerEntry m_anims[HLC_ANIM_COUNT];
    /* 0x538 */ GameObjectHandle m_manager;
    /* 0x53C */ int m_offScreenSteps;
    /* 0x540 */ float m_lineDepth;  // its line's distance from the camera,
    /* 0x544 */ float m_lineZ;      // and z
    /* 0x548 */ float m_respawnScreenX;  // where on the screen it comes back
    /* 0x54C */ Vector3 m_stick;
    /* 0x558 */ float m_loadDelay;  // the time until the line can be loaded
    /* 0x55C */ unsigned char m_isButtonHeld;
    /* 0x560 */ float m_heldTime;
    /* 0x564 */ float m_lastHeldTime;  // m_heldTime of the step before
    /* 0x568 */ GameObjectHandle m_attachedLine;
    /* 0x56C */ GameObjectHandle m_hookingLine;
    /* 0x570 */ int m_cheesePoints;
    /* 0x574 */ Vector3 m_velocity;
    /* 0x580 */ float m_treadTime;  // the time it still treads water
    /* 0x584 */ bool m_isTreadingWater;
    /* 0x588 */ float m_hookedTime;
    /* 0x58C */ bool m_isPaused;
    /* 0x590 */ GameObjectHandle m_pants;
    /* 0x594 */ bool m_seesSeaMines;
    /* 0x598 */ int m_aiMode;  // HLCAIMode
    /* 0x59C */ float m_aiModeTime;
    /* 0x5A0 */ float m_reactionTime;
    /* 0x5A4 */ GameObjectHandle m_targetLine;  // the cheese line it's after
    /* 0x5A8 */ GameObjectHandle m_targetPlayer;
    /* 0x5AC */ GameObjectHandle m_swimTarget;  // the line it swims to
    /* 0x5B0 */ float m_wobbleTime;
    /* 0x5B4 */ Vector3 m_aiTarget;
    /* 0x5C0 */ bool m_isDodging;     // a sea mine
    /* 0x5C4 */ float m_evadeDelay;   // until it may think of evading a hook again
    /* 0x5C8 */ GameObjectHandle m_hooker;  // the player it's evading
    /* 0x5CC */ bool m_isMovingAway;
};

inline void IThinkHLCPlayer::PickWanderTarget()
{
    // The play area's left, bottom, right and top
    Vector3 low, high;
    const Vector3& topLeft = HLC_GetPart<IThink_HLC_Manager>(m_manager)->GetTopLeft();
    low.x = topLeft.x;
    high.y = topLeft.y;
    const Vector3& bottomRight = HLC_GetPart<IThink_HLC_Manager>(m_manager)->GetBottomRight();
    low.y = bottomRight.y;
    high.x = bottomRight.x;
    m_aiTarget = Vector3(RandRange(low.x + 0.1f * (high.x - low.x), high.x - 0.1f * (high.x - low.x)),
                         RandRange(high.y - 0.2f * (high.y - low.y), low.y + 0.2f * (high.y - low.y)),
                         m_lineZ);
}

// Makes a player's think part
IThinkHLCPlayer* CreateIThinkHLCPlayer(GameObject* a_object, ObjectData* a_data);
void BindHLCPlayerLib(gmMachine* a_machine);

#endif
