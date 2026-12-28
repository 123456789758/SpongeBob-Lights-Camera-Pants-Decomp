#ifndef GAME_ITHINK_ST_PLAYER_H
#define GAME_ITHINK_ST_PLAYER_H

#include "game/players/IThinkPlayer.h"
#include "engine/objects/parts/IMove.h"
#include "engine/objects/parts/IMoveBiPed.h"

// Surface Tension: The players' think part (IThink_ST_Player.cpp): walking, winding up and
// dashing, swiping at bubbles, holes, knocks, trapping and zapping, computer players and the score.
// The file name is made up (the original's isn't known). The script parts of the gmf names are
// real; the other names are made up.

class gmMachine;
class gmThread;
class Camera;
class IThink_ST_BubbleManager;

// The game actions it reads
enum {
    ST_ACTION_WIND_UP = 0x16,      // X: held to wind up a dash
    ST_ACTION_WIND_UP_ALT = 0x18,  // B
    ST_ACTION_SWIPE = 0x19         // A: swipes, or struggles in a bubble
};

struct IThink_ST_PlayerData : public IThinkPlayerData {
    /* 0xC4 */ float m_knockStrength;
    /* 0xC8 */ float m_swipeAngle;
    /* 0xCC */ float m_swipeRange;
    /* 0xD0 */ float m_swipeHeight;
    /* 0xD4 */ float m_windUpTimeMax;
    /* 0xD8 */ float m_chargeAngle;
    /* 0xDC */ float m_dashSpeedScale;
    /* 0xE0 */ const char* m_dashCurveName;
    /* 0xE4 */ float m_breakoutWindUp;
    /* 0xE8 */ float m_dashTimeMax;
    /* 0xEC */ float m_knockStopSpeed;
    /* 0xF0 */ const char* m_managerName;
    /* 0xF4 */ float m_holeRadius;
    /* 0xF8 */ float m_holeStayTime;
    /* 0xFC */ float m_holeStayPerPlayer;
    /* 0x100 */ float m_recoverStartHeight;
    /* 0x104 */ float m_recoverLandHeight;
    /* 0x108 */ float m_recoverTime;
    /* 0x10C */ float m_recoverArcHeight;
    /* 0x110 */ float m_recoverDistance;
    /* 0x114 */ float m_recoverTrapTime;
    /* 0x118 */ float m_recoverStruggles;
    /* 0x11C */ float m_botStruggleRate;
    /* 0x120 */ float m_botHoleCheckPeriod;
    /* 0x124 */ float m_botHoleLookAhead;
    /* 0x128 */ float m_botAvoidDistance;
    /* 0x12C */ float m_botChargeReach;
};

class IThink_ST_Player : public IThinkPlayer {
public:
    enum {
        STATE_PLAY,
        STATE_SCRIPTED,  // the script walks it about
        STATE_HOLE_FALL,
        STATE_HOLE_RECOVER,
        STATE_KNOCKED,
        STATE_SWIPE,
        STATE_TRAPPED,
        STATE_ZAPPED,
        STATE_WIND_UP,
        STATE_DASH,
        STATE_DIRTY_STUN,  // nothing goes into this one
        STATE_BUBBLE_DROP  // falling out of a popped trap bubble
    };

    // What a computer player is after
    enum {
        BOT_BUBBLE = 1,
        BOT_CHARGE,  // another player, to dash into
        BOT_WAIT
    };

    enum {
        ANIM_IDLE,
        ANIM_WALK,
        ANIM_RUN,
        ANIM_SWIPE,
        ANIM_KNOCKED_MINE,  // leftover: there are no mines
        ANIM_HOLE_FALL,
        ANIM_BUBBLE_IDLE,
        ANIM_BUBBLE_DROP,
        ANIM_DIRTY_STUN,
        ANIM_BUBBLE_STRUGGLE,
        ANIM_WIND_UP_INTRO,
        ANIM_WIND_UP,
        ANIM_DASH,
        ANIM_KNOCKED_DASH,
        ANIM_ZAP_INTRO,
        ANIM_ZAP_LOOP,
        ANIM_ZAP_OUTRO,
        ANIM_COUNT
    };

    // The difficulty curves (knockmultiplier, hurttimemultiplier and so on in the game's data)
    enum {
        CURVE_KNOCK,
        CURVE_HURT_TIME,
        CURVE_BOT_SWIPE,
        CURVE_BOT_HOLE_AVOID,
        CURVE_BOT_AGGRESSION
    };

