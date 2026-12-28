#ifndef GAME_ITHINK_LSPLAYER_H
#define GAME_ITHINK_LSPLAYER_H

// Loot Scootin': The player's think part (IThink_LSPlayer.cpp): walking with a stack of gold ingots
// on the head, loading them, losing them and putting them in the chest.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

#include "game/players/IThinkPlayer.h"
#include "engine/objects/parts/IMoveBiPed.h"

class LSManager;
class LSBot;
class IThink_LS_Manager;

// What the player is doing
enum LSPlayerState {
    LS_PLAYER_PLAYING,
    LS_PLAYER_SCRIPTED,
    LS_PLAYER_LOADING,
    LS_PLAYER_UNLOADING,  // into the chest
    LS_PLAYER_FALLING,    // knocked over, or the stack tipped too far
};

// The think part's own tuning from the object data
struct LSPlayerParams {
    /* 0x00 */ float m_loadAnimSpeed;
    /* 0x04 */ float m_selfLeanSpeedMax;      // the stack leaning by itself, degrees a second
    /* 0x08 */ float m_selfLeanAcceleration;
    /* 0x0C */ float m_botStartDelayMin;      // seconds a computer player waits at the start
    /* 0x10 */ float m_botStartDelayMax;
    /* 0x14 */ float m_ingotTurnScale;        // how much the ingots tilt with the lean
    /* 0x18 */ float m_stackForce;            // the pull on the stack
    /* 0x1C */ int m_maxIngots;
    /* 0x20 */ float m_leanPushScale;         // the lean pushing the player sideways
    /* 0x24 */ float m_ingotSpacing;
    /* 0x28 */ float m_weightForceScale;      // pull added by the weight and the skill
    /* 0x2C */ float unk2C;  // only copied with m_params
    /* 0x30 */ float unk30;  // only copied with m_params
    /* 0x34 */ float unk34;  // only copied with m_params
    /* 0x38 */ float unk38;  // only copied with m_params
    /* 0x3C */ float m_extraForceTime;
    /* 0x40 */ float m_stackForceMax;
    /* 0x44 */ const char* m_ingotTemplate;
    /* 0x48 */ const char* m_leftHandBone;
    /* 0x4C */ const char* m_rightHandBone;
    /* 0x50 */ const char* m_leftArmBone;     // where the arm starts
    /* 0x54 */ const char* m_rightArmBone;
    /* 0x58 */ const char* m_managerName;     // the manager object
};

struct LSPlayerData : public IThinkPlayerData {
    /* 0xC4 */ LSPlayerParams m_params;
};

// The stack of ingots on the player's head
struct LSIngotStack {
    LSIngotStack() {
        m_count = 0;
        m_angle = 0.0f;
        m_pushX = 0.0f;
        m_pull = Vector3(0.0f, -1.0f, 0.0f);
        m_angleSteps = 0;
    }

    /* 0x00 */ int m_angleSteps;  // the lean the script was last told, in steps
    /* 0x04 */ int m_count;
    /* 0x08 */ float m_angle;     // the lean, in radians
    /* 0x0C */ float m_pushX;     // the player's x speed, which drags the stack the other way
    /* 0x10 */ Vector3 m_pull;    // the ship's down direction
    /* 0x1C */ Array<GameObjectHandle> m_ingots;
};

class IThink_LSPlayer : public IThinkPlayer {
public:
    enum {
        ANIM_IDLE,
        ANIM_CARRY_IDLE,
        ANIM_LOADING_IDLE,
        ANIM_WALK,
        ANIM_SLOW_CARRY_WALK,
        ANIM_FAST_CARRY_WALK,
        ANIM_RUN,
        ANIM_SLOW_CARRY_RUN,
        ANIM_FAST_CARRY_RUN,
        ANIM_LOAD_INGOT,
        ANIM_UNLOAD_INGOT,
        ANIM_SHAKE,  // while the Dutchman holds the player (never: nothing starts a grab)
        ANIM_FALL_LEFT,
        ANIM_FALL_RIGHT,
        ANIM_COUNT,
    };

