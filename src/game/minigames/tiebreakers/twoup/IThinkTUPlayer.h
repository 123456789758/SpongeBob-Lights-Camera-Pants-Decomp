#ifndef GAME_ITHINKTUPLAYER_H
#define GAME_ITHINKTUPLAYER_H

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include "engine/animation/AnimControllerEntry.h"
#include "game/minigames/bonus/tetheredandweathered/FSM.h"
#include "game/players/IThinkPlayer.h"
#include "engine/macros.h"

// Two Up: The player's think part (IThinkTUPlayer.cpp): an animated character that presses its button
// each round and is given a combination.
// The file name is made up (the original's isn't known). IThinkTUPlayer is a real name (its state
// table's name); the other names are made up. Unknown members keep their offset names.

class gmMachine;
class gmThread;

// The game actions of the button to press and of the one that skips the game
enum { TU_ACTION_PRESS = 0x2B, TU_ACTION_SKIP = 0x2C };  // A and X

// IThinkTUPlayer::m_result
enum TU_Result { TU_RESULT_NONE = -1, TU_RESULT_WIN, TU_RESULT_LOSE };

enum TU_Anim {
    TU_ANIM_IDLE,
    TU_ANIM_HIT_BUTTONS,
    TU_ANIM_TURN_TO_MACHINE,  // never played
    TU_ANIM_TURN_TO_MACHINE_LOOP,  // never played
    TU_ANIM_WIN,
    TU_ANIM_LOSE,
    TU_ANIM_COUNT
};

// IThinkTUPlayer::m_pressState
enum TU_PressState { TU_PRESS_WAITING, TU_PRESS_HITTING };

// The think part of a player object
class IThinkTUPlayer : public IThinkPlayer, public FSM {  // real (string)
public:
    IThinkTUPlayer();
    virtual ~IThinkTUPlayer();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    using FSM::SetState;
    virtual void Deactivate();
    // 0x8026DA04
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ARRAY_SIZE(m_anims);
        return m_anims;
    }
    virtual void NameAnimations();

    // Calls a function of its object's script with a number
    void CallScript(const String& a_function, int a_value);
    void SetPlayerIndex(int a_playerIndex);
    // Whether its pad's button was just pressed
    bool IsButtonPressed();
    void SetSeatingIndex(int a_seatingIndex);
    void NewRound();
    // The states
    void EnterIdle();
    void StepIdle(float a_dt);
    void EnterRound();
    void StepRound(float a_dt);
    void EnterRoundEnd();
    void StepRoundEnd(float a_dt);

    // 0x8026D9A0
    // Takes a combination and tells the script
    void CallOnCombinationChosen(int a_combination) {
        m_combination = a_combination;
        m_pressState = TU_PRESS_HITTING;
        CallScript("OnCombinationChosen", m_combination);
    }

    // Records how the round went (TU_Result), counting a win
    void SetResult(int a_result) {
        m_result = a_result;
        if (m_result == TU_RESULT_WIN) {
            m_wins++;
        }
    }
    // Its combination (-1 if none yet)
    long GetCombination() const { return m_combination; }

    /* 0x3B8 */ AnimControllerEntry m_anims[TU_ANIM_COUNT];
    /* 0x4D8 */ GameObjectHandle m_managerObject;
    /* 0x4DC */ int m_playerIndex;    // the profile's player it is (never read)
    /* 0x4E0 */ long m_combination;   // -1 if none yet
    /* 0x4E4 */ int m_result;         // TU_Result
    /* 0x4E8 */ int m_wins;           // the rounds it has won
    /* 0x4EC */ int m_pressState;     // TU_PressState
    /* 0x4F0 */ bool m_isDone;        // has pressed its button
    /* 0x4F4 */ int m_seatingIndex;   // its chair, from 0 (the script's name)
    /* 0x4F8 */ float m_botPickTime;  // when a computer player presses, in seconds into the round
};

// Makes the player think part of an object from its data
IThinkTUPlayer* CreateIThinkTUPlayer(GameObject* a_object, IThinkPlayerData* a_data);
// Registers the player's script functions
void BindTUPlayerLib(gmMachine* a_machine);
// Named after their script functions (real); the gmf prefix is made up
int gmfTU_Player_GetWins(gmThread* a_thread);
int gmfTU_Player_GetSeatingIndex(gmThread* a_thread);

#endif
