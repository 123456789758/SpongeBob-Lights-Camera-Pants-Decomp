// Jig on the Brig: A dancer's think part: presses the buttons as the scrolling icons reach the hit
// marker (or plays the computer player), then dances, turning first if the dance's animation says so.
// The file name is made up (the original's isn't known). The SD_ function names are real
// (scripts), the rest made up.

#include "game/minigames/sandstadium/jigonthebrig/IThink_SD_Player.h"
#include "engine/system/GameLoop.h"
#include "engine/objects/GameObject.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/IMove.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/input/Input.h"
#include "engine/memory/EngineHeap.h"
#include "game/system/SBZone.h"
#include "game/UnlockIds.h"
#include "game/system/CallScriptFunction.h"
#include "engine/world/World.h"
#include "game/system/GameObjectType.h"
#include "gmMachine.h"
#include "engine/macros.h"
#include "engine/scripts/ScriptThis.h"
#include <math.h>
#include <new>
#include <stdio.h>
#include <string.h>

// How far each place turns for each kind of turn (SD_TURN_)
const float g_sdTurnAngles[SD_NUM_PLACES][SD_NUM_TURNS] = {
    {1.5707964f, 0.0f, 0.7853982f, 1.5707964f},
    {0.0f, -1.5707964f, -0.7853982f, -1.5707964f},
    {0.0f, -1.5707964f, -0.7853982f, -1.5707964f},
    {1.5707964f, 0.0f, 0.7853982f, 1.5707964f},
};

// The pad's cursor speed, and the least chance a computer player has of doing a set right
#pragma explicit_zero_data on
float g_sdCursorSpeed = 0.0f;
#pragma explicit_zero_data off
float g_sdMinChance = 0.01f;

// Turns two axes into each other by an angle (given as its cosine and sine)
static inline void TurnAxes(Vector3& a_first, Vector3& a_second, float a_cos, float a_sin) {
    float firstZ, firstY, negativeSin, firstX;
    negativeSin = -a_sin;
    firstX = a_first.x;
    a_first.x = firstX * a_cos + a_second.x * negativeSin;
    a_second.x = firstX * a_sin + a_second.x * a_cos;
    firstY = a_first.y;
    a_first.y = firstY * a_cos + a_second.y * negativeSin;
    a_second.y = firstY * a_sin + a_second.y * a_cos;
    firstZ = a_first.z;
    a_first.z = firstZ * a_cos + a_second.z * negativeSin;
    a_second.z = firstZ * a_sin + a_second.z * a_cos;
}

static inline void TurnRightAndAt(RwMatrixTag& a_matrix, float a_angle) {
    float sine = sin(a_angle);
    float cosine = cos(a_angle);
    TurnAxes(reinterpret_cast<Vector3&>(a_matrix.right), reinterpret_cast<Vector3&>(a_matrix.at),
             cosine, sine);
}

// Whether a button (through the pad's button map) went down this frame
static inline bool IsNewPress(Gamepad* a_pad, unsigned char a_button) {
    unsigned char bit = a_pad->m_buttonMap != 0 ? a_pad->m_buttonMap[a_button] : a_button;
    return (a_pad->m_buttons & (1 << bit)) != 0 && (a_pad->m_prevButtons & (1 << bit)) == 0;
}

// 0x802578C4
IThink_SD_Player::~IThink_SD_Player() {
}

// 0x80257968
IThink_SD_Player* CreateIThink_SD_Player(GameObject* a_object, ObjectData* a_data) {
    IThink_SD_Player* dancer = (IThink_SD_Player*)MemAlloc(sizeof(IThink_SD_Player), 0);
    new (dancer) IThink_SD_Player;
    SD_PlayerData* data = (SD_PlayerData*)a_data;
    dancer->SetOwner(a_object);
    dancer->SetUp(data, true);
    dancer->m_animController.m_fadingOutEvents = true;
    dancer->m_managerName = data->m_managerName;
    dancer->m_place = data->m_place;
    //! @bug: m_state hasn't been set yet. If the memory happens to hold 0 (SD_DANCER_SCRIPTED),
    //! SetState does nothing and the mover isn't set up for the script.
    dancer->SetState(SD_DANCER_SCRIPTED);
    BindSDPlayerLib(g_scriptMachine);
    return dancer;
}

// 0x80257A98
void IThink_SD_Player::Release() {
    this->~IThink_SD_Player();
    MemFree(this);
}

