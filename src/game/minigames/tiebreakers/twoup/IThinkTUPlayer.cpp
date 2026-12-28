// Two Up: The player's think part, which presses its button (a person with the pad, or the computer
// player at a random time), is given one of the combinations left, and plays its animations. Then the
// players' script functions.
// The file name is made up (the original's isn't known). The TU_Player_ names are real (scripts), the
// other names are made up.

#include "game/minigames/tiebreakers/twoup/IThinkTUPlayer.h"
#include "game/minigames/tiebreakers/twoup/TUPlayer.h"
#include "game/minigames/tiebreakers/twoup/IThinkTUManager.h"
#include "game/UnlockIds.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/World.h"
#include "engine/input/Input.h"
#include "engine/memory/EngineHeap.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <new>

// The manager's think part (NULL if its object has been freed)
static inline IThinkTUManager* GetTUManager(const GameObjectHandle& a_handle) {
    GameObject* object = GetObject(a_handle);
    return object != 0 ? static_cast<IThinkTUManager*>(object->m_think) : 0;
}

// 0x8026C7D4
// The first one also makes the state table
IThinkTUPlayer::IThinkTUPlayer() {
    m_playerIndex = -1;
    m_combination = -1;
    m_result = TU_RESULT_NONE;
    m_wins = 0;
    m_pressState = TU_PRESS_WAITING;
    m_isDone = false;
    m_seatingIndex = -1;
    m_managerObject.m_value = 0;
    FSMTable* table = GetFSMTable();
    FSMDef* def;
    if ((def = table->FindDef("IThinkTUPlayer")) == 0) {
        def = table->CreateDef("IThinkTUPlayer", 0);
        typedef IThinkTUPlayer Self;
        def->AddState("None", new FSMState("None", 0, 0, 0));
        def->AddState("Idle",
                      new FSMState("Idle",
                                   (FSMBegin)&Self::EnterIdle, 0,
                                   (FSMStep)&Self::StepIdle));
        def->AddState("Round",
                      new FSMState("Round",
                                   (FSMBegin)&Self::EnterRound, 0,
                                   (FSMStep)&Self::StepRound));
        def->AddState("RoundEnd",
                      new FSMState("RoundEnd",
                                   (FSMBegin)&Self::EnterRoundEnd, 0,
                                   (FSMStep)&Self::StepRoundEnd));
    } else {
        def->m_refCount++;
    }
    Init(def);
}

// 0x8026CCE4
// The last one also removes the state table
IThinkTUPlayer::~IThinkTUPlayer() {
    FSMTable* table = GetFSMTable();
    FSMDef* def = table->FindDef("IThinkTUPlayer");
    if (--def->m_refCount <= 0) {
        table->RemoveDef("IThinkTUPlayer");
    }
}

// 0x8026CE04
IThinkTUPlayer* CreateIThinkTUPlayer(GameObject* a_object, IThinkPlayerData* a_data) {
    IThinkTUPlayer* part = (IThinkTUPlayer*)MemAlloc(sizeof(IThinkTUPlayer), 0);
    new (part) IThinkTUPlayer;
    part->SetOwner(a_object);
    part->SetUp(a_data, true);
    part->IThink::m_updateFlags = UPDATE_BY_OWNER;
    BindTUPlayerLib(g_scriptMachine);
    return part;
}

// 0x8026CE94
void IThinkTUPlayer::Release() {
    this->~IThinkTUPlayer();
    MemFree(this);
}

// 0x8026CED8
// Runs the states; with none, it idles
void IThinkTUPlayer::Update(float a_dt) {
    GameObject* object = IComponent::m_owner;
    StepState(a_dt);
    if (IsState((*this).GetCurrentState(), "None")) {
        m_animController.BeginUpdate(object->m_animate);
        m_anims[TU_ANIM_IDLE].m_weight = 1.0f;
        m_animController.EndUpdate();
    }
    UpdateEffects(a_dt);
}

// 0x8026CFBC
// Finds the manager's object
bool IThinkTUPlayer::Activate() {
    TUPlayer* object = static_cast<TUPlayer*>(IComponent::m_owner);
    IThinkPlayer::Activate();
    m_managerObject = object->m_world->FindObject(object->m_managerName.m_chars);
    return true;
}

// 0x8026D010
void IThinkTUPlayer::Deactivate() {
    IThinkPlayer::Deactivate();
}

