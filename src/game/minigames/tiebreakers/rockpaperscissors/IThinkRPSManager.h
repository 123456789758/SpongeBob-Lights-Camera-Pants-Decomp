#ifndef GAME_ITHINKRPSMANAGER_H
#define GAME_ITHINKRPSMANAGER_H

#include "engine/EngineTypes.h"
#include "engine/util/SharedString.h"
#include "game/minigames/bonus/tetheredandweathered/FSM.h"
#include "game/minigames/tiebreakers/rockpaperscissors/RPSManager.h"

class gmThread;
class gmMachine;
class IThinkRPSPlayer;

// Rock, Paper, Scissors: The manager's think part (IThinkRPSManager.cpp).
// The file name is made up (the original's isn't known). IThinkRPSManager is a real name (its state
// table's name); the other names are made up. Unknown members keep their offset names.

// The most players a tie break has
enum { RPS_MAX_PLAYERS = 4 };

// JudgeRound's result
enum RPS_RoundResult {
    RPS_ROUND_NONE = -1,
    RPS_ROUND_LEFT_WINS,
    RPS_ROUND_RIGHT_WINS,
    RPS_ROUND_DRAW,
    RPS_ROUND_BOTH_LATE
};

// One stage: the two players in it and its winner
struct RPSStage {
    // Inline in the manager's set up
    RPSStage(int a_leftPlayer, int a_rightPlayer)
        : m_leftPlayer(a_leftPlayer), m_rightPlayer(a_rightPlayer), m_winner(-1) {}
    void SetWinner(int a_winner) { m_winner = a_winner; }

    /* 0x00 */ int m_leftPlayer;
    /* 0x04 */ int m_rightPlayer;
    /* 0x08 */ int m_winner;
};

// Runs the states of the game
class IThinkRPSManager : public IThink, public FSM {  // real (string)
public:
    IThinkRPSManager();
    virtual ~IThinkRPSManager();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    using FSM::SetState;
    virtual void Deactivate();

    RPSManager* GetManagerObject() const {
        return static_cast<RPSManager*>(IComponent::m_owner);
    }

    // Calls a function of its object's script, with the objects given or a number
    void CallScript(const String& a_function, GameObject* a_first, GameObject* a_second);
    void CallScriptInt(const String& a_function, int a_value);
    // A player's think part (NULL if its object has been freed)
    IThinkRPSPlayer* GetPlayer(int a_index);
    // Who won the round (RPS_RoundResult)
    int JudgeRound();
    // The index of the player playing against a_object
    int GetOpponent(GameObject* a_object);
    // Sets up the players, the stages and the number of rounds
    void SetUpGame();
    // Counts the round, and goes on to the next round or stage or ends the game
    void EndRound();
    // Lets a person skip a stage between two computer players
    void CheckStageSkip();
    void SkipStage();

    // The states
    void EnterSplashScreen();
    void StepSplashScreen(float a_dt);
    void EnterIdle();
    void StepIdle(float a_dt);
    void EnterCountDown();
    void StepCountDown(float a_dt);
    void EnterBlowingBubbles();
    void StepBlowingBubbles(float a_dt);
    void EnterRoundEndButtonWaiting();
    void StepRoundEndButtonWaiting(float a_dt);

    /* 0x44 */ bool m_isStarted;                  // every player is there and the game is set up
    /* 0x48 */ Array<GameObjectHandle> m_players;  // their objects
    /* 0x58 */ int m_leftPlayer;                  // the two playing (indices into m_players)
    /* 0x5C */ int m_rightPlayer;
    /* 0x60 */ int m_stageCount;
    /* 0x64 */ int m_roundCount;                  // a stage is the best of this many rounds
    /* 0x68 */ int m_currentStage;                // from 0
    /* 0x6C */ int m_currentRound;                // from 0: the rounds of the stage someone has won
    /* 0x70 */ Array<RPSStage> m_stages;
    /* 0x80 */ float m_countDownTime;
    /* 0x84 */ bool m_isBeatCalled[3];            // the countdown's beats the script has been told
    /* 0x88 */ int m_roundResult;                 // RPS_RoundResult
    /* 0x8C */ float m_waitTime;                  // how long the round's end has been showing
    /* 0x90 */ bool m_canSkipStage;
    /* 0x91 */ bool m_isStageSkipped;
};

// Makes a manager's think part for a_object
IThinkRPSManager* CreateIThinkRPSManager(GameObject* a_object, ObjectData* a_data);
// Registers the manager's script functions
void BindRPSManagerLib(gmMachine* a_machine);
// Named after their script functions (real); the gmf prefix is made up
int gmfRPS_Manager_StartIdle(gmThread* a_thread);
int gmfRPS_Manager_StartCountDown(gmThread* a_thread);
int gmfRPS_Manager_StartRoundEndButtonWaiting(gmThread* a_thread);
int gmfRPS_Manager_GetCurrentStage(gmThread* a_thread);
int gmfRPS_Manager_GetCurrentRound(gmThread* a_thread);
int gmfRPS_Manager_GetStageCount(gmThread* a_thread);
int gmfRPS_Manager_GetRoundCount(gmThread* a_thread);
int gmfRPS_Manager_GetPlayerObject(gmThread* a_thread);
int gmfRPS_Manager_EnableAIStageSkipping(gmThread* a_thread);
int gmfRPS_Manager_HasContinueButtonBeenPressed(gmThread* a_thread);

#endif
