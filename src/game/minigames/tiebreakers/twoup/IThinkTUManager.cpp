// Two Up: The manager's think part, which runs the rounds: it gives out the combinations, scores the
// winning one and ends the game at three wins. With its script functions.
// The file name is made up (the original's isn't known). The TU_Manager_ names are real (scripts),
// the other names are made up.

#include "game/minigames/tiebreakers/twoup/IThinkTUManager.h"
#include "game/minigames/tiebreakers/twoup/IThinkTUPlayer.h"
#include "game/minigames/bonus/lootscootin/LSPlayer.h"
#include "game/system/SBLevel.h"
#include "game/system/SBGameGroup.h"
#include "game/UnlockIds.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/memory/EngineHeap.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "engine/macros.h"

// The handle of one of the world's players
static inline GameObjectHandle GetWorldPlayer(const GameObject* a_object, unsigned int a_index) {
    return static_cast<SBLevel*>(a_object->m_world)->m_playerObjects.m_data[a_index];
}

static inline bool HaveAllChosen(IThinkTUManager* a_manager) {
    IThinkTUPlayer* first = a_manager->GetPlayer(0);
    IThinkTUPlayer* second = a_manager->GetPlayer(1);
    IThinkTUPlayer* third = a_manager->GetPlayer(2);
    if (first->GetCombination() != -1 && second->GetCombination() != -1 && third->GetCombination() != -1) {
        return true;
    }
    return false;
}

// Whether all three players have hit their buttons
static inline bool AreAllDone(IThinkTUManager* a_manager) {
    IThinkTUPlayer* first = a_manager->GetPlayer(0);
    IThinkTUPlayer* second = a_manager->GetPlayer(1);
    IThinkTUPlayer* third = a_manager->GetPlayer(2);
    if (first->m_isDone && second->m_isDone && third->m_isDone) {
        return true;
    }
    return false;
}

static inline GameObject* GetListObject(const Array<GameObjectHandle>& a_list, unsigned int a_index) {
    LookUpHandle(a_list.m_data[a_index]);  // looked up once more than needed (the result isn't used)
    return GetObject(a_list.m_data[a_index]);
}

// 0x8026A104
// The first one also makes the state table
IThinkTUManager::IThinkTUManager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    m_isStarted = false;
    m_roundTime = 0.0f;
    m_waitTime = 0.0f;
    m_pickedCount = 0;
    m_canSkip = false;
    memset(m_isPicked, 0, sizeof(m_isPicked));
    FSMTable* table = GetFSMTable();
    FSMDef* def;
    if ((def = table->FindDef("IThinkTUManager")) == 0) {
        def = table->CreateDef("IThinkTUManager", 0);
        typedef IThinkTUManager Self;
        def->AddState("None", new FSMState("None", 0, 0, 0));
        def->AddState("Round",
                      new FSMState("Round",
                                   (FSMBegin)&Self::EnterRound, 0,
                                   (FSMStep)&Self::StepRound));
        def->AddState("RoundEnd",
                      new FSMState("RoundEnd",
                                   (FSMBegin)&Self::EnterRoundEnd, 0,
                                   (FSMStep)&Self::StepRoundEnd));
        def->AddState("RoundEndButtonWaiting",
                      new FSMState("RoundEndButtonWaiting",
                                   (FSMBegin)&Self::EnterRoundEndButtonWaiting, 0,
                                   (FSMStep)&Self::StepRoundEndButtonWaiting));
    } else {
        def->m_refCount++;
    }
    Init(def);
}

// 0x8026A610
// The last one also removes the state table
IThinkTUManager::~IThinkTUManager() {
    FSMTable* table = GetFSMTable();
    FSMDef* def = table->FindDef("IThinkTUManager");
    if (--def->m_refCount <= 0) {
        table->RemoveDef("IThinkTUManager");
    }
}

// 0x8026A730
IThinkTUManager* CreateIThinkTUManager(GameObject* a_object, ObjectData* a_data) {
    IThinkTUManager* part = (IThinkTUManager*)MemAlloc(sizeof(IThinkTUManager), 0);
    new (part) IThinkTUManager;
    part->SetOwner(a_object);
    BindTUManagerLib(g_scriptMachine);
    return part;
}

// 0x8026A79C
void IThinkTUManager::Release() {
    this->~IThinkTUManager();
    MemFree(this);
}