    // The steps of loading one ingot
    enum {
        LOAD_WAITING,  // for the button
        LOAD_REACHING,
        LOAD_ADDING,
        LOAD_FINISHING,
    };

    IThink_LSPlayer();
    virtual ~IThink_LSPlayer();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();
    // 0x802695A0
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ANIM_COUNT;
        return m_anims;
    }
    // Names its animations
    virtual void NameAnimations();

    // Whether this one-shot animation is the one playing
    bool IsPlayingOneShot(const int& a_anim) const {
        return m_isPlayingOneShot && m_oneShotAnim == a_anim;
    }
    // Changes to one of the LSPlayerState values
    void SetState(int a_state) {
        if (m_state == a_state) {
            return;
        }
        IMoveBiPed* mover = GetMover();
        switch (m_state) {
        case LS_PLAYER_PLAYING:
            mover->StopPhysics();
            mover->SetFlags(0);
            break;
        case LS_PLAYER_SCRIPTED:
            mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
            mover->SetTopSpeed(0.0f);
            mover->SetFlags(0);
            break;
        case LS_PLAYER_FALLING:
            m_stunnedBy.m_value = 0;
            break;
        }
        switch (a_state) {
        case LS_PLAYER_SCRIPTED:
            mover->SetScriptFlags(MOVE_OPT_UNSCALED);
            mover->SetTopSpeed(m_anims[ANIM_RUN].m_anim != 0 ? m_anims[ANIM_RUN].m_anim->m_motionSpeed : 0.0f);
            mover->SetFlags(0);
            break;
        case LS_PLAYER_LOADING:
            m_extraForceStart = -100.0f;
            SetLoadStep(LOAD_REACHING);
            m_isLoadButtonDown = false;
            break;
        case LS_PLAYER_UNLOADING:
            PlayOneShot(ANIM_UNLOAD_INGOT);
            break;
        }
        m_state = a_state;
    }

    // Reads when the animations let the ingots go
    void ReadEventTimes();
    // Forgets the contacts that weren't seen again
    void DropOldContacts();
    void SetHolder(GameObject* a_holder);
    void UpdatePlaying(float a_dt);
    // Walks by the pad, or lets the computer player do it
    void UpdateControls(float a_dt);
    void HandleLoadButton(bool a_isPressed);
    // Switches the slow turning walk on and off
    void UpdateCarryTurn(float a_dt, bool a_isCarrying);
    // Changes the collision box, and moves out of walls
    void SetCarryCollision(bool a_isCarrying);
    void RestoreCollision();
    void UpdateScripted(float a_dt);
    void UpdateAnimation(float a_dt, IMoveBiPed* a_mover, IAnimate* a_model);
    void UpdateLean(float a_dt);
    // Puts the ingots up the stack
    void PlaceStack();
    // Throws the ingots about
    void ScatterStack();
    // Knocked over (falling to the side of a_fallDirection), or starts unloading
    void ReleaseStack(bool a_isFalling, const Vector3* a_fallDirection);
    void AddIngot();
    void UpdateLoading(float a_dt);
    void UpdateUnloading(float a_dt);
    void UpdateFalling(float a_dt);
    // Takes another ingot, or stops loading
    void UpdateLoadingInput(float a_dt);
    void SetLoadStep(int a_step);
    void PlayOneShot(int a_anim);
    void UpdateBot(float a_dt);
    void ApplyBotInput(float a_dt);
    bool IsInChestZone();
    Vector3 GetPosition();
    // The manager object (looked up by name once)
    LSManager* GetManagerObject();
    GameObject* GetSelf() const;
    IThink_LS_Manager* GetManager();
    // Its velocity, with the impulse
    Vector3 GetMoveVelocity();
    // Where to stand to unload
    Vector3 GetChestStandPoint();
    // How well a computer player plays (the difficulty curve)
    float GetSkill();
    bool IsLoading() const;
    // Loading, or anything else but playing
    bool IsBusy() const;
    // Knocks the player over from a_point, calling the script's a_event
    void KnockOver(const Vector3* a_point, const char* a_event);
    void OnDutchmanStun(const GameObject* a_dutchman);
    // Always false
    bool IsHeldBy(const GameObject& a_holder);
    // The Dutchman takes hold
    void OnGrabbed();
    // Starts (a_carrier) or stops (NULL) being carried
    void SetCarried(const GameObjectHandle* a_carrier, float a_time);
    // Between the hands, in the player's space
    Vector3 GetStackBase();
    float GetExtraForceTimeLeft() const;
    float GetLoadedTopSpeed();
    // How hard the stack is to hold, from its size and the walking speed
    float GetStackWeight();
    void UpdateAnimations(float a_dt);

    /* 0x39C */ int m_state;  // an LSPlayerState
    /* 0x3A0 */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x640 */ bool m_isAvoidingWalls;
    /* 0x644 */ float m_botDelay;
    /* 0x648 */ int m_loadStep;
    /* 0x64C */ bool m_isInLoadZone;
    /* 0x650 */ LSIngotStack m_stack;
    /* 0x67C */ int unk67C;            // never used
    /* 0x680 */ int m_oneShotAnim;
    /* 0x684 */ bool m_isPlayingOneShot;
    /* 0x685 */ char unk685[3];        // never used
    /* 0x688 */ bool m_isOneShotStarted;
    /* 0x68C */ float m_oneShotPhase;  // 0 to 1
    // Nothing adds to these two lists
    /* 0x690 */ Array<GameObjectHandle> m_contacts;
    /* 0x6A0 */ Array<GameObjectHandle> m_frameContacts;
    /* 0x6B0 */ Vector3 m_velocity;
    /* 0x6BC */ float unk6BC;          // set to -100, never read
    // A passing extra pull on the stack; nothing sets it
    /* 0x6C0 */ float m_extraForceStart;
    /* 0x6C4 */ float m_extraForce;
    /* 0x6C8 */ float m_time;
    /* 0x6CC */ bool m_isLoadButtonDown;
    /* 0x6D0 */ GameObjectHandle m_stunnedBy;  // the Dutchman who knocked the player over
    /* 0x6D4 */ GameObjectHandle m_holder;
    /* 0x6D8 */ bool m_isCarried;
    /* 0x6D9 */ bool m_isReleasePending;       // the script's OnReleased is still to be called
    /* 0x6DC */ int m_isCollisionPending;      // until the box is clear of everything
    /* 0x6E0 */ GameObjectHandle m_manager;    // the manager object
    /* 0x6E4 */ float m_savedTurnSpeed;
    /* 0x6E8 */ float m_savedHardBrakeSpeed;
    /* 0x6EC */ bool m_isCarryTurning;
    /* 0x6F0 */ LSBot* m_bot;  // NULL if a pad plays
    // When the animations call for the dust and let go of ingots (phases)
    /* 0x6F4 */ float m_shakeDustTime;
    /* 0x6F8 */ float m_shakeReleaseTime;
    /* 0x6FC */ float m_loadReleaseTime;
    /* 0x700 */ float m_unloadReleaseTime;
    /* 0x704 */ float m_fallLeftReleaseTime;
    /* 0x708 */ float m_fallRightReleaseTime;
    /* 0x70C */ float m_selfLeanSpeed;
    /* 0x710 */ unsigned int m_savedBlockMask;
    /* 0x714 */ bool m_areEventTimesRead;
    /* 0x715 */ bool m_hasNoHandBones;
    /* 0x718 */ LSPlayerParams m_params;
};

// Makes the think part for a_object from its data
IThink_LSPlayer* CreateIThink_LSPlayer(GameObject* a_object, LSPlayerData* a_data);

#endif
