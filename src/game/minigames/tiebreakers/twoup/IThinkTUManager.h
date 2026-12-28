#ifndef GAME_ITHINKTUMANAGER_H
#define GAME_ITHINKTUMANAGER_H

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include "game/minigames/bonus/tetheredandweathered/FSM.h"
#include "game/minigames/tiebreakers/twoup/TUManager.h"

// Two Up: The manager's think part (IThinkTUManager.cpp): a state machine that runs the rounds, in
// which three players are given a combination each (a "pattern" on screen) and a machine picks the
// winning one.
// The file name is made up (the original's isn't known). IThinkTUManager (its state table's name)
// and the script parts of the gmf names are real; the other names are made up. Unknown members keep
// their offset names.

class IThinkTUPlayer;
class gmMachine;
class gmThread;

enum {
    TU_PLAYER_COUNT = 3,
    TU_COMBINATION_COUNT = 3,  // one one, two two and one two
    TU_WINS_NEEDED = 3         // the rounds that win the game
};

// The think part of the manager object
class IThinkTUManager : public IThink, public FSM {  // real (string)
public:
    IThinkTUManager();
    virtual ~IThinkTUManager();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    using FSM::SetState;
    virtual void Deactivate();

    // Calls a function of its object's script, with up to three objects
    void CallScript(const String& a_function, GameObject* a_first, GameObject* a_second,
                    GameObject* a_third);
    // A player's think part (NULL if its object has been freed)
    IThinkTUPlayer* GetPlayer(int a_index);
    // Takes one of the combinations left, at random
    int PickCombination();
    // Seats the players who play and tells the script
    void SetUpPlayers();
    void StartNewRound();
    // Gives the round to whoever has the winning combination
    void SetWinningCombination(int a_combination);
    // Lets a person skip a game between computer players
    void CheckSkip();
    // Ends the game with the leader as the winner
    void SkipGame();
    // The states
    void EnterRound();
    void StepRound(float a_dt);
    void EnterRoundEnd();
    void StepRoundEnd(float a_dt);
    void EnterRoundEndButtonWaiting();
    void StepRoundEndButtonWaiting(float a_dt);

    TUManager* GetManagerObject() const {
        return static_cast<TUManager*>(IComponent::m_owner);
    }

    /* 0x44 */ bool m_isStarted;                  // the players are set up
    /* 0x48 */ Array<GameObjectHandle> m_players;  // the players' objects, by chair
    /* 0x58 */ float m_roundTime;                 // seconds since the round began
    /* 0x5C */ float m_waitTime;                  // seconds since the round's result
    /* 0x60 */ bool m_isPicked[TU_COMBINATION_COUNT];
    /* 0x64 */ int m_pickedCount;
    /* 0x68 */ bool m_canSkip;
};

// Makes the manager think part of an object (its data isn't used)
IThinkTUManager* CreateIThinkTUManager(GameObject* a_object, ObjectData* a_data);
// Registers the manager's script functions
void BindTUManagerLib(gmMachine* a_machine);
// Named after their script functions (real); the gmf prefix is made up
int gmfTU_Manager_StartRound(gmThread* a_thread);
int gmfTU_Manager_StartRoundEndButtonWaiting(gmThread* a_thread);
int gmfTU_Manager_SetWinningCombination(gmThread* a_thread);
int gmfTU_Manager_GetPlayerObject(gmThread* a_thread);
int gmfTU_Manager_EnableAIStageSkipping(gmThread* a_thread);

#endif