// 0x8026D030
void IThinkTUPlayer::NameAnimations() {
    m_anims[TU_ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[TU_ANIM_IDLE].m_name = "Idle";
    m_anims[TU_ANIM_HIT_BUTTONS].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[TU_ANIM_HIT_BUTTONS].m_name = "HitButtons";
    m_anims[TU_ANIM_HIT_BUTTONS].m_blendOutTime = 0.25f;
    m_anims[TU_ANIM_TURN_TO_MACHINE].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[TU_ANIM_TURN_TO_MACHINE].m_name = "TurnToMachine";
    m_anims[TU_ANIM_TURN_TO_MACHINE].m_blendOutTime = 0.25f;
    m_anims[TU_ANIM_TURN_TO_MACHINE_LOOP].m_flags = ANIM_CYCLE;
    m_anims[TU_ANIM_TURN_TO_MACHINE_LOOP].m_name = "TurnToMachineLoop";
    m_anims[TU_ANIM_WIN].m_flags = ANIM_CYCLE;
    m_anims[TU_ANIM_WIN].m_name = "Win";
    m_anims[TU_ANIM_LOSE].m_flags = ANIM_CYCLE;
    m_anims[TU_ANIM_LOSE].m_name = "Lose";
}

// 0x8026D110
void IThinkTUPlayer::CallScript(const String& a_function, int a_value) {
    IScript* script = IComponent::m_owner->m_script;
    if (gmCallScript::BeginObject(a_function.m_chars, &script->m_table, script->GetUserObject())) {
        gmCallScript::AddParamInt(a_value);
        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
        gmCallScript::End();
    }
}

// 0x8026D368
void IThinkTUPlayer::SetPlayerIndex(int a_playerIndex) {
    m_playerIndex = a_playerIndex;
}

// 0x8026D370
bool IThinkTUPlayer::IsButtonPressed() {
    Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
    if (pad != 0 && pad->JustPressed(TU_ACTION_PRESS)) {
        return true;
    }
    return false;
}

// 0x8026D40C
void IThinkTUPlayer::SetSeatingIndex(int a_seatingIndex) {
    m_seatingIndex = a_seatingIndex;
}

// 0x8026D414
void IThinkTUPlayer::NewRound() {
    m_combination = -1;
    m_result = TU_RESULT_NONE;
    SetState("Idle", true, 0.0f);
}

// 0x8026D488
void IThinkTUPlayer::EnterIdle() {
}

// 0x8026D48C
void IThinkTUPlayer::StepIdle(float a_dt) {
    m_animController.BeginUpdate(IComponent::m_owner->m_animate);
    m_anims[TU_ANIM_IDLE].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x8026D4D4
void IThinkTUPlayer::EnterRound() {
    m_pressState = TU_PRESS_WAITING;
    m_isDone = false;
    TUManager* managerObject = static_cast<TUManager*>(GetObject(m_managerObject));
    m_botPickTime = RandRange(0.2f, managerObject->m_pickTimeLimit);
}

// 0x8026D57C
// Takes a combination when it presses its button, then plays the animation of hitting it
void IThinkTUPlayer::StepRound(float a_dt) {
    GameObject* object = IComponent::m_owner;
    if (m_pressState == TU_PRESS_WAITING) {
        if (m_combination == -1) {
            if (IsPadControlled()) {
                Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
                if (pad != 0 && pad->JustPressed(TU_ACTION_PRESS)) {
                    CallOnCombinationChosen(GetTUManager(m_managerObject)->PickCombination());
                    m_pressState = TU_PRESS_HITTING;
                }
            } else if (GetTUManager(m_managerObject)->m_roundTime >= m_botPickTime) {
                CallOnCombinationChosen(GetTUManager(m_managerObject)->PickCombination());
                m_pressState = TU_PRESS_HITTING;
            }
        }
        m_animController.BeginUpdate(object->m_animate);
        m_anims[TU_ANIM_IDLE].m_weight = 1.0f;
        m_animController.EndUpdate();
    } else if (m_pressState == TU_PRESS_HITTING) {
        m_animController.BeginUpdate(object->m_animate);
        m_anims[TU_ANIM_HIT_BUTTONS].m_weight = 1.0f;
        m_animController.EndUpdate();
        float phase = m_anims[TU_ANIM_HIT_BUTTONS].GetPhase();
        if (phase > 0.95f) {
            m_pressState = TU_PRESS_WAITING;
            m_isDone = true;
        }
    }
}

// 0x8026D7D8
void IThinkTUPlayer::EnterRoundEnd() {
    m_result = TU_RESULT_NONE;
}

// 0x8026D7E4
// Plays the winning or losing animation once the result is in
void IThinkTUPlayer::StepRoundEnd(float a_dt) {
    m_animController.BeginUpdate(IComponent::m_owner->m_animate);
    if (m_result == TU_RESULT_WIN) {
        m_anims[TU_ANIM_WIN].m_weight = 1.0f;
    } else if (m_result == TU_RESULT_LOSE) {
        m_anims[TU_ANIM_LOSE].m_weight = 1.0f;
    } else {
        m_anims[TU_ANIM_IDLE].m_weight = 1.0f;
    }
    m_animController.EndUpdate();
}

// 0x8026D858
// TU_Player_GetWins(): the rounds it has won (the scripts don't call it)
int gmfTU_Player_GetWins(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkTUPlayer* player = static_cast<IThinkTUPlayer*>(object->m_think);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(player->m_wins);
    return GM_OK;
}

// 0x8026D8D0
// TU_Player_GetSeatingIndex(): its chair
int gmfTU_Player_GetSeatingIndex(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkTUPlayer* player = static_cast<IThinkTUPlayer*>(object->m_think);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(player->m_seatingIndex);
    return GM_OK;
}

gmFunctionEntry s_TU_PlayerLib[] = {
    { "TU_Player_GetWins", gmfTU_Player_GetWins },
    { "TU_Player_GetSeatingIndex", gmfTU_Player_GetSeatingIndex },
};

// 0x8026D948
void BindTUPlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_TU_PlayerLib, ARRAY_SIZE(s_TU_PlayerLib));
}
