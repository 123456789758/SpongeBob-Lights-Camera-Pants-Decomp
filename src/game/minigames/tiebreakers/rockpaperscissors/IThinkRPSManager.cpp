// Rock, Paper, Scissors: The manager's think part, which runs the states of the game: the stages (with
// four players, two and then their winners), the countdown, judging the hands, and the script
// functions.
// The file name is made up (the original's isn't known). The RPS_Manager_ names are real (scripts),
// the other names are made up.

#include "engine/input/Gamepad.h"
#include "game/minigames/tiebreakers/rockpaperscissors/IThinkRPSManager.h"
#include "engine/EngineTypes.h"
#include "engine/util/SharedString.h"
#include "game/minigames/bonus/tetheredandweathered/FSM.h"
#include "game/minigames/tiebreakers/rockpaperscissors/IThinkRPSPlayer.h"
#include "game/minigames/goolagoon/surfrescgoo/IThink_SR_Manager.h"
#include "game/system/SBLevel.h"
#include "game/system/SBGameGroup.h"
#include "game/UnlockIds.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/memory/EngineHeap.h"
#include "engine/system/GameLoop.h"
#include "gmCallScript.h"
#include "gmVector3Lib.h"

// 0x8021AF54
// The first one also makes the state table
IThinkRPSManager::IThinkRPSManager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    m_isStarted = false;
    m_leftPlayer = -1;
    m_rightPlayer = -1;
    m_stageCount = 0;
    m_roundCount = 0;
    m_currentStage = 0;
    m_currentRound = 0;
    m_countDownTime = 0.0f;
    m_roundResult = RPS_ROUND_NONE;
    m_waitTime = 0.0f;
    m_canSkipStage = false;
    m_isStageSkipped = false;
    memset(m_isBeatCalled, 0, sizeof(m_isBeatCalled));

    FSMTable* table = GetFSMTable();
    FSMDef* def;
    if ((def = table->FindDef("IThinkRPSManager")) == 0) {
        def = table->CreateDef("IThinkRPSManager", 0);
        def->AddState("None", new FSMState("None", 0, 0, 0));
        def->AddState(
            "SplashScreen",
            new FSMState(
                "SplashScreen",
                static_cast<FSMBegin>(&IThinkRPSManager::EnterSplashScreen), 0,
                static_cast<FSMStep>(&IThinkRPSManager::StepSplashScreen)));
        def->AddState(
            "Idle", new FSMState(
                        "Idle", static_cast<FSMBegin>(&IThinkRPSManager::EnterIdle),
                        0, static_cast<FSMStep>(&IThinkRPSManager::StepIdle)));
        def->AddState(
            "CountDown",
            new FSMState(
                "CountDown", static_cast<FSMBegin>(&IThinkRPSManager::EnterCountDown), 0,
                static_cast<FSMStep>(&IThinkRPSManager::StepCountDown)));
        def->AddState(
            "BlowingBubbles",
            new FSMState(
                "BlowingBubbles",
                static_cast<FSMBegin>(&IThinkRPSManager::EnterBlowingBubbles), 0,
                static_cast<FSMStep>(&IThinkRPSManager::StepBlowingBubbles)));
        def->AddState(
            "RoundEndButtonWaiting",
            new FSMState(
                "RoundEndButtonWaiting",
                static_cast<FSMBegin>(&IThinkRPSManager::EnterRoundEndButtonWaiting), 0,
                static_cast<FSMStep>(&IThinkRPSManager::StepRoundEndButtonWaiting)));
    } else {
        def->m_refCount++;
    }
    Init(def);
}

// 0x8021B688
// The last one also removes the state table
IThinkRPSManager::~IThinkRPSManager() {
    FSMTable* table = GetFSMTable();
    FSMDef* def = table->FindDef("IThinkRPSManager");
    if (--def->m_refCount <= 0) {
        table->RemoveDef("IThinkRPSManager");
    }
}

// 0x8021B7C0
IThinkRPSManager* CreateIThinkRPSManager(GameObject* a_object, ObjectData* a_data) {
    IThinkRPSManager* part = (IThinkRPSManager*)MemAlloc(sizeof(IThinkRPSManager), 0);
    new (part) IThinkRPSManager;
    part->SetOwner(a_object);
    BindRPSManagerLib(g_scriptMachine);
    return part;
}

// 0x8021B82C
void IThinkRPSManager::Release() {
    this->~IThinkRPSManager();
    MemFree(this);
}