// 0x8026A7E0
// Sets the game up once the players are there (an audition has to wait for them), then runs the
// states and the players
void IThinkTUManager::Update(float a_dt) {
    TUManager* object = GetManagerObject();
    if (!m_isStarted) {
        if (g_gameData->IsTieBreakerPlayedAsAudition("mg_0098")) {
            Array<GameObjectHandle> players = static_cast<SBLevel*>(object->m_world)->m_playerObjects;
            if (players.m_size >= TU_PLAYER_COUNT) {
                bool areAllThere = true;
                for (int i = 0; i < TU_PLAYER_COUNT; i++) {
                    if (LookUpHandle(players.m_data[i]) == 0) {
                        areAllThere = false;
                        break;
                    }
                }
                if (areAllThere) {
                    m_isStarted = true;
                }
            }
        } else {
            m_isStarted = true;
        }
        if (m_isStarted) {
            SetUpPlayers();
        }
    }
    if (m_isStarted) {
        m_roundTime += a_dt;
        m_waitTime += a_dt;
        StepState(a_dt);
        CheckSkip();
        for (int i = 0; i < (int)m_players.m_size; i++) {
            GetPlayer(i)->Update(a_dt);
        }
    }
}

// 0x8026AA14
bool IThinkTUManager::Activate() {
    return true;
}

// 0x8026AA1C
void IThinkTUManager::Deactivate() {
}

// 0x8026AA20
void IThinkTUManager::CallScript(const String& a_function, GameObject* a_first,
                                 GameObject* a_second, GameObject* a_third) {
    IScript* script = GetManagerObject()->m_script;
    if (gmCallScript::BeginObject(a_function.m_chars, &script->m_table, script->GetUserObject())) {
        if (a_first != 0) {
            gmCallScript::AddParamUser(a_first->GetOrCreateScript()->GetUserObject());
        }
        if (a_second != 0) {
            gmCallScript::AddParamUser(a_second->GetOrCreateScript()->GetUserObject());
        }
        if (a_third != 0) {
            gmCallScript::AddParamUser(a_third->GetOrCreateScript()->GetUserObject());
        }
        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
        gmCallScript::End();
    }
}

// 0x8026AD6C
IThinkTUPlayer* IThinkTUManager::GetPlayer(int a_index) {
    GameObject* object = LookUpHandle(ElementAt(m_players, a_index));
    if (!object) {
        return 0;
    } else {
        return static_cast<IThinkTUPlayer*>(object->m_think);
    }
}

// Puts one of the combinations left, picked at random, in a_combination and marks it as taken
static inline void TakeCombination(IThinkTUManager* a_manager, int& a_combination) {
    a_combination = 0;
    if (a_manager->m_pickedCount == 0) {
        a_combination = rand() % TU_COMBINATION_COUNT;
    } else if (a_manager->m_pickedCount == 1) {
        if (rand() % 2 == 0) {
            if (!a_manager->m_isPicked[0]) {
                a_combination = 0;
            } else {
                a_combination = 1;
            }
        } else if (!a_manager->m_isPicked[2]) {
            a_combination = 2;
        } else {
            a_combination = 1;
        }
    } else if (!a_manager->m_isPicked[0]) {
        a_combination = 0;
    } else if (!a_manager->m_isPicked[1]) {
        a_combination = 1;
    } else if (!a_manager->m_isPicked[2]) {
        a_combination = 2;
    }
    a_manager->m_isPicked[a_combination] = true;
    a_manager->m_pickedCount++;
}

// 0x8026ADC0
int IThinkTUManager::PickCombination() {
    int combination;
    TakeCombination(this, combination);
    return combination;
}

// 0x8026AEC4
// An audition has the first three players, and hides the fourth; else the three tied for best play
void IThinkTUManager::SetUpPlayers() {
    GameObject* object = IComponent::m_owner;
    if (g_gameData->IsTieBreakerPlayedAsAudition("mg_0098")) {
        for (int i = 0; i < TU_PLAYER_COUNT; i++) {
            m_players.Add(GetWorldPlayer(object, i));
        }
        GetWorldPlayer(object, TU_PLAYER_COUNT).Get()->m_render->m_enabled = false;
        for (int i = 0; i < (int)m_players.m_size; i++) {
            IThinkTUPlayer* player = GetPlayer(i);
            player->SetState("Idle", true, 0.0f);
            player->SetSeatingIndex(i);
        }
    } else {
        Array<int> bestPlayers = g_gameData->GetProfile()->m_bestPlayers;
        for (int i = 0; i < (int)bestPlayers.m_size; i++) {
            m_players.Add(GetWorldPlayer(object, i));
            IThinkTUPlayer* player =
                static_cast<IThinkTUPlayer*>(LookUpHandle(GetWorldPlayer(object, i))->m_think);
            player->SetPlayerIndex(bestPlayers[i]);
            player->m_padIndex = g_gameData->GetProfile()->GetPlayer(bestPlayers[i])->m_padIndex;
            player->SetState("Idle", true, 0.0f);
            player->SetSeatingIndex(i);
        }
    }
    CallScript("OnSetupComplete", 0, 0, 0);
}

