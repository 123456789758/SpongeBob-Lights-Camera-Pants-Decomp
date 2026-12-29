#ifndef GAME_ITHINK_SR_PLAYER_H
#define GAME_ITHINK_SR_PLAYER_H

#include "game/players/IThinkPlayer.h"
#include "engine/objects/parts/IMove.h"
#include "engine/animation/AnimControllerEntry.h"

class gmMachine;
struct SR_Item;
class IThink_SR_Manager;

// Surf Resc-Goo: The player's think part (IThink_SR_Player.cpp): walking about on the pier, casting a
// fishing line, reeling items in and keeping score. The SR_ script function names are real
// (scripts); the other names and the file name are made up.

class IMoveBiPed;

// What the player's think part is made from
struct IThink_SR_PlayerData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_managerName;
    /* 0xC8 */ const char* m_rodBone;  // the bone the rod goes on
    /* 0xCC */ const char* m_rodName;
    /* 0xD0 */ const char* m_lineName;
    /* 0xD4 */ const char* m_hookName;
    /* 0xD8 */ float m_gravity;
    /* 0xDC */ float m_catchRadius;  // how close the hook has to get to an item
    /* 0xE0 */ float m_lineLength;   // from the rod to the hook
    /* 0xE4 */ float m_fullPowerTime;
    /* 0xE8 */ float m_castWidth;  // no one else may be casting this near in x
    /* 0xEC */ float m_reelSpeed;
    /* 0xF0 */ float m_reelHeight;  // how high the hook swings on its way in
};

class IThink_SR_Player : public IThinkPlayer {
public:
    // What it's doing (m_state)
    enum State {
        STATE_WALKING,
        STATE_SCRIPTED,
        STATE_CASTING,
        STATE_UNUSED,
        STATE_REELING,
        STATE_FAILED_CAST  // someone's in the way
    };
    // The step of a cast (m_step)
    enum CastStep { CAST_PULL_BACK, CAST_FULL_POWER, CAST_SWING, CAST_HOOK_FLIES };
    enum Animation {
        ANIM_IDLE,
        ANIM_RUN,
        ANIM_PULL_BACK,
        ANIM_FULL_POWER,
        ANIM_RELEASE,
        ANIM_WIND_ITEM,
        ANIM_WIND_START,
        ANIM_WIND_LOOP,
        ANIM_CAST_IDLE,
        ANIM_FAIL_CAST,
        ANIM_COUNT
    };

    // Inline; only used by the factory
    IThink_SR_Player()
        : m_targetItem(), m_hookItem(), m_manager(), m_hook(), m_rod() {
        m_score = 0;
        m_catch = 0;
        m_hookVelocity.x = m_hookVelocity.y = m_hookVelocity.z = 0.0f;
        m_walkTarget.x = m_walkTarget.y = m_walkTarget.z = 0.0f;
        m_targetItem.m_value = 0;
        m_hookItem.m_value = 0;
        m_hookTargetPos.x = m_hookTargetPos.y = m_hookTargetPos.z = 0.0f;
        m_hookStartPos.x = m_hookStartPos.y = m_hookStartPos.z = 0.0f;
        m_isScriptedPending = false;
        // the factory's ScriptedStateEnable reads m_state before anything sets it
#if AVOID_UB || FIX_BUGS
        m_state = STATE_WALKING;
#endif
    }
    virtual ~IThink_SR_Player();
    virtual void Release();
    virtual bool Activate();
    virtual void Update(float a_dt);
    // 0x8021876C
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ANIM_COUNT;
        return m_anims;
    }
    virtual void NameAnimations();
    virtual void OnAnimationEvent(AnimControllerEntry* a_entry, const char* a_event);

    // Changes what it's doing
    void ScriptedStateEnable(int a_state);
    // What it does in each state
    void UpdateScripted(float a_dt);
    void UpdateWalking(float a_dt);
    void UpdateBotWalking(float a_dt);
    void UpdateCasting(float a_dt);
    void UpdateFailedCast(float a_dt);
    void UpdateReeling(float a_dt);
    // Starts reeling the hook in
    void StartReeling();
    void AddToScore(int a_points, bool a_isBeachBall);
    // Swings the hook on the end of the line
    void SwingHook(float a_dt);
    // Whether it's walking or has failed to cast (so it isn't holding up those behind)
    bool IsFree() const { return m_state == STATE_WALKING || m_state == STATE_FAILED_CAST; }
    // Whether it may cast from here
    bool CanCast();
    // Steers the computer's walk round walls
    void SteerBot(float a_dt, IMoveBiPed* a_mover);
    // The manager's think part (NULL if it's gone)
    IThink_SR_Manager* GetManager();
    // Plays the walking animations
    void PlayMoveAnims(IMoveBiPed* a_mover, IAnimate* a_anim);

    /* 0x39C */ int m_state;
    /* 0x3A0 */ int m_step;  // of the cast, and of the reeling
    /* 0x3A4 */ bool m_isScriptedPending;  // go to the scripted state once the hook's in
    /* 0x3A8 */ Vector3 m_walkTarget;      // the computer's
    /* 0x3B4 */ GameObjectHandle m_targetItem;  // the item the computer's after
    /* 0x3B8 */ float m_targetTime;             // how long it's been after it
    /* 0x3BC */ bool m_isBotMiss;  // the computer mistimes this cast on purpose
    /* 0x3C0 */ float m_castTimer;
    /* 0x3C4 */ float m_fullPowerTime;
    /* 0x3C8 */ float m_swingTime;  // how long the swing takes
    /* 0x3CC */ float m_castPower;  // 0 to 1
    /* 0x3D0 */ GameObjectHandle m_hookItem;  // the item the hook's going for
    /* 0x3D4 */ Vector3 m_hookTargetPos;
    /* 0x3E0 */ Vector3 m_hookStartPos;
    /* 0x3EC */ Vector3 m_reelStart;
    /* 0x3F8 */ Vector3 m_reelEnd;
    /* 0x404 */ float m_reelTime;
    /* 0x408 */ float m_reelDuration;
    /* 0x40C */ float m_reelHeight;
    /* 0x410 */ float m_reelSpeed;
    /* 0x414 */ int m_score;
    /* 0x418 */ const char* m_managerName;
    /* 0x41C */ GameObjectHandle m_manager;
    /* 0x420 */ float m_lineLength;
    /* 0x424 */ const char* m_hookName;
    /* 0x428 */ GameObjectHandle m_hook;
    /* 0x42C */ const char* m_lineName;
    /* 0x430 */ const char* m_rodBone;
    /* 0x434 */ const char* m_rodName;
    /* 0x438 */ GameObjectHandle m_rod;
    /* 0x43C */ float m_castWidth;
    /* 0x440 */ Vector3 m_hookVelocity;
    /* 0x44C */ float m_gravity;
    /* 0x450 */ float m_catchRadius;
    /* 0x454 */ SR_Item* m_catch;    // the item on the hook
    /* 0x458 */ float m_hookHeight;  // above the water, while reeling
    /* 0x45C */ AnimControllerEntry m_anims[ANIM_COUNT];
};

// Makes the think part of a player's object
IThink_SR_Player* CreateIThink_SR_Player(GameObject* a_object, IThink_SR_PlayerData* a_data);

// Registers the player's script functions
void BindSRPlayerLib(gmMachine* a_machine);

#endif
