#ifndef GAME_ITHINK_JJ_PLAYER_H
#define GAME_ITHINK_JJ_PLAYER_H

// Jellyfish Jamboree: A player's think part (IThink_JJ_Player.cpp).
// The file name is made up (the original's isn't known). The script parts of the gmf names are real;
// the other names are made up.

#include "engine/objects/GameObject.h"
#include "engine/camera/Camera.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/Module.h"
#include "game/players/IThinkPlayer.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Jellyfish.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJPlayer.h"

class JJPlayer;
class gmMachine;
class gmThread;
class JJBot;

class IMoveBiPed;

// The values of IThink_JJ_Player::m_state
enum JJ_PlayerState {
    JJ_PLAYER_SCRIPTED,  // a script moves it
    JJ_PLAYER_PLAYING,
    JJ_PLAYER_ZAPPED,
    JJ_PLAYER_RETURNING  // nothing sets it
};

// The values of IThink_JJ_Player::m_netAction
enum JJ_NetAction {
    JJ_NET_NONE,
    JJ_NET_SLING_PULL,
    JJ_NET_SLING_SHOT,
    JJ_NET_SWIPE,
    JJ_NET_BLOCK  // nothing sets it
};

// The power-ups; nothing in the game gives one (no data calls JJ_ApplyPowerup)
enum JJ_Powerup {
    JJ_POWERUP_NONE,
    JJ_POWERUP_TELESCOPIC,
    JJ_POWERUP_BEATBOX,
    JJ_POWERUP_AUTO_TARGETER
};

// Indices into IThink_JJ_Player::m_anims
enum JJ_PlayerAnim {
    JJ_PLAYER_ANIM_IDLE,
    JJ_PLAYER_ANIM_WALK,
    JJ_PLAYER_ANIM_RUN,
    JJ_PLAYER_ANIM_TURN,
    JJ_PLAYER_ANIM_NET_SWIPE,
    JJ_PLAYER_ANIM_SLING_IDLE,
    JJ_PLAYER_ANIM_SLING_PULL,
    JJ_PLAYER_ANIM_SLING_SHOT,
    JJ_PLAYER_ANIM_WHIRLPOOL_FLUNG,
    JJ_PLAYER_ANIM_WHIRLPOOL_IDLE,
    JJ_PLAYER_ANIM_ZAPPED,
    JJ_PLAYER_ANIM_DANCE,
    JJ_PLAYER_ANIM_COUNT
};

// How many jellyfish a net holds
enum { JJ_NET_CAPACITY = 5 };

// What a computer player's character does besides what JJBot decides
struct IThink_JJ_PlayerBotState {
    /* 0x00 */ bool m_steersAroundWalls;
    /* 0x04 */ float m_startDelay;  // time until the computer player starts
};