// 0x8026B288
void IThinkTUManager::StartNewRound() {
    m_pickedCount = 0;
    memset(m_isPicked, 0, sizeof(m_isPicked));
    for (int i = 0; i < (int)m_players.m_size; i++) {
        GetPlayer(i)->NewRound();
    }
    CallScript("OnReadyToStartRound", 0, 0, 0);
    SetState("None", true, 0.0f);
}

// 0x8026B3CC
void IThinkTUManager::SetWinningCombination(int a_combination) {
    int winner = -1;
    for (int i = 0; i < (int)m_players.m_size; i++) {
        IThinkTUPlayer* player = GetPlayer(i);
        if (a_combination == player->m_combination) {
            winner = i;
            player->SetResult(TU_RESULT_WIN);
        } else {
            player->SetResult(TU_RESULT_LOSE);
        }
    }
    for (int i = 0; i < (int)m_players.m_size; i++) {
        if (GetPlayer(i)->m_wins == TU_WINS_NEEDED) {
#if FIX_BUGS
            m_canSkip = false;
#endif
            CallScript("OnGameFinished", GetListObject(m_players, i), 0, 0);
            SetState("None", true, 0.0f);
            return;
        }
    }
#if AVOID_UB
    // a combination no player holds would index m_players at -1
    if (winner < 0) {
        return;
    }
#endif
    CallScript("OnRoundPlayerWin", GetListObject(m_players, winner), 0, 0);
}

// 0x8026B660
// With three computer players, the first person with a pad can skip
void IThinkTUManager::CheckSkip() {
    if (!m_canSkip) {
        return;
    }
    if (!GetPlayer(0)->IsPadControlled() && !GetPlayer(1)->IsPadControlled() &&
        !GetPlayer(2)->IsPadControlled()) {
        int padIndex = -1;
        for (int i = 0; i < ARRAY_SIZE(g_gameData->GetProfile()->m_players); i++) {
            int index = g_gameData->GetProfile()->GetPlayer(i)->m_padIndex;
            padIndex = index;
            if (index >= 0) {
                break;
            }
        }
        Gamepad* pad = g_input->GetPad(padIndex, INPUT_GAME);
        if (pad != 0 && pad->JustPressed(TU_ACTION_SKIP)) {
            SkipGame();
        }
    }
}

// 0x8026B8E4
void IThinkTUManager::SkipGame() {
    int mostWins = -1;
    int leader = -1;
    for (int i = 0; i < (int)m_players.m_size; i++) {
        IThinkTUPlayer* player = GetPlayer(i);
        if (player->m_wins > mostWins) {
            mostWins = player->m_wins;
            leader = i;
        }
    }
    //! @bug: nothing clears m_canSkip, so pressing skip again while the winner is shown (or after a
    //! computer player has won without a skip) calls these again: the script runs a second ending
#if FIX_BUGS
    m_canSkip = false;
#endif
    CallScript("OnAIStageSkip", GetListObject(m_players, leader), 0, 0);
    CallScript("OnGameFinished", GetListObject(m_players, leader), 0, 0);
    SetState("None", true, 0.0f);
}

// 0x8026BAC0
void IThinkTUManager::EnterRound() {
    CallScript("OnRoundBegin", GetListObject(m_players, 0), GetListObject(m_players, 1),
               GetListObject(m_players, 2));
    for (int i = 0; i < (int)m_players.m_size; i++) {
        GetPlayer(i)->SetState("Round", true, 0.0f);
    }
    m_roundTime = 0.0f;
}

