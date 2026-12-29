// Rock, Paper, Scissors: The players' think part: a character that waits, strikes a hand during the
// countdown (a person with the pad, or the computer player) and blows it in a bubble. Then the
// players' script functions.
// The file name is made up (the original's isn't known). The RPS_Player_ names are real (scripts),
// the other names are made up.

#include "engine/input/Gamepad.h"
#include "game/minigames/tiebreakers/rockpaperscissors/IThinkRPSPlayer.h"
#include "game/minigames/tiebreakers/rockpaperscissors/RPSManager.h"
#include "game/minigames/tiebreakers/rockpaperscissors/RPSPlayer.h"
#include "game/minigames/tiebreakers/rockpaperscissors/IThinkRPSManager.h"
#include "game/UnlockIds.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/World.h"
#include "engine/animation/AnimBlender.h"
#include "engine/memory/EngineHeap.h"
#include "engine/system/GameLoop.h"
#include "gmCallScript.h"
#include <stdlib.h>

// The manager's think part (NULL if its object has been freed)
inline IThinkRPSManager* IThinkRPSPlayer::GetManager() const {
    GameObject* object = GetObject(m_managerObject);
    if (object != 0) {
        return static_cast<IThinkRPSManager*>(object->m_think);
    }
    return 0;
}

// The hand a pad has just struck
static inline int GetStruckHand(Gamepad* a_pad) {
    if (a_pad != 0) {
        if (a_pad->JustPressed(RPS_ACTION_ROCK)) {
            return RPS_HAND_ROCK;
        }
        if (a_pad->JustPressed(RPS_ACTION_PAPER)) {
            return RPS_HAND_PAPER;
        }
        if (a_pad->JustPressed(RPS_ACTION_SCISSORS)) {
            return RPS_HAND_SCISSORS;
        }
    }
    return RPS_HAND_NONE;
}

// 0x8021E170
// The first one also makes the state table
IThinkRPSPlayer::IThinkRPSPlayer() {
    m_playerIndex = -1;
    m_isLeftPlayer = false;
    m_hand = RPS_HAND_NONE;
    m_strikedEarly = false;
    m_roundsWon = 0;
    m_managerObject.m_value = 0;

    FSMTable* table = GetFSMTable();
    FSMDef* def;
    if ((def = table->FindDef("IThinkRPSPlayer")) == 0) {
        def = table->CreateDef("IThinkRPSPlayer", 0);
        def->AddState("None", new FSMState("None", 0, 0, 0));
        def->AddState(
            "Idle", new FSMState(
                        "Idle", static_cast<FSMBegin>(&IThinkRPSPlayer::EnterIdle),
                        0, static_cast<FSMStep>(&IThinkRPSPlayer::StepIdle)));
        def->AddState(
            "CountDown",
            new FSMState(
                "CountDown", static_cast<FSMBegin>(&IThinkRPSPlayer::EnterCountDown), 0,
                static_cast<FSMStep>(&IThinkRPSPlayer::StepCountDown)));
        def->AddState(
            "BlowBubble",
            new FSMState(
                "BlowBubble", static_cast<FSMBegin>(&IThinkRPSPlayer::EnterBlowBubble), 0,
                static_cast<FSMStep>(&IThinkRPSPlayer::StepBlowBubble)));
        def->AddState(
            "AfterBlownBubble",
            new FSMState(
                "AfterBlownBubble",
                static_cast<FSMBegin>(&IThinkRPSPlayer::EnterAfterBlownBubble), 0,
                static_cast<FSMStep>(&IThinkRPSPlayer::StepAfterBlownBubble)));
    } else {
        def->m_refCount++;
    }
    Init(def);
}

// 0x8021E778
// The last one also removes the state table
IThinkRPSPlayer::~IThinkRPSPlayer() {
    FSMTable* table = GetFSMTable();
    FSMDef* def = table->FindDef("IThinkRPSPlayer");
    if (--def->m_refCount <= 0) {
        table->RemoveDef("IThinkRPSPlayer");
    }
}

// 0x8021E898
IThinkRPSPlayer* CreateIThinkRPSPlayer(GameObject* a_object, ObjectData* a_data) {
    IThinkRPSPlayer* part = (IThinkRPSPlayer*)MemAlloc(sizeof(IThinkRPSPlayer), 0);
    new (part) IThinkRPSPlayer;
    part->SetOwner(a_object);
    part->SetUp(reinterpret_cast<IThinkPlayerData*>(a_data), true);
    part->IThink::m_updateFlags = UPDATE_BY_OWNER;
    BindRPSPlayerLib(g_scriptMachine);
    return part;
}

// 0x8021E928
void IThinkRPSPlayer::Release() {
    this->~IThinkRPSPlayer();
    MemFree(this);
}