// A player's think part: a character with a net on a pole that catches jellyfish and slings them
// into the extractor or at others, steered by a pad or by the computer
class IThink_JJ_Player : public IThinkPlayer {
public:
    IThink_JJ_Player();
    virtual ~IThink_JJ_Player();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual int SetProperty(const char* a_name, const char* a_value);
    virtual void Release();
    virtual void Deactivate();
    // 0x8018C390
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = JJ_PLAYER_ANIM_COUNT;
        return m_anims;
    }
    virtual void NameAnimations();

    // Reads its values from its script, and makes the computer player if no pad plays it
    void ReadProperties();
    // Finds the "freeze_here" event in the flung animation
    void FindFreezeEvent();
    // Changes m_state (a_force: even to the state it's in)
    void SetState(int a_state, bool a_force);
    void SteerFromPad(Camera* a_camera, Gamepad* a_pad, IMoveBiPed* a_mover);
    // Smooths the aim while the sling is pulled: averages the last few directions that agree
    void SmoothAim(Vector3* a_direction);
    // Reads the pad, or asks the computer player, and works the net
    void UpdateControls(float a_dt);
    bool HasJellyfish();
    // Lets every jellyfish out of the net
    void ReleaseAllJellyfish();
    // Lets the last jellyfish caught out, facing a_direction
    GameObject* ReleaseJellyfish(const Vector3* a_direction);
    // Stripped from the game
    void OnExtractorReturn();
    // Lets the last jellyfish in a_jellyfish out
    GameObject* ReleaseLastJellyfish(Array<GameObjectHandle>* a_jellyfish, const Vector3* a_direction);
    // Lets the whirlpool a_whirlpool catch it or go on having it (see OccupantTracker::Track)
    bool TrackWhirlpool(GameObject* a_whirlpool, bool a_isInside, float a_dt);
    // Whether it holds jellyfish; with a_extractor, whether it can put them in that one now
    bool CanUnload(IThink_JJ_Extractor* a_extractor);
    bool IsUsingNet();
    void StepNetAction(float a_dt);
    // Empty
    void StepSlingPull();
    // Nets the jellyfish the net passes, and tells the others how near it is
    void CatchJellyfish();
    // How far a swipe reaches; without a_isSwipe, how far m_netBlockExtrusionZAxis says
    float GetSwipeReach(bool a_isSwipe);
    JJPlayer* GetJJPlayer();
    GameObject* GetManagerObject();
    float GetNetRadiusSq();
    // The speed the a_index'th jellyfish leaves the sling at, for a full pull
    float GetLaunchSpeed(unsigned int a_index);
    // Slings the jellyfish out, once the sling has been pulled long enough
    void ReleaseSling();
    // Starts a swipe (0) or pulling the sling (1)
    void StartNetAction(int a_isSling);
    // How far the sling is pulled, from 0 to 1
    float GetSlingPull();
    // Ends the swipe, or lets go of the sling
    void EndNetAction();
    // Empty
    void StepScripted(float a_dt);
    // Lets the computer player steer and work the net
    void UpdateBot(float a_dt);
    // Whether it can't be steered
    unsigned char IsBusy();
    void UpdateAnimations(float a_dt, IMoveBiPed* a_mover, IAnimate* a_animate);
    // Plays the flung animation, held at its freeze event while stunned; true once it's over
    bool StepFlungAnim(float a_dt);
    bool IsSwiping();
    // Plays the net's animations; true while they need the whole body
    bool UpdateNetAnimations(float a_dt);
    // The difficulty curve at the set difficulty
    float GetSkill();
    // Lerp from a_min to a_max by skill
    float LerpBySkill(float a_min, float a_max) {
        return Lerp(a_min, a_max, GetSkill());
    }
    // How many more jellyfish the net has room for
    unsigned int GetNetRoom() const { return JJ_NET_CAPACITY - m_netJellyfish.m_size; }
    // Whether the pole is telescopic; a_isNewSwipe keeps the answer for the swipe
    bool IsTelescopic(bool a_isNewSwipe);
    void SetPowerup(int a_powerup, float a_time);
    Vector3 GetExtractorPosition();
    Vector3 GetNetPosition();
    GameObject* GetExtractorObject();

    // GetJJPlayer, inline
    JJPlayer* JJPlayerObject() {
        return GetJJPlayer();
    }

    /* 0x39C */ AnimControllerEntry m_anims[JJ_PLAYER_ANIM_COUNT];
    /* 0x5DC */ int m_state;  // JJ_PlayerState
    /* 0x5E0 */ Array<GameObjectHandle> m_netJellyfish;
    /* 0x5F0 */ int m_netAction;  // JJ_NetAction
    /* 0x5F4 */ float m_netActionTime;
    /* 0x5F8 */ bool m_isAnimStarted;
    /* 0x5F9 */ bool m_isReleasePending;  // the sling was let go of too soon
    /* 0x5FA */ bool m_isNetCatching;
    /* 0x5FB */ bool m_hasReached;  // the swipe has got to its furthest point
    /* 0x5FC */ bool m_isSwipeAtReach;  // ...this frame
    /* 0x5FD */ bool m_isTelescopicSwipe;
    /* 0x600 */ Vector3 m_lastNetPosition;
    /* 0x60C */ bool m_hasLastNetPosition;
    /* 0x610 */ OccupantTracker m_whirlpool;
    /* 0x630 */ int m_powerup;  // JJ_Powerup
    /* 0x634 */ float m_powerupTime;
    /* 0x638 */ Vector3 m_lastPosition;
    /* 0x644 */ bool m_hasLastPosition;
    /* 0x648 */ Vector3 m_lastMove;  // how far it moved last frame
    /* 0x654 */ float m_swipeDelay;  // time until it can swipe again
    // The stun after a whirlpool
    /* 0x658 */ float m_stunTime;
    /* 0x65C */ float m_stunDuration;
    /* 0x660 */ float m_freezePhase;  // of the flung animation
    /* 0x664 */ bool m_hasFreezePhase;
    /* 0x668 */ Vector3 m_aimHistory[5];
    /* 0x6A4 */ unsigned int m_aimIndex;
    // Values from its script
    /* 0x6A8 */ float m_whirlpoolStunTimeMin;
    /* 0x6AC */ float m_whirlpoolStunTimeMax;
    /* 0x6B0 */ float m_launchSpreadMultiplier;
    /* 0x6B4 */ float m_netRadiusCatch;
    /* 0x6B8 */ float m_maxExtendTime;
    /* 0x6BC */ float m_telescopicPoleMaxScanRange;
    /* 0x6C0 */ float m_telescopicPoleExtensionExtraLength;
    /* 0x6C4 */ float m_netBlockExtrusionZAxis;
    /* 0x6C8 */ float m_minNetSlingReleaseTime;
    /* 0x6CC */ float m_slingshotForceMultiplier;
    /* 0x6D0 */ float m_botSwipeRateDelayMin;
    /* 0x6D4 */ float m_botSwipeRateDelayMax;
    /* 0x6D8 */ float m_lowerBotSpeedMultiplier;
    /* 0x6DC */ float m_animExtensionBegin;
    /* 0x6E0 */ float m_animExtensionEnd;
    /* 0x6E4 */ float m_acceptableReturnRangeXMin;
    /* 0x6E8 */ float m_acceptableReturnRangeXMax;
    /* 0x6EC */ GameObjectHandle m_extractor;  // its extractor's object
    /* 0x6F0 */ IThink_JJ_PlayerBotState m_botState;
    /* 0x6F8 */ JJBot* m_bot;  // the computer player, if no pad plays it
    /* 0x6FC */ GameObjectHandle m_manager;
};

IThink_JJ_Player* CreateIThink_JJ_Player(GameObject* a_object, IThinkPlayerData* a_data);
void BindJJPlayerLib(gmMachine* a_machine);
// Named after their script functions (real); the gmf prefix is made up
int gmfJJ_SetScriptedState(gmThread* a_thread);
int gmfJJ_SetExtractorObject(gmThread* a_thread);
int gmfJJ_ApplyPowerup(gmThread* a_thread);
int gmfJJ_ZapPlayer(gmThread* a_thread);

#endif