// 0x80257ADC
bool IThink_SD_Player::Activate() {
    bool result = IThinkPlayer::Activate();
    if (m_place < 0 || m_place > SD_NUM_PLACES - 1) {
        m_place = 0;
    }
    if (m_padIndex >= 0) {
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            pad->m_cursorSpeed = g_sdCursorSpeed > -1.0f ? g_sdCursorSpeed : -1.0f;
        }
    }
    IThinkPlayerObject* object = GetPlayerObject();
    GameObject* managerObject = object->m_world->FindObject(m_managerName);
    if (managerObject != 0 && managerObject->GetType() == GOT_SD_MANAGER) {
        m_manager = managerObject->m_handle;
        IThink_SD_Manager* manager = static_cast<IThink_SD_Manager*>(managerObject->m_think);
        if (manager != 0) {
            float difficulty = m_difficulty;
            GameObjectHandle handle = object->GetHandle();
            manager->AddDancer(handle, m_place, m_padIndex < 0, difficulty);
        }
    }
    return result;
}

// 0x80257BF0
void IThink_SD_Player::SetState(int a_state) {
    if (a_state != m_state) {
        IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
        mover->SetScriptFlags(0);
        mover->SetTopSpeed(0.0f);
        mover->SetFlags(0);
        switch (a_state) {
        case SD_DANCER_SCRIPTED:
            mover->SetScriptFlags(MOVE_OPT_UNSCALED);
            mover->SetTopSpeed(m_topSpeed);
            break;
        case SD_DANCER_IDLE:
        case SD_DANCER_PRESS:
        case SD_DANCER_DANCE:
            break;
        }
        m_state = a_state;
    }
}

// 0x80257CCC
void IThink_SD_Player::Update(float a_dt) {
    switch (m_state) {
    case SD_DANCER_SCRIPTED:
        UpdateScripted();
        break;
    case SD_DANCER_IDLE:
        UpdateIdle();
        break;
    case SD_DANCER_PRESS:
        UpdatePresses();
        break;
    case SD_DANCER_DANCE:
        UpdateDance(a_dt);
        break;
    }
    UpdateEffects(a_dt);
}

