#ifndef GAME_ITHINKRPSPLAYER_H
#define GAME_ITHINKRPSPLAYER_H

#include "engine/EngineTypes.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/input/Gamepad.h"
#include "game/players/IThinkPlayer.h"
#include "game/minigames/bonus/tetheredandweathered/FSM.h"
#include "engine/macros.h"

// Rock, Paper, Scissors: The player's think part (IThinkRPSPlayer.cpp).
// The file name is made up (the original's isn't known). IThinkRPSPlayer is a real name (its state
// table's name); the other names are made up. Unknown members keep their offset names.

class gmMachine;
class gmThread;
class IThinkRPSManager;

// The game actions of its buttons
enum {
    RPS_ACTION_ROCK = 0x26,  // Y
    RPS_ACTION_PAPER,        // B
    RPS_ACTION_SCISSORS,     // A
    RPS_ACTION_CONTINUE,     // A
    RPS_ACTION_SKIP          // X
};

// IThinkRPSPlayer::m_hand, as the script reads it
enum RPS_Hand {
    RPS_HAND_NONE = -2,  // not struck yet
    RPS_HAND_LATE = -1,  // the time ran out ("Too slow!")
    RPS_HAND_ROCK,
    RPS_HAND_PAPER,
    RPS_HAND_SCISSORS,
    RPS_HAND_COUNT
};

enum RPS_Anim { RPS_ANIM_IDLE, RPS_ANIM_BLOW, RPS_ANIM_COUNT };

// A character that waits, strikes a hand during the countdown and blows it in a bubble
class IThinkRPSPlayer : public IThinkPlayer, public FSM {  // real (string)
public:
    IThinkRPSPlayer();
    virtual ~IThinkRPSPlayer();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    using FSM::SetState;
    virtual void Deactivate();
    // 0x8021F844
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ARRAY_SIZE(m_anims);
        return m_anims;
    }
    virtual void NameAnimations();

    // The manager's think part (NULL if its object has been freed)
    IThinkRPSManager* GetManager() const;
    // Plays one of its animations (RPS_Anim)
    void PlayAnim(int a_anim) {
        m_animController.BeginUpdate(GetPlayerObject()->m_animate);
        m_anims[a_anim].m_weight = 1.0f;
        m_animController.EndUpdate();
    }
    // Calls a function of its object's script, with the objects given
    void CallScript(const String& a_function, GameObject* a_first, GameObject* a_second);
    // Puts its object at a_position
    void PlaceAt(const float* a_position);
    void SetPlayerIndex(int a_playerIndex);
    // Gets ready for the next round; a_isNewStage also forgets the rounds won and hides the player
    void NewRound(bool a_isNewStage);
    // The rounds it has won this stage
    void AddRoundWon();
    int GetRoundsWon();
    // Whether its pad's continue button was just pressed
    bool IsContinuePressed();

    // The states
    void EnterIdle();
    void StepIdle(float a_dt);
    void EnterCountDown();
    void StepCountDown(float a_dt);
    void EnterBlowBubble();
    void StepBlowBubble(float a_dt);
    void EnterAfterBlownBubble();
    void StepAfterBlownBubble(float a_dt);

    /* 0x3B8 */ AnimControllerEntry m_anims[RPS_ANIM_COUNT];
    /* 0x418 */ GameObjectHandle m_managerObject;
    /* 0x41C */ int m_playerIndex;      // the profile's player it is (never read)
    /* 0x420 */ bool m_isLeftPlayer;    // never read
    /* 0x424 */ int m_hand;             // RPS_Hand
    /* 0x428 */ bool m_strikedEarly;    // the script's name; only set with FIX_BUGS
    /* 0x42C */ int m_roundsWon;
};

// Makes a player's think part for a_object from its data
IThinkRPSPlayer* CreateIThinkRPSPlayer(GameObject* a_object, ObjectData* a_data);
// Registers the player's script functions
void BindRPSPlayerLib(gmMachine* a_machine);
// Named after their script functions (real); the gmf prefix is made up
int gmfRPS_Player_GetRoundsWon(gmThread* a_thread);
int gmfRPS_Player_GetHand(gmThread* a_thread);
int gmfRPS_Player_GetStrikedEarly(gmThread* a_thread);

#endif