// 0x8026BC4C
// Ends the round when everyone has hit their button; when time runs out, gives the rest of the
// combinations to those who haven't pressed
void IThinkTUManager::StepRound(float a_dt) {
    GameObject* managerObject = GetManagerObject();
    if (HaveAllChosen(this)) {
        if (AreAllDone(this)) {
            SetState("RoundEnd", true, 0.0f);
            return;
        }
    }
    if (m_roundTime >= static_cast<TUManager*>(managerObject)->m_pickTimeLimit) {
        if (!HaveAllChosen(this)) {
            for (int i = 0; i < (int)m_players.m_size; i++) {
                IThinkTUPlayer* player = GetPlayer(i);
                if (player->m_combination == -1) {
                    int combination;
                    TakeCombination(this, combination);
                    player->CallOnCombinationChosen(combination);
                }
            }
        }
    }
}

// 0x8026C130
void IThinkTUManager::EnterRoundEnd() {
    CallScript("OnRoundEnd", 0, 0, 0);
    for (int i = 0; i < (int)m_players.m_size; i++) {
        GetPlayer(i)->SetState("RoundEnd", true, 0.0f);
    }
}

// 0x8026C23C
void IThinkTUManager::StepRoundEnd(float a_dt) {
}

// 0x8026C240
void IThinkTUManager::EnterRoundEndButtonWaiting() {
    m_waitTime = 0.0f;
}

// 0x8026C24C
// Starts the next round at a person's button, or after a while
void IThinkTUManager::StepRoundEndButtonWaiting(float a_dt) {
    TUManager* const object = GetManagerObject();
    IThinkTUPlayer* first = GetPlayer(0);
    IThinkTUPlayer* second = GetPlayer(1);
    IThinkTUPlayer* third = GetPlayer(2);
    if (m_waitTime >= object->m_buttonWaitTime) {
        StartNewRound();
    } else {
        if (!first->IsPadControlled() && !second->IsPadControlled() && !third->IsPadControlled()) {
            return;
        }
        if (!first->IsButtonPressed() && !second->IsButtonPressed() && !third->IsButtonPressed()) {
            return;
        }
        StartNewRound();
    }
}

// 0x8026C3FC
// TU_Manager_StartRound()
int gmfTU_Manager_StartRound(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkTUManager* manager = static_cast<IThinkTUManager*>(object->m_think);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    manager->SetState("Round", true, 0.0f);
    return GM_OK;
}

// 0x8026C4A4
// TU_Manager_StartRoundEndButtonWaiting()
int gmfTU_Manager_StartRoundEndButtonWaiting(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkTUManager* manager = static_cast<IThinkTUManager*>(object->m_think);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    manager->SetState("RoundEndButtonWaiting", true, 0.0f);
    return GM_OK;
}

// 0x8026C54C
// TU_Manager_SetWinningCombination(combination)
int gmfTU_Manager_SetWinningCombination(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkTUManager* manager = static_cast<IThinkTUManager*>(object->m_think);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(combination, 0);
    manager->SetWinningCombination(combination);
    return GM_OK;
}

// 0x8026C5E8
// TU_Manager_GetPlayerObject(chair): the object of the player in a chair
int gmfTU_Manager_GetPlayerObject(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkTUManager* manager = static_cast<IThinkTUManager*>(object->m_think);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(chair, 0);
    if (chair < 0 || chair > TU_PLAYER_COUNT - 1) {
        return GM_EXCEPTION;
    }
    GameObject* player = GetListObject(manager->m_players, chair);
    a_thread->PushUser(player->m_script->GetUserObject());
    return GM_OK;
}

// 0x8026C72C
// TU_Manager_EnableAIStageSkipping(): the game can be skipped
int gmfTU_Manager_EnableAIStageSkipping(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkTUManager* manager = static_cast<IThinkTUManager*>(object->m_think);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    manager->m_canSkip = true;
    return GM_OK;
}

gmFunctionEntry s_TU_ManagerLib[] = {
    { "TU_Manager_StartRound", gmfTU_Manager_StartRound },
    { "TU_Manager_StartRoundEndButtonWaiting", gmfTU_Manager_StartRoundEndButtonWaiting },
    { "TU_Manager_SetWinningCombination", gmfTU_Manager_SetWinningCombination },
    { "TU_Manager_GetPlayerObject", gmfTU_Manager_GetPlayerObject },
    { "TU_Manager_EnableAIStageSkipping", gmfTU_Manager_EnableAIStageSkipping },
};

// 0x8026C77C
void BindTUManagerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_TU_ManagerLib, ARRAY_SIZE(s_TU_ManagerLib));
}