// 0x80257D60
void IThink_SD_Player::UpdateScripted() {
    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
    m_anims[SD_ANIM_IDLE].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x80257DA8
void IThink_SD_Player::UpdateIdle() {
    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
    m_anims[SD_ANIM_IDLE].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x80257DF0
void IThink_SD_Player::UpdatePresses() {
    IAnimate* animate = GetPlayerObject()->m_animate;
    if (m_padIndex >= 0 && m_set.m_nextResult < (int)m_set.m_buttons.m_size) {
        int button = ReadButton();
        if (button >= 0) {
            SD_Button& next = m_set.GetButton(m_set.m_nextResult);
            if (next.m_result == SD_RESULT_NONE) {
                if (m_set.m_nextResult == m_set.m_openButton) {
                    if (next.m_isOpen) {
                        if (button == next.m_button) {
                            RecordResult(SD_RESULT_CORRECT);
                        } else {
                            RecordResult(SD_RESULT_WRONG);
                        }
                    } else {
                        RecordResult(SD_RESULT_EARLY);
                    }
                } else {
                    RecordResult(SD_RESULT_EARLY);
                }
            }
        }
    }
    m_animController.BeginUpdate(animate);
    m_anims[SD_ANIM_IDLE].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x80257EE8
int IThink_SD_Player::ReadButton() {
    int button = -1;
    Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
    if (pad != 0) {
        // the face buttons
        for (int i = SD_BUTTON_FIRST_FACE; i < SD_NUM_BUTTON_KINDS; i++) {
            if (IsNewPress(pad, i + SD_ACTION_FIRST)) {
                button = i;
            }
        }
        // a new tilt of the stick is an arrow
        float stickX = pad->GetAxis(0) / 127.0f;
        float stickY = pad->GetAxis(1) / 127.0f;
        bool isTilted = false;
        if (stickX < -0.8f) {
            isTilted = true;
            if (!m_isStickHeld) {
                button = SD_BUTTON_LEFT;
                m_isStickHeld = true;
            }
        } else if (stickX > 0.8f) {
            isTilted = true;
            if (!m_isStickHeld) {
                button = SD_BUTTON_RIGHT;
                m_isStickHeld = true;
            }
        }
        if (stickY < -0.8f) {
            isTilted = true;
            if (!m_isStickHeld) {
                button = SD_BUTTON_UP;
                m_isStickHeld = true;
            }
        } else if (stickY > 0.8f) {
            isTilted = true;
            if (!m_isStickHeld) {
                button = SD_BUTTON_DOWN;
                m_isStickHeld = true;
            }
        }
        if (m_isStickHeld && !isTilted) {
            m_isStickHeld = false;
        }
    }
    return button;
}

// 0x8025815C
void IThink_SD_Player::UpdateDance(float a_dt) {
    IThinkPlayerObject* object = GetPlayerObject();
    IAnimate* animate = object->m_animate;
    m_turnElapsed += a_dt;
    m_animController.BeginUpdate(animate);
    float turnTime = 0.0f;
    GameObject* managerObject = GetObject(m_manager);
    if (managerObject != 0 && managerObject->m_think != 0) {
        turnTime = static_cast<IThink_SD_Manager*>(managerObject->m_think)->m_turnTime;
    }
    if (m_danceStep == SD_STEP_TURN) {
        m_anims[SD_ANIM_IDLE].m_weight = 1.0f;
        Matrix matrix = object->m_frame->modelling;
        if (turnTime < 1e-6f || m_turnElapsed > turnTime) {
            TurnRightAndAt(matrix, g_sdTurnAngles[m_place][m_turnKind] - m_turnedAngle);
            m_danceStep = SD_STEP_DANCE;
        } else {
            float angle = a_dt * g_sdTurnAngles[m_place][m_turnKind] / turnTime;
            TurnRightAndAt(matrix, angle);
            m_turnedAngle += angle;
        }
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(object->m_frame, &matrix, 0);
    } else if (m_danceStep == SD_STEP_DANCE) {
        GetAnim(m_move).m_weight = 1.0f;
        AnimInstance* blend = GetAnim(m_move).m_blend;
        float phase = blend != 0 ? blend->GetPhase() : 0.0f;
        if (phase > 0.95f) {
            if (m_turnKind != SD_TURN_NONE) {
                m_turnElapsed = 0.0f;
                m_danceStep = SD_STEP_TURN_BACK;
                m_turnedAngle = 0.0f;
            } else {
                SetState(SD_DANCER_IDLE);
            }
        }
    } else if (m_danceStep == SD_STEP_TURN_BACK) {
        m_anims[SD_ANIM_IDLE].m_weight = 1.0f;
        Matrix matrix = object->m_frame->modelling;
        if (turnTime < 1e-6f || m_turnElapsed > turnTime) {
            TurnRightAndAt(matrix, -g_sdTurnAngles[m_place][m_turnKind] - m_turnedAngle);
            m_danceStep = SD_STEP_DANCE;
            m_turnedAngle = 0.0f;
            SetState(SD_DANCER_IDLE);
        } else {
            float angle = a_dt * -g_sdTurnAngles[m_place][m_turnKind] / turnTime;
            TurnRightAndAt(matrix, angle);
            m_turnedAngle += angle;
        }
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(object->m_frame, &matrix, 0);
    }
    m_animController.EndUpdate();
}

// 0x802587EC
void IThink_SD_Player::StartDance(int a_move) {
    m_turnElapsed = 0.0f;
    m_turnedAngle = 0.0f;
    m_danceStep = SD_STEP_DANCE;
    m_turnKind = SD_TURN_NONE;
    m_move = a_move;
    if (m_isDebugDance) {
        m_numDebugDances++;
#if JIG_TEST_DANCE
        // the test's moves come in order, but their numbers never get here
        m_move = m_numDebugDances;
#endif
        if (m_state != SD_DANCER_IDLE) {
            return;
        }
    } else {
        GameObject* managerObject = GetObject(m_manager);
        if (managerObject != 0) {
            IThink_SD_Manager* manager = static_cast<IThink_SD_Manager*>(managerObject->m_think);
            if (manager != 0) {
                int bonus = 0;
                if (m_set.m_result == SD_RESULT_LATE) {
                    m_move = SD_ANIM_MISSED;
                    manager->CountMove(m_place, false, &bonus);
                } else if (m_set.m_result == SD_RESULT_EARLY) {
                    m_move = SD_ANIM_MISSED;
                    manager->CountMove(m_place, false, &bonus);
                } else if (m_set.m_result == SD_RESULT_CORRECT) {
                    // each dancer gets its own small dance
                    if (m_move >= 1 && m_move <= 4) {
                        m_move = SD_PickMove(1, 4, m_lastMove);
                    }
                    m_lastMove = m_move;
                    AddToScore(manager->CountMove(m_place, true, &bonus), true);
                    if (bonus > 0) {
                        AddToScore(bonus, false);
                    }
                } else if (m_set.m_result == SD_RESULT_WRONG) {
                    m_move = SD_ANIM_WRONG;
                    manager->CountMove(m_place, false, &bonus);
                } else {
                    return;
                }
            }
        }
    }
    AnimClip* clip = GetAnim(m_move).m_anim;
    if (clip != 0) {
        String event("");
        for (unsigned int i = 0; i < clip->m_events.m_size; i++) {
            event = clip->m_events.m_data[i].m_name;
            if (strcmp(event.CStr(), "clockwise") == 0) {
                m_danceStep = SD_STEP_TURN;
                m_turnKind = SD_TURN_CLOCKWISE;
                break;
            }
            if (strcmp(event.CStr(), "anticlockwise") == 0) {
                m_danceStep = SD_STEP_TURN;
                m_turnKind = SD_TURN_ANTICLOCKWISE;
                break;
            }
            if (strcmp(event.CStr(), "center") == 0) {
                m_danceStep = SD_STEP_TURN;
                m_turnKind = SD_TURN_CENTER;
                break;
            }
            if (strcmp(event.CStr(), "opposite") == 0) {
                m_danceStep = SD_STEP_TURN;
                m_turnKind = SD_TURN_OPPOSITE;
                break;
            }
        }
    }
    SD_CallScript(GetPlayerObject(), "OnDanceStart", m_move);
    SetState(SD_DANCER_DANCE);
}

// 0x80258B30
void IThink_SD_Player::RecordResult(int a_result) {
    String name("");
    GameObject* managerObject = GetObject(m_manager);
    if (managerObject != 0 && managerObject->m_think != 0) {
        name = static_cast<IThink_SD_Manager*>(managerObject->m_think)->GetIconName(
            m_set.GetButton(m_set.m_nextResult).m_icon);
    }
    SD_CallScript(GetPlayerObject(), "OnButtonResult", a_result, name);
    m_set.GetButton(m_set.m_nextResult).m_result = a_result;
    m_set.m_nextResult++;
    if (m_set.m_result == SD_RESULT_NONE || m_set.m_result == SD_RESULT_CORRECT) {
        m_set.m_result = a_result;
    }
    if (m_set.m_result == SD_RESULT_CORRECT && m_set.m_nextResult == (int)m_set.m_buttons.m_size) {
        CallScriptFunction(GetPlayerObject(), "OnAllButtonsCorrect");
    }
}

// 0x80258C70
void IThink_SD_Player::StartSet() {
    m_set.m_buttons.Clear();
    m_set.m_result = SD_RESULT_NONE;
    m_set.m_nextResult = 0;
    m_set.m_openButton = 0;
    m_computerResult = SD_RESULT_CORRECT;
    if (m_padIndex < 0) {
        // the crv_0033_botintelligence curve gives the chance of doing the set right
        float chance = GetCurveValue(1, false, m_difficulty);
        float least = g_sdMinChance;
        chance = least > chance ? least : chance;
        if (RandRange(0.0f, 1.0f) > chance) {
            if (RandRange(0.0f, 1.0f) < 0.5f) {
                m_computerResult = SD_RESULT_LATE;
            } else {
                m_computerResult = SD_RESULT_WRONG;
            }
        } else {
            m_computerResult = SD_RESULT_CORRECT;
        }
    }
    if (!m_isDebugDance) {
        SetState(SD_DANCER_PRESS);
    }
}

// 0x80258E28
void IThink_SD_Player::OpenButton(int a_button) {
    if (m_state == SD_DANCER_PRESS) {
        m_set.GetButton(m_set.m_openButton).m_button = a_button;
        m_set.GetButton(m_set.m_openButton).m_isOpen = true;
    }
}

// 0x80258E64
void IThink_SD_Player::CloseButton() {
    if (m_set.GetButton(m_set.m_openButton).m_result == SD_RESULT_NONE) {
        RecordResult(SD_RESULT_LATE);
    }
    m_set.GetButton(m_set.m_openButton).m_isOpen = false;
    m_set.m_openButton++;
}

// 0x80258ED0
void IThink_SD_Player::PressForComputer(int a_button) {
    if (m_padIndex < 0) {
        // only the first button can fail (a late one is left to CloseButton)
        if (m_set.m_nextResult == 0) {
            if (m_computerResult == SD_RESULT_CORRECT) {
                RecordResult(SD_RESULT_CORRECT);
            } else if (m_computerResult == SD_RESULT_WRONG) {
                RecordResult(SD_RESULT_WRONG);
            }
        } else {
            RecordResult(SD_RESULT_CORRECT);
        }
    }
}

// 0x80258F38
void IThink_SD_Player::AddButton(int a_icon) {
    SD_Button& button = m_set.m_buttons.AddNew();
    button.m_result = SD_RESULT_NONE;
    button.m_isOpen = false;
    button.m_button = -1;
    button.m_icon = a_icon;
}

// 0x80258FBC
void IThink_SD_Player::AddToScore(int a_points, bool a_notify) {
    m_score += a_points;
    if (m_score < 0) {
        m_score = 0;
    }
    if (a_notify) {
        SD_CallScript(GetPlayerObject(), "OnScore", m_score, a_points);
    }
}

// 0x80259024
void IThink_SD_Player::NameAnimations() {
    m_anims[SD_ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[SD_ANIM_IDLE].m_name = "Idle";
    for (int i = SD_ANIM_FIRST_DANCE; i <= SD_ANIM_LAST_DANCE; i++) {
        char name[16];
        sprintf(name, "Dance%d", i);
        m_anims[i].m_flags = ANIM_BLEND_OUT_AFTER;
        m_anims[i].m_name = name;
        m_anims[i].m_blendOutTime = 0.1f;
    }
    m_anims[SD_ANIM_WRONG].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[SD_ANIM_WRONG].m_name = "Wrong";
    m_anims[SD_ANIM_WRONG].m_blendOutTime = 0.1f;
    m_anims[SD_ANIM_MISSED].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[SD_ANIM_MISSED].m_name = "Missed";
    m_anims[SD_ANIM_MISSED].m_blendOutTime = 0.1f;
}

// 0x80259110
void IThink_SD_Player::OnAnimationEvent(AnimControllerEntry* a_anim, const char* a_event) {
    IThinkPlayer::OnAnimationEvent(a_anim, a_event);
    String name(a_event);
    name.ToLower();
    if (strcmp(name.CStr(), "clap") == 0 || strcmp(name.CStr(), "slap") == 0 ||
        strcmp(name.CStr(), "jump") == 0 ||
        strcmp(name.CStr(), "footstep") == 0) {
        SD_CallScript(GetPlayerObject(), "OnPlayAnimSound", name, m_place);
    }
}

// The dancer's think part of the object a script function was called on (NULL if it isn't one)
static inline IThink_SD_Player* GetThisDancer(gmThread* a_thread) {
    GameObject* object = GetThisObject(a_thread);
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_SD_PLAYER) {
        return 0;
    }
    return static_cast<IThink_SD_Player*>(object->m_think);
}

// Named after their script functions (real); the gmf prefix is made up

// 0x802591F4
// SD_AddToScore(points); no script calls it
int gmfSD_AddToScore(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(points, 0);
    IThink_SD_Player* dancer = GetThisDancer(a_thread);
    if (dancer == 0) {
        return GM_EXCEPTION;
    }
    dancer->AddToScore(points, true);
    return GM_OK;
}

// 0x802592C8
// SD_GetScore(); no script calls it
int gmfSD_GetScore(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_SD_Player* dancer = GetThisDancer(a_thread);
    if (dancer == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(dancer->m_score);
    return GM_OK;
}

// 0x802593A8
int gmfSD_ScriptedStateEnable(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_SD_Player* dancer = GetThisDancer(a_thread);
    if (dancer == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(on, 0);
    if (on == 0) {
        dancer->SetState(SD_DANCER_IDLE);
    } else {
        dancer->SetState(SD_DANCER_SCRIPTED);
    }
    return GM_OK;
}

gmFunctionEntry s_SD_PlayerLib[] = {
    {"SD_AddToScore", gmfSD_AddToScore},
    {"SD_GetScore", gmfSD_GetScore},
    {"SD_ScriptedStateEnable", gmfSD_ScriptedStateEnable},
};

// 0x80259588
void BindSDPlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_SD_PlayerLib, ARRAY_SIZE(s_SD_PlayerLib));
}