// 0x8021B870
// Sets the game up once the players are there (an audition has to wait for all four), then runs it
void IThinkRPSManager::Update(float a_dt) {
    RPSManager* object = GetManagerObject();
    if (!m_isStarted) {
        if (g_gameData->IsTieBreakerPlayedAsAudition("mg_0099")) {
            Array<GameObjectHandle> players(
                static_cast<SBLevel*>(object->m_world)->m_playerObjects);
            if (players.m_size == RPS_MAX_PLAYERS) {
                bool areAllThere = true;
                for (int i = 0; i < (int)players.m_size; i++) {
                    if (LookUpHandle(players[i]) == 0) {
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
            SetUpGame();
            SetState("SplashScreen", true, 0.0f);
        }
    }
    if (m_isStarted) {
        StepState(a_dt);
        CheckStageSkip();
        for (int i = 0; i < (int)m_players.m_size; i++) {
            GetPlayer(i)->Update(a_dt);
        }
    }
}

// 0x8021BA78
bool IThinkRPSManager::Activate() {
    return true;
}

// 0x8021BA80
void IThinkRPSManager::Deactivate() {
}

// 0x8021BA84
void IThinkRPSManager::CallScript(const String& a_function, GameObject* a_first,
                                  GameObject* a_second) {
    IScript* script = GetManagerObject()->m_script;
    if (gmCallScript::BeginObject(a_function.m_chars, &script->m_table, script->GetUserObject())) {
        if (a_first != 0) {
            gmCallScript::AddParamUser(a_first->GetOrCreateScript()->GetUserObject());
        }
        if (a_second != 0) {
            gmCallScript::AddParamUser(a_second->GetOrCreateScript()->GetUserObject());
        }
        gmCallScript::Thread()->m_user = (int)GetManagerObject();
        gmCallScript::End();
    }
}

// 0x8021BD68
void IThinkRPSManager::CallScriptInt(const String& a_function, int a_value) {
    IScript* script = GetManagerObject()->m_script;
    if (gmCallScript::BeginObject(a_function.m_chars, &script->m_table, script->GetUserObject())) {
        gmCallScript::AddParamInt(a_value);
        gmCallScript::Thread()->m_user = (int)GetManagerObject();
        gmCallScript::End();
    }
}

// 0x8021BFC0
IThinkRPSPlayer* IThinkRPSManager::GetPlayer(int a_index) {
    GameObject* object = LookUpHandle(m_players.m_data[a_index]);
    if (!object) {
        return 0;
    }
    return static_cast<IThinkRPSPlayer*>(object->m_think);
}

// 0x8021C014
// Being late loses against any hand
int IThinkRPSManager::JudgeRound() {
    IThinkRPSPlayer* leftPlayer = GetPlayer(m_leftPlayer);
    IThinkRPSPlayer* rightPlayer = GetPlayer(m_rightPlayer);
    int leftHand = leftPlayer->m_hand;
    int rightHand = rightPlayer->m_hand;
    if (leftHand == RPS_HAND_LATE && rightHand == RPS_HAND_LATE) {
        return RPS_ROUND_BOTH_LATE;
    } else if (leftHand == rightHand) {
        return RPS_ROUND_DRAW;
    } else if (leftHand == RPS_HAND_LATE) {
        return RPS_ROUND_RIGHT_WINS;
    } else if (rightHand == RPS_HAND_LATE) {
        return RPS_ROUND_LEFT_WINS;
    } else {
        switch (leftHand) {
        case RPS_HAND_ROCK:
            if (rightHand == RPS_HAND_PAPER) {
                return RPS_ROUND_RIGHT_WINS;
            } else {
                return RPS_ROUND_LEFT_WINS;
            }
            break;
        case RPS_HAND_PAPER:
            if (rightHand == RPS_HAND_ROCK) {
                return RPS_ROUND_LEFT_WINS;
            } else {
                return RPS_ROUND_RIGHT_WINS;
            }
            break;
        case RPS_HAND_SCISSORS:
            if (rightHand == RPS_HAND_ROCK) {
                return RPS_ROUND_RIGHT_WINS;
            } else {
                return RPS_ROUND_LEFT_WINS;
            }
            break;
        }
    }
    return RPS_ROUND_NONE;
}

// 0x8021C158
int IThinkRPSManager::GetOpponent(GameObject* a_object) {
    int index = -1;
    for (int i = 0; i < (int)m_players.m_size; i++) {
        if (m_players[i] == a_object) {
            index = i;
        }
    }
    int other = m_leftPlayer;
    if (other == index) {
        other = m_rightPlayer;
    }
    return other;
}

// The handle of one of the world's players
static inline GameObjectHandle GetWorldPlayer(GameObject* a_object, int a_index) {
    return static_cast<SBLevel*>(a_object->m_world)->m_playerObjects[a_index];
}

// 0x8021C1D4
// An audition has all four players; else only the ones tied for best play, in one stage for two of
// them or three stages for four
void IThinkRPSManager::SetUpGame() {
    RPSManager* object = GetManagerObject();
    if (g_gameData->IsTieBreakerPlayedAsAudition("mg_0099")) {
        for (int i = 0; i < RPS_MAX_PLAYERS; i++) {
            m_players.Add(GetWorldPlayer(object, i));
        }
    } else {
        Array<int> bestPlayers(g_gameData->GetProfile()->m_bestPlayers);
        for (int i = 0; i < (int)bestPlayers.m_size; i++) {
            m_players.Add(GetWorldPlayer(object, i));
            IThinkRPSPlayer* player =
                static_cast<IThinkRPSPlayer*>(LookUpHandle(GetWorldPlayer(object, i))->m_think);
            player->SetPlayerIndex(bestPlayers[i]);
            player->m_padIndex = g_gameData->GetProfile()->GetPlayer(bestPlayers[i])->m_padIndex;
        }
    }
    if (m_players.m_size == 2) {
        m_stageCount = 1;
        m_stages.Add(RPSStage(0, 1));
    } else {
        m_stageCount = 3;
        m_stages.Add(RPSStage(0, 1));
        m_stages.Add(RPSStage(2, 3));
        m_stages.Add(RPSStage(-1, -1));  // the two winners
    }
    SBProfile& profile = g_gameData->m_profiles[g_gameData->m_profileType];
    m_roundCount = object->m_roundCounts[profile.m_groupIndex == profile.m_groupCount - 1 ? 1 : 0];
    m_leftPlayer = 0;
    m_rightPlayer = 1;
}

// 0x8021C5A4
// After a draw, or when both were late, the round is played again
void IThinkRPSManager::EndRound() {
    IThinkRPSPlayer* leftPlayer = GetPlayer(m_leftPlayer);
    IThinkRPSPlayer* rightPlayer = GetPlayer(m_rightPlayer);
    bool isStageOver = false;
    bool isNextRound = false;
    bool isGameOver = false;
    int winner = -1;
    if (m_roundResult != RPS_ROUND_DRAW && m_roundResult != RPS_ROUND_BOTH_LATE) {
        int leftRounds = leftPlayer->GetRoundsWon();
        int rightRounds = rightPlayer->GetRoundsWon();
        if (m_roundCount == 3) {
            if (leftRounds >= 2) {
                winner = m_leftPlayer;
            } else if (rightRounds >= 2) {
                winner = m_rightPlayer;
            }
        } else if (m_roundCount == 5) {
            if (leftRounds >= 3) {
                winner = m_leftPlayer;
            } else if (rightRounds >= 3) {
                winner = m_rightPlayer;
            }
        }
        if (winner != -1) {
            isStageOver = true;
        } else {
            isNextRound = true;
        }
    }
    if (isNextRound) {
        m_currentRound++;
        if (m_currentRound >= m_roundCount) {
            isStageOver = true;
        }
    }
    if (isStageOver) {
        m_stages[m_currentStage].SetWinner(winner);
        m_currentStage++;
        m_currentRound = 0;
        if (m_currentStage >= m_stageCount) {
            isGameOver = true;
        } else {
            if (m_currentStage == 2) {
                m_stages[m_currentStage].m_leftPlayer = m_stages[0].m_winner;
                m_stages[m_currentStage].m_rightPlayer = m_stages[1].m_winner;
            }
            m_leftPlayer = m_stages[m_currentStage].m_leftPlayer;
            m_rightPlayer = m_stages[m_currentStage].m_rightPlayer;
        }
        m_canSkipStage = false;
        m_isStageSkipped = false;
    }
    if (isGameOver) {
        CallScript("OnGameFinished", 0, 0);
        SetState("None", true, 0.0f);
    } else {
        leftPlayer->NewRound(isStageOver);
        rightPlayer->NewRound(isStageOver);
        SetState(isStageOver ? "SplashScreen" : "Idle", true, 0.0f);
    }
}

// 0x8021C8C0
// Skips the stage when any person asks and both players in it are computer players
void IThinkRPSManager::CheckStageSkip() {
    if (!m_canSkipStage || m_isStageSkipped) {
        return;
    }
    if (!GetPlayer(m_leftPlayer)->IsPadControlled() && !GetPlayer(m_rightPlayer)->IsPadControlled()) {
        for (int i = 0; i < RPS_MAX_PLAYERS; i++) {
            PlayerRecord* player = g_gameData->GetProfile()->GetPlayer(i);
            if (player->m_padIndex >= 0) {
                Gamepad* pad = g_input->GetPad(player->m_padIndex, INPUT_GAME);
                if (pad != 0 && pad->JustPressed(RPS_ACTION_SKIP)) {
                    SkipStage();
                    return;
                }
            }
        }
    }
}

// 0x8021CAC8
// Gives the stage to whoever is ahead (at random with no rounds won, and with FIX_BUGS whenever
// they're level)
void IThinkRPSManager::SkipStage() {
    IThinkRPSPlayer* leftPlayer = GetPlayer(m_leftPlayer);
    IThinkRPSPlayer* rightPlayer = GetPlayer(m_rightPlayer);
    m_roundResult = RPS_ROUND_NONE;
    int leftRounds = leftPlayer->GetRoundsWon();
    int rightRounds = rightPlayer->GetRoundsWon();
    int winner;
    //! @bug: when both have won the same number of rounds but not none (1 and 1), the right player
    //! always gets the stage instead of one picked at random
#if FIX_BUGS
    if (leftRounds != rightRounds)
#else
    if (leftRounds != 0 || (rightRounds != 0 && leftRounds != rightRounds))
#endif
    {
        winner = leftRounds > rightRounds ? m_leftPlayer : m_rightPlayer;
    } else {
        winner = rand() % 2 == 0 ? m_leftPlayer : m_rightPlayer;
    }
    IThinkRPSPlayer* player = GetPlayer(winner);
    int rounds = m_roundCount;
    while (rounds > player->GetRoundsWon()) {
        player->AddRoundWon();
    }
    CallScript("OnAIStageSkip", LookUpHandle(m_players.m_data[winner]), 0);
    leftPlayer->SetState("Idle", true, 0.0f);
    rightPlayer->SetState("Idle", true, 0.0f);
    SetState("None", true, 0.0f);
    m_isStageSkipped = true;
}

// 0x8021CDA4
// SplashScreen: has the script introduce the stage's players
void IThinkRPSManager::EnterSplashScreen() {
    CallScript("OnStageBegin", LookUpHandle(m_players.m_data[m_leftPlayer]),
               LookUpHandle(m_players.m_data[m_rightPlayer]));
}

// 0x8021CE6C
// SplashScreen: waits for the script
void IThinkRPSManager::StepSplashScreen(float a_dt) {
}

// 0x8021CE70
// Idle: has the script start a round
void IThinkRPSManager::EnterIdle() {
    IThinkRPSPlayer* leftPlayer = GetPlayer(m_leftPlayer);
    IThinkRPSPlayer* rightPlayer = GetPlayer(m_rightPlayer);
    leftPlayer->SetState("Idle", true, 0.0f);
    rightPlayer->SetState("Idle", true, 0.0f);
    CallScript("OnRoundBegin", LookUpHandle(m_players.m_data[m_leftPlayer]),
               LookUpHandle(m_players.m_data[m_rightPlayer]));
    leftPlayer->m_isLeftPlayer = true;
    rightPlayer->m_isLeftPlayer = false;
}

// 0x8021D074
// Idle: waits for the script
void IThinkRPSManager::StepIdle(float a_dt) {
}

// 0x8021D078
// The countdown's time starts at beat 1
void IThinkRPSManager::EnterCountDown() {
    RPSManager* object = GetManagerObject();
    IThinkRPSPlayer* leftPlayer = GetPlayer(m_leftPlayer);
    IThinkRPSPlayer* rightPlayer = GetPlayer(m_rightPlayer);
    leftPlayer->SetState("CountDown", true, 0.0f);
    rightPlayer->SetState("CountDown", true, 0.0f);
    m_countDownTime = object->m_beatLength;
    memset(m_isBeatCalled, 0, sizeof(m_isBeatCalled));
}

// 0x8021D1F0
// Tells the script the countdown's beats, then has the bubbles blown
void IThinkRPSManager::StepCountDown(float a_dt) {
    RPSManager* object = GetManagerObject();
    m_countDownTime += a_dt;
    if (!m_isBeatCalled[0]) {
        if (m_countDownTime >= object->m_beatLength && m_countDownTime < 2.0f * object->m_beatLength) {
            CallScriptInt("OnCountDown", 1);
            m_isBeatCalled[0] = true;
            return;
        }
    }
    if (!m_isBeatCalled[1]) {
        if (m_countDownTime >= 2.0f * object->m_beatLength && m_countDownTime < 3.0f * object->m_beatLength) {
            CallScriptInt("OnCountDown", 2);
            m_isBeatCalled[1] = true;
            return;
        }
    }
    if (!m_isBeatCalled[2]) {
        if (m_countDownTime >= 3.0f * object->m_beatLength) {
            CallScriptInt("OnCountDown", 3);
            m_isBeatCalled[2] = true;
            return;
        }
    }
    if (m_countDownTime >= object->m_strikeEndBeat * object->m_beatLength) {
        SetState("BlowingBubbles", true, 0.0f);
    }
}

// 0x8021D3C8
// BlowingBubbles: judges the round and tells the script
void IThinkRPSManager::EnterBlowingBubbles() {
    IThinkRPSPlayer* leftPlayer = GetPlayer(m_leftPlayer);
    IThinkRPSPlayer* rightPlayer = GetPlayer(m_rightPlayer);
    leftPlayer->SetState("BlowBubble", true, 0.0f);
    rightPlayer->SetState("BlowBubble", true, 0.0f);
    m_roundResult = JudgeRound();
    if (m_roundResult == RPS_ROUND_DRAW) {
        CallScript("OnRoundDraw", 0, 0);
    } else if (m_roundResult == RPS_ROUND_BOTH_LATE) {
        CallScript("OnRoundStrikeDraw", 0, 0);
    } else if (m_roundResult == RPS_ROUND_LEFT_WINS) {
        CallScript("OnRoundPlayerWin", leftPlayer->GetPlayerObject(), 0);
        leftPlayer->AddRoundWon();
    } else if (m_roundResult == RPS_ROUND_RIGHT_WINS) {
        CallScript("OnRoundPlayerWin", rightPlayer->GetPlayerObject(), 0);
        rightPlayer->AddRoundWon();
    }
}

// 0x8021D638
// BlowingBubbles: waits for the script
void IThinkRPSManager::StepBlowingBubbles(float a_dt) {
}

// 0x8021D63C
void IThinkRPSManager::EnterRoundEndButtonWaiting() {
    m_waitTime = 0.0f;
}

// 0x8021D648
// Waits for a continue button (or 3 seconds, between computer players)
void IThinkRPSManager::StepRoundEndButtonWaiting(float a_dt) {
    IThinkRPSPlayer* leftPlayer = GetPlayer(m_leftPlayer);
    IThinkRPSPlayer* rightPlayer = GetPlayer(m_rightPlayer);
    if (leftPlayer->IsPadControlled() || rightPlayer->IsPadControlled()) {
        if (leftPlayer->IsContinuePressed() || rightPlayer->IsContinuePressed()) {
            EndRound();
        }
    } else {
        m_waitTime += a_dt;
        if (leftPlayer->IsContinuePressed() || rightPlayer->IsContinuePressed() || m_waitTime > 3.0f) {
            EndRound();
        }
    }
}

// 0x8021D7D8
// RPS_Manager_StartIdle(leftPosition, rightPosition): puts the two players in their places and
// starts the round
int gmfRPS_Manager_StartIdle(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(float*, GM_VECTOR3, leftPosition, 0);
    GM_CHECK_USER_PARAM(float*, GM_VECTOR3, rightPosition, 1);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkRPSManager* manager = static_cast<IThinkRPSManager*>(object->m_think);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    IThinkRPSPlayer* leftPlayer = manager->GetPlayer(manager->m_leftPlayer);
    IThinkRPSPlayer* rightPlayer = manager->GetPlayer(manager->m_rightPlayer);
    leftPlayer->PlaceAt(leftPosition);
    rightPlayer->PlaceAt(rightPosition);
    manager->SetState("Idle", true, 0.0f);
    return GM_OK;
}

// 0x8021D994
// RPS_Manager_StartCountDown()
int gmfRPS_Manager_StartCountDown(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkRPSManager* manager = static_cast<IThinkRPSManager*>(object->m_think);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    manager->SetState("CountDown", true, 0.0f);
    return GM_OK;
}

// 0x8021DA3C
// RPS_Manager_StartRoundEndButtonWaiting()
int gmfRPS_Manager_StartRoundEndButtonWaiting(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkRPSManager* manager = static_cast<IThinkRPSManager*>(object->m_think);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    manager->SetState("RoundEndButtonWaiting", true, 0.0f);
    return GM_OK;
}

gmFunctionEntry s_RPS_ManagerLib[] = {
    {"RPS_Manager_StartIdle", gmfRPS_Manager_StartIdle},
    {"RPS_Manager_StartCountDown", gmfRPS_Manager_StartCountDown},
    {"RPS_Manager_StartRoundEndButtonWaiting", gmfRPS_Manager_StartRoundEndButtonWaiting},
    {"RPS_Manager_GetCurrentStage", gmfRPS_Manager_GetCurrentStage},
    {"RPS_Manager_GetCurrentRound", gmfRPS_Manager_GetCurrentRound},
    {"RPS_Manager_GetStageCount", gmfRPS_Manager_GetStageCount},
    {"RPS_Manager_GetRoundCount", gmfRPS_Manager_GetRoundCount},
    {"RPS_Manager_GetPlayerObject", gmfRPS_Manager_GetPlayerObject},
    {"RPS_Manager_EnableAIStageSkipping", gmfRPS_Manager_EnableAIStageSkipping},
    {"RPS_Manager_HasContinueButtonBeenPressed", gmfRPS_Manager_HasContinueButtonBeenPressed},
};

// 0x8021DAE4
// RPS_Manager_GetCurrentStage()
int gmfRPS_Manager_GetCurrentStage(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkRPSManager* manager = static_cast<IThinkRPSManager*>(object->m_think);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(manager->m_currentStage);
    return GM_OK;
}

// 0x8021DB5C
// RPS_Manager_GetCurrentRound()
int gmfRPS_Manager_GetCurrentRound(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkRPSManager* manager = static_cast<IThinkRPSManager*>(object->m_think);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(manager->m_currentRound);
    return GM_OK;
}

// 0x8021DBD4
// RPS_Manager_GetStageCount()
int gmfRPS_Manager_GetStageCount(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkRPSManager* manager = static_cast<IThinkRPSManager*>(object->m_think);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(manager->m_stageCount);
    return GM_OK;
}

// 0x8021DC4C
// RPS_Manager_GetRoundCount()
int gmfRPS_Manager_GetRoundCount(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkRPSManager* manager = static_cast<IThinkRPSManager*>(object->m_think);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(manager->m_roundCount);
    return GM_OK;
}

// 0x8021DCC4
// RPS_Manager_GetPlayerObject(side): the object of the left (0) or right (1) player
int gmfRPS_Manager_GetPlayerObject(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkRPSManager* manager = static_cast<IThinkRPSManager*>(object->m_think);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(side, 0);
    if (side == 0) {
        a_thread->PushUser(
            LookUpHandle(manager->m_players.m_data[manager->m_leftPlayer])->m_script->GetUserObject());
    } else if (side == 1) {
        a_thread->PushUser(
            LookUpHandle(manager->m_players.m_data[manager->m_rightPlayer])->m_script->GetUserObject());
    } else {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x8021DE9C
// RPS_Manager_EnableAIStageSkipping(): the stage can be skipped
int gmfRPS_Manager_EnableAIStageSkipping(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkRPSManager* manager = static_cast<IThinkRPSManager*>(object->m_think);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    manager->m_canSkipStage = true;
    return GM_OK;
}

static inline bool IsPlayerContinuePressed(IThinkRPSManager* a_manager, unsigned int a_index) {
    return a_manager->GetPlayer(a_index)->IsContinuePressed();
}

// 0x8021DEEC
// RPS_Manager_HasContinueButtonBeenPressed(): whether any player has just pressed it (the scripts
// don't call it)
int gmfRPS_Manager_HasContinueButtonBeenPressed(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkRPSManager* manager = static_cast<IThinkRPSManager*>(object->m_think);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    for (int i = 0; i < (int)manager->m_players.m_size; i++) {
        if (IsPlayerContinuePressed(manager, i)) {
            a_thread->PushInt(1);
            return GM_OK;
        }
    }
    a_thread->PushInt(0);
    return GM_OK;
}

// 0x8021E040
void BindRPSManagerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_RPS_ManagerLib, ARRAY_SIZE(s_RPS_ManagerLib));
}