// 0x8021E96C
void IThinkRPSPlayer::Update(float a_dt) {
    GameObject* object = GetPlayerObject();
    if (IsState((*this).GetCurrentState(), "None")) {
        m_animController.BeginUpdate(object->m_animate);
        m_anims[RPS_ANIM_IDLE].m_weight = 1.0f;
        m_animController.EndUpdate();
    }
    StepState(a_dt);
    UpdateEffects(a_dt);
}

// 0x8021EA54
// Finds the manager's object
bool IThinkRPSPlayer::Activate() {
    RPSPlayer* object = static_cast<RPSPlayer*>(static_cast<GameObject*>(GetPlayerObject()));
    IThinkPlayer::Activate();
    m_managerObject = object->m_world->FindObject(object->m_managerName.m_chars);
    return true;
}

// 0x8021EAA8
void IThinkRPSPlayer::Deactivate() {
    IThinkPlayer::Deactivate();
}

// 0x8021EAC8
void IThinkRPSPlayer::NameAnimations() {
    m_anims[RPS_ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[RPS_ANIM_IDLE].m_name = "Idle";
    m_anims[RPS_ANIM_BLOW].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[RPS_ANIM_BLOW].m_name = "Blow";
    m_anims[RPS_ANIM_BLOW].m_blendOutTime = 0.25f;
}

// 0x8021EB30
void IThinkRPSPlayer::CallScript(const String& a_function, GameObject* a_first,
                                 GameObject* a_second) {
    IScript* script = GetPlayerObject()->m_script;
    if (gmCallScript::BeginObject(a_function.m_chars, &script->m_table, script->GetUserObject())) {
        if (a_first != 0) {
            gmCallScript::AddParamUser(a_first->GetOrCreateScript()->GetUserObject());
        }
        if (a_second != 0) {
            gmCallScript::AddParamUser(a_second->GetOrCreateScript()->GetUserObject());
        }
        gmCallScript::Thread()->m_user = (int)GetPlayerObject();
        gmCallScript::End();
    }
}

// 0x8021EE14
void IThinkRPSPlayer::PlaceAt(const float* a_position) {
    Matrix matrix = GetPlayerObject()->GetMatrix();
    matrix.pos = *(const RwV3d*)a_position;
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(GetPlayerObject()->m_frame, &matrix, 0);
}

// 0x8021EEF8
void IThinkRPSPlayer::SetPlayerIndex(int a_playerIndex) {
    m_playerIndex = a_playerIndex;
}

// 0x8021EF00
void IThinkRPSPlayer::NewRound(bool a_isNewStage) {
    GameObject* object = GetPlayerObject();
    if (a_isNewStage) {
        m_roundsWon = 0;
        object->m_render->Enable(false);
    }
    m_hand = RPS_HAND_NONE;
#if FIX_BUGS
    m_strikedEarly = false;
#endif
    SetState("None", true, 0.0f);
}

// 0x8021EF94
void IThinkRPSPlayer::AddRoundWon() {
    m_roundsWon++;
}

// 0x8021EFA4
int IThinkRPSPlayer::GetRoundsWon() {
    return m_roundsWon;
}

// 0x8021EFAC
bool IThinkRPSPlayer::IsContinuePressed() {
    Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
    if (pad != 0 && pad->JustPressed(RPS_ACTION_CONTINUE)) {
        return true;
    }
    return false;
}

// 0x8021F048
// Idle: shows the player
void IThinkRPSPlayer::EnterIdle() {
    GetPlayerObject()->m_render->Enable(true);
}

// 0x8021F064
void IThinkRPSPlayer::StepIdle(float a_dt) {
    PlayAnim(RPS_ANIM_IDLE);
}

// 0x8021F0AC
void IThinkRPSPlayer::EnterCountDown() {
}

// One of two hands, picked at random
static inline int PickOne(int a_first, int a_second) {
    int pick = rand() % 2;
    int hand = a_first;
    if (pick == 0) {
        hand = a_second;
    }
    return hand;
}

// 0x8021F0B0
// A person strikes between the manager's strike beats and is late after them. The computer player
// strikes at its own beat: against another computer player it avoids that one's hand (so two of them
// never draw), against a person it picks at random
void IThinkRPSPlayer::StepCountDown(float a_dt) {
    RPSPlayer* object =
        static_cast<RPSPlayer*>(static_cast<GameObject*>(GetPlayerObject()));
    RPSManager* managerObject = static_cast<RPSManager*>(GetObject(m_managerObject));
    IThinkRPSManager* manager = GetManager();
    float time = manager->m_countDownTime;
    float strikeStart = managerObject->m_strikeStartBeat * managerObject->m_beatLength;
    float strikeEnd = managerObject->m_strikeEndBeat * managerObject->m_beatLength;
    if (IsPadControlled()) {
        if (m_hand == RPS_HAND_NONE) {
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            int hand = GetStruckHand(pad);
            //! @bug: a press before the strike window opens is kept and judged like any other (the
            //! script's OnStrikeEarly is never called): no sound, no second try, and "Press now"
            //! still appears for the player
#if FIX_BUGS
            // Too early: the script's sound, and another try
            if (time < strikeStart && hand != RPS_HAND_NONE) {
                CallScript("OnStrikeEarly", 0, 0);
                m_strikedEarly = true;
                hand = RPS_HAND_NONE;
            }
#endif
            m_hand = hand;
            if (time >= strikeEnd) {
                m_hand = RPS_HAND_LATE;
                m_strikedEarly = false;
            } else if (time >= strikeStart && m_hand != RPS_HAND_NONE) {
                CallScript("OnSuccessfullButtonPress", 0, 0);
            }
        }
    } else {
        if (m_hand == RPS_HAND_NONE && time >= object->m_botStrikeBeat * managerObject->m_beatLength
            && time < strikeEnd) {
            IThinkRPSPlayer* other = GetManager()->GetPlayer(
                GetManager()->GetOpponent(GetPlayerObject()));
            int hand = other->m_hand;
            if (!other->IsPadControlled()) {
                if (hand == RPS_HAND_ROCK) {
                    m_hand = PickOne(RPS_HAND_SCISSORS, RPS_HAND_PAPER);
                } else if (hand == RPS_HAND_PAPER) {
                    m_hand = PickOne(RPS_HAND_SCISSORS, RPS_HAND_ROCK);
                } else if (hand == RPS_HAND_SCISSORS) {
                    m_hand = rand() % 2 ? RPS_HAND_PAPER : RPS_HAND_ROCK;
                } else {
                    m_hand = rand() % RPS_HAND_COUNT;
                }
            } else {
                m_hand = rand() % RPS_HAND_COUNT;
            }
            CallScript("OnSuccessfullButtonPress", 0, 0);
        }
    }
    m_animController.BeginUpdate(object->m_animate);
    m_anims[RPS_ANIM_IDLE].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x8021F540
void IThinkRPSPlayer::EnterBlowBubble() {
}

// 0x8021F544
// With a hand struck, blows its bubble until the animation is nearly done
void IThinkRPSPlayer::StepBlowBubble(float a_dt) {
    GameObject* object = GetPlayerObject();
    if (m_hand == RPS_HAND_ROCK || m_hand == RPS_HAND_PAPER || m_hand == RPS_HAND_SCISSORS) {
        m_animController.BeginUpdate(object->m_animate);
        m_anims[RPS_ANIM_BLOW].m_weight = 1.0f;
        m_animController.EndUpdate();
        float phase = m_anims[RPS_ANIM_BLOW].GetPhase();
        if (phase > 0.95f) {
            SetState("AfterBlownBubble", true, 0.0f);
        }
    } else {
        m_animController.BeginUpdate(object->m_animate);
        m_anims[RPS_ANIM_IDLE].m_weight = 1.0f;
        m_animController.EndUpdate();
    }
}

// 0x8021F638
void IThinkRPSPlayer::EnterAfterBlownBubble() {
}

// 0x8021F63C
void IThinkRPSPlayer::StepAfterBlownBubble(float a_dt) {
    PlayAnim(RPS_ANIM_IDLE);
}

gmFunctionEntry s_RPS_PlayerLib[] = {
    {"RPS_Player_GetRoundsWon", gmfRPS_Player_GetRoundsWon},
    {"RPS_Player_GetHand", gmfRPS_Player_GetHand},
    {"RPS_Player_GetStrikedEarly", gmfRPS_Player_GetStrikedEarly},
};

// 0x8021F684
// RPS_Player_GetRoundsWon(): the rounds it has won this stage (the scripts don't call it)
int gmfRPS_Player_GetRoundsWon(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkRPSPlayer* player = static_cast<IThinkRPSPlayer*>(object->m_think);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(player->m_roundsWon);
    return GM_OK;
}

// 0x8021F6FC
// RPS_Player_GetHand(): its hand (RPS_Hand)
int gmfRPS_Player_GetHand(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkRPSPlayer* player = static_cast<IThinkRPSPlayer*>(object->m_think);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(player->m_hand);
    return GM_OK;
}

// 0x8021F774
// RPS_Player_GetStrikedEarly(): whether the player pressed too early, always 0 without FIX_BUGS
// (the scripts don't call it)
int gmfRPS_Player_GetStrikedEarly(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkRPSPlayer* player = static_cast<IThinkRPSPlayer*>(object->m_think);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(player->m_strikedEarly);
    return GM_OK;
}

// 0x8021F7EC
void BindRPSPlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_RPS_PlayerLib, ARRAY_SIZE(s_RPS_PlayerLib));
}