    IThink_ST_Player();
    virtual ~IThink_ST_Player();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    // 0x80138BA8
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ANIM_COUNT;
        return m_anims;
    }
    virtual void NameAnimations();
    // Plays a footstep sound
    virtual void OnAnimationEvent(AnimControllerEntry* a_anim, const char* a_event);

    // Goes to a state
    void ScriptedStateEnable(int a_state);
    void StepPlay(float a_dt);
    void StepScripted(float a_dt);
    void StepWindUp(float a_dt);
    void StepDash(float a_dt);
    void StepHoleFall(float a_dt);
    void StepHoleRecover(float a_dt);
    void StepKnocked(float a_dt);
    void StepSwipe(float a_dt);
    void StepTrapped(float a_dt);
    void StepBubbleDrop(float a_dt);
    void StepZapped(float a_dt);
    void StepDirtyStun(float a_dt);
    // A computer player's thinking
    void StepBot(float a_dt);
    void SteerBot(IMoveBiPed* a_mover, float a_dt);
    void HitByDirtyBubble(Vector3& a_from, float a_push);
    // Knocks away the players it dashes into
    void ChargePlayers();
    // Falls into a hole it's over
    void CheckHoles();
    // Takes effect at the next ApplyKnock
    void Knock(Vector3& a_direction, bool a_byMine);
    bool CanBeHit();
    void AddToScore(int a_points);
    void BlendMovementAnims(IMoveBiPed* a_mover, IAnimate* a_anim);
    void StartWindUp();
    void PopBubbles();
    void ApplyKnock();
    void Zap(float a_duration);
    // Trapped in a bubble, until it's struggled a_struggles times or a_duration passes
    void Trap(float a_struggles, float a_duration);
    void PopTrapBubble();
    bool IsTrapped();
    void Freeze(float a_duration);
    void SpeedUp(float a_speed, float a_duration);  // leftover: no script calls ST_SpeedUp
    // A difficulty curve's value for this player (negated for a computer player)
    float GetDifficultyModifier(int a_curve);
    // The dash's speed curve (1 if there isn't one)
    float GetDashCurveValue(float a_fraction);

    // How far through an animation it is, 0 to 1
    float GetAnimPhase(int a_anim) { return m_anims[a_anim].GetPhase(); }
    // The camera of its pad's view
    Camera* GetCamera() const;

    /* 0x39C */ int m_state;
    /* 0x3A0 */ int m_botGoal;
    /* 0x3A4 */ GameObjectHandle m_botTarget;
    /* 0x3A8 */ float m_botTime;
    /* 0x3AC */ float m_botAggression;
    /* 0x3B0 */ float m_botChargeReach;
    /* 0x3B4 */ bool m_isNearHole;
    /* 0x3B8 */ float m_botHoleCheckPeriod;
    /* 0x3BC */ float m_botHoleCheckTimer;
    /* 0x3C0 */ float m_botHoleLookAhead;
    /* 0x3C4 */ float m_botStruggleRate;
    /* 0x3C8 */ float m_botStruggleTime;
    /* 0x3CC */ float m_botAvoidDistance;
    /* 0x3D0 */ float m_botSwipeSkill;
    /* 0x3D4 */ float m_botWaitTime;
    /* 0x3D8 */ int m_isDashing;
    /* 0x3DC */ float m_windUpTimeMax;
    /* 0x3E0 */ float m_dashTimer;
    /* 0x3E4 */ float m_chargeAngle;
    /* 0x3E8 */ float m_dashSpeedScale;
    /* 0x3EC */ float m_dashScale;
    /* 0x3F0 */ Curve* m_dashCurve;
    /* 0x3F4 */ int m_windUpFrom;
    /* 0x3F8 */ float m_dashTimeMax;
    /* 0x3FC */ float m_dashDuration;
    /* 0x400 */ float m_knockStopSpeed;
    /* 0x404 */ bool m_isWindUpLooping;
    /* 0x408 */ int m_holeStep;
    /* 0x40C */ Vector3 m_holePosition;
    /* 0x418 */ Vector3 m_holeEdgePosition;
    /* 0x424 */ float m_holeTime;
    /* 0x428 */ GameObjectHandle m_hole;
    /* 0x42C */ float m_holeExtraTime;
    /* 0x430 */ int m_knockStep;
    /* 0x434 */ Vector3 m_knockImpulse;
    /* 0x440 */ bool m_isKnockedByMine;
    /* 0x444 */ int m_swipeStep;
    /* 0x448 */ int m_trapStep;
    /* 0x44C */ float m_trapTime;
    /* 0x450 */ float m_trapTimeMax;
    /* 0x454 */ float m_strugglesNeeded;
    /* 0x458 */ float m_struggles;
    /* 0x45C */ int m_dropStep;
    /* 0x460 */ int m_zapStep;
    /* 0x464 */ float m_zapTime;
    /* 0x468 */ float m_zapDuration;
    /* 0x46C */ bool m_hasTimedEffect;
    /* 0x46D */ bool m_isFrozen;
    /* 0x470 */ float m_effectTime;
    /* 0x474 */ float m_effectDuration;
    /* 0x478 */ float m_knockStrength;
    /* 0x47C */ float m_swipeAngle;
    /* 0x480 */ float m_swipeRange;
    /* 0x484 */ float m_swipeHeight;
    /* 0x488 */ float m_breakoutWindUp;
    /* 0x48C */ float m_holeRadius;
    /* 0x490 */ float m_holeStayTime;
    /* 0x494 */ float m_holeStayPerPlayer;
    /* 0x498 */ float m_recoverStartHeight;
    /* 0x49C */ float m_recoverLandHeight;
    /* 0x4A0 */ float m_recoverTime;
    /* 0x4A4 */ float m_recoverArcHeight;
    /* 0x4A8 */ float m_recoverDistance;
    /* 0x4AC */ float m_recoverTrapTime;
    /* 0x4B0 */ float m_recoverStruggles;
    /* 0x4B4 */ bool m_isKnockPending;
    /* 0x4B8 */ int m_score;
    /* 0x4BC */ const char* m_managerName;
    /* 0x4C0 */ GameObjectHandle m_manager;
    /* 0x4C4 */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x7F4 */ int m_footstep;
};

IThink_ST_Player* CreateIThink_ST_Player(GameObject* a_object, IThink_ST_PlayerData* a_data);

int gmfST_GetScore(gmThread* a_thread);
int gmfST_AddToScore(gmThread* a_thread);
int gmfST_ScriptedStateEnable(gmThread* a_thread);
int gmfST_SpeedUp(gmThread* a_thread);
int gmfST_Freeze(gmThread* a_thread);
int gmfST_SetInvulnerable(gmThread* a_thread);
int gmfST_StartHoleRecovery(gmThread* a_thread);

void BindSTPlayerLib(gmMachine* a_machine);

#endif
