// Flippin' Out: The players' think part: moves a character between its bench's three positions, catches
// passed food and flips it, by pad or computer, and reports to the script. Also the players' script
// functions.
// The file name is made up (the original's isn't known). The script parts of the gmf names are real,
// the other names made up.
#include "game/minigames/krustykrab/flippinout/IThink_PM_Player.h"
#include "game/minigames/krustykrab/flippinout/IThink_PM_BurgerManager.h"
#include "game/util/RenderMatrix.h"
#include "engine/objects/parts/Module.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/IMove.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/Zone.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmArrayLib.h"
#include <math.h>
#include "game/UnlockIds.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include "engine/scripts/ScriptThis.h"

// The actions on the pad's button map that flip
enum {
    PM_ACTION_PASS = 0x34,      // A: over to the partner
    PM_ACTION_FLICK = 0x35,     // B and X: a chum burger away
    PM_ACTION_FLICK_ALT = 0x36
};

// Kept at -1 or more
static inline void SetCursorSpeed(Gamepad* a_pad, const float& a_speed) {
    a_pad->m_cursorSpeed = a_speed > -1.0f ? a_speed : -1.0f;
}

static bool JustPressed(Gamepad* a_pad, int a_action) {
    unsigned char mapped = a_pad->m_buttonMap != 0 ? a_pad->m_buttonMap[a_action] : a_action;
    int bit = 1 << mapped;
    return (a_pad->m_buttons & bit) != 0 && (a_pad->m_prevButtons & bit) == 0;
}

// 0x801090C0
IThink_PM_Player::~IThink_PM_Player() {
}

// 0x80109184
IThink* CreateIThink_PM_Player(GameObject* a_object, ObjectData* a_data) {
    IThink_PM_Player* player = (IThink_PM_Player*)MemAlloc(sizeof(IThink_PM_Player), 0);
    new (player) IThink_PM_Player;
    PMPlayerData* data = static_cast<PMPlayerData*>(a_data);
    player->SetOwner(a_object);
    player->SetUp(reinterpret_cast<IThinkPlayerData*>(data), true);
    player->m_standBack = data->m_standBack;
    player->m_standDrop = data->m_standDrop;
    player->m_moveTime = data->m_moveTime;
    player->m_moveEase = data->m_moveEase;
    player->m_moveStretch = data->m_moveStretch;
    player->m_managerName = data->m_managerName;
    player->m_bench = data->m_bench;
    player->m_handForward = data->m_handForward;
    player->m_handHeight = data->m_handHeight;
    player->m_catchRadius = data->m_catchRadius;
    player->m_handBone = data->m_handBone;
    player->m_spatulaName = data->m_spatulaName;
    player->m_computer.m_thinkRate = data->m_thinkRate;
    player->m_computer.m_moveDelay = data->m_moveDelay;
    BindPMLib(g_scriptMachine);
    return player;
}

// 0x80109334
void IThink_PM_Player::Release() {
    this->~IThink_PM_Player();
    MemFree(this);
}

// 0x80109378
// Sets up the pad, or the computer player's skill
bool IThink_PM_Player::Activate() {
    bool isActive = IThinkPlayer::Activate();
    static_cast<IMoveBiPed*>(GetOwner()->m_move)->SetGravityEnabled(false);
    if (m_bench < 0 || m_bench > 1) {
        m_bench = 0;
    }
    if (m_padIndex >= 0) {
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            SetCursorSpeed(pad, 0.0f);
        }
    } else {
        m_computer.m_thinkRate *= 1.0f + GetCurveValue(0, 0, m_difficulty);
        if (m_computer.m_thinkRate < 0.1f) {
            m_computer.m_thinkRate = 0.1f;
        }
        m_computer.m_badFoodChance = (1.0f + GetCurveValue(1, 0, m_difficulty)) / 2.0f;
    }
    return isActive;
}

// Works out where to stand for a position (offset from it in its own axes); a_matrix is left there
inline void IThink_PM_Player::SetStandPoint(IThink_PM_BurgerManager* a_manager, int a_pos, const Vector3& a_offset,
                                            RenderMatrix& a_matrix) {
    a_matrix = a_manager->GetPosMatrix(m_bench, a_pos);
    a_matrix.m_matrix.pos.x += a_matrix.m_matrix.right.x * a_offset.x + a_matrix.m_matrix.up.x * a_offset.y +
                               a_matrix.m_matrix.at.x * a_offset.z;
    a_matrix.m_matrix.pos.y += a_matrix.m_matrix.right.y * a_offset.x + a_matrix.m_matrix.up.y * a_offset.y +
                               a_matrix.m_matrix.at.y * a_offset.z;
    a_matrix.m_matrix.pos.z += a_matrix.m_matrix.right.z * a_offset.x + a_matrix.m_matrix.up.z * a_offset.y +
                               a_matrix.m_matrix.at.z * a_offset.z;
    m_standPoints[a_pos] = Vector3(a_matrix.m_matrix.pos);
}

// 0x8010949C
// It ends up standing at the middle position, holding its spatula
void IThink_PM_Player::Start() {
    GameObject* managerObject = GetOwner()->m_world->FindObject(m_managerName);
    if (managerObject != 0 && managerObject->GetType() == GOT_PM_BURGER_MANAGER) {
        IThink_PM_BurgerManager* manager = static_cast<IThink_PM_BurgerManager*>(managerObject->m_think);
        if (manager != 0 && manager->m_isActive) {
            m_manager = managerObject->m_handle;
            GameObjectHandle self = GetOwner()->m_handle;
            manager->SetPlayer(self, m_bench);
            RenderMatrix matrix;
            Vector3 offset(0.0f, -m_standDrop, -m_standBack);
            SetStandPoint(manager, 0, offset, matrix);
            SetStandPoint(manager, 1, offset, matrix);
            ::SetObjectTransform(GetOwner(), matrix);
            SetStandPoint(manager, 2, offset, matrix);
            GameObject* spatula = GetOwner()->m_world->CreateObject(m_spatulaName, 0,
                                                                    GetOwner()->m_zones[0]->m_data->m_name, true);
            if (spatula != 0) {
                Matrix boneMatrix = spatula->m_frame->modelling;
                GetOwner()->GetOrCreateHierarchy()->GetBoneMatrix(m_handBone, &boneMatrix);
                boneMatrix.flags &= ~MATRIX_IDENTITY;
                RwFrameTransform(spatula->m_frame, &boneMatrix, 0);
                GetOwner()->GetOrCreateHierarchy()->AddChild(spatula->GetOrCreateHierarchy(), m_handBone);
            }
            SetState(m_pendingState, true);
        }
    }
    UpdateAnimations(GetOwner()->m_move, GetOwner()->m_animate);
}

// 0x80109A0C
void IThink_PM_Player::SetState(int a_state, bool a_isForced) {
    if (a_state == PM_PLAYER_STARTING) {
        a_state = PM_PLAYER_WAITING;
    }
    if (!a_isForced && m_state == PM_PLAYER_STARTING) {
        m_pendingState = a_state;
        return;
    }
    if (a_state != m_state) {
        switch (a_state) {
        case PM_PLAYER_WAITING:
            m_isBusy = false;
            break;
        case PM_PLAYER_SCRIPTED: {
            m_stateBeforeScript = m_state;
            IMove* move = GetOwner()->m_move;
            move->SetScriptFlags(0);
            move->SetFlags(0);
            break;
        }
        }
        m_state = a_state;
    }
}

// 0x80109AE0
void IThink_PM_Player::Update(float a_dt) {
    m_computer.m_moveTimer += a_dt;
    switch (m_state) {
    case PM_PLAYER_STARTING:
        Start();
        break;
    case PM_PLAYER_WAITING:
        UpdateWaiting(a_dt);
        break;
    case PM_PLAYER_SCRIPTED:
        UpdateScripted();
        break;
    case PM_PLAYER_MOVING:
        UpdateMoving(a_dt);
        break;
    }
    UpdateEffects(a_dt);
}

// 0x80109B84
// Where food passed to a position is aimed
Vector3 IThink_PM_Player::GetCatchPos(int a_pos) {
    return GetHandPos(a_pos);
}

// 0x80109BDC
// Nothing is caught or dropped while it's moving
int IThink_PM_Player::CheckCatch(Vector3* a_pos, int a_type) {
    int result = PM_CATCH_NONE;
    if (m_state != PM_PLAYER_MOVING) {
        Vector3 hand = GetHandPos(-1);
        if (a_pos->y < 0.0f) {
            result = PM_CATCH_DROPPED;
            if (a_type == PM_FOOD_KRABBY_PATTIE) {
                m_consecCatches = 0;
                GameObject* owner = GetOwner();
                IScript* script = owner->m_script;
                if (script != 0 && gmCallScript::BeginObject("OnDropKrabbyPattie", &script->m_table,
                                                             script->GetUserObject(), true)) {
                    gmCallScript::Thread()->m_user = (int)owner;
                    gmCallScript::End();
                }
            }
            m_computer.m_queue.Pop();
        } else {
            if (a_pos->y < hand.y) {
                a_pos->y = hand.y;
            }
            hand -= *a_pos;
            if (sqrtf(hand.LengthSquared()) < m_catchRadius) {
                m_computer.m_queue.Pop();
                result = PM_CATCH_CAUGHT;
            } else {
                for (int i = 0; i < 3; i++) {
                    Vector3 toFood = GetHandPos(i);
                    toFood -= *a_pos;
                    if (sqrtf(toFood.LengthSquared()) < m_catchRadius) {
                        result = PM_CATCH_IN_REACH;
                        break;
                    }
                }
            }
        }
    }
    return result;
}

// 0x8010A16C
// The score doesn't go below 0; calls the script's OnScore
void IThink_PM_Player::AddToScore(int a_points) {
    if (a_points != 0) {
        m_score += a_points;
        if (m_score < 0) {
            m_score = 0;
        }
        GameObject* owner = GetOwner();
        IScript* script = owner->m_script;
        if (script != 0 && gmCallScript::BeginObject("OnScore", &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)owner;
            gmCallScript::AddParamInt(m_score);
            gmCallScript::AddParamInt(a_points);
            gmCallScript::End();
        }
    }
}

// 0x8010A428
// The computer player queues where to go; for a chum burger it may queue nothing to go to
void IThink_PM_Player::QueueMove(int a_pos, bool a_isBadFood) {
    if (a_isBadFood && RandRange(0.0f, 1.0f) < m_computer.m_badFoodChance) {
        a_pos = -1;
    }
    m_computer.m_queue.Push(a_pos);
}

// 0x8010A4F4
// The stick moves it one position per push
void IThink_PM_Player::UpdateWaiting(float a_dt) {
    IAnimate* anim = GetOwner()->m_animate;
    IMove* move = GetOwner()->m_move;
    if (m_padIndex >= 0) {
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            float stick = (float)pad->GetAxis(0) / 127.0f;
            float direction;
            if (fabsf(stick) > 0.5f) {
                if (!m_isStickHeld) {
                    m_isStickHeld = true;
                    direction = stick < 0.0f ? -1.0f : 1.0f;
                } else {
                    direction = 0.0f;
                }
            } else {
                direction = 0.0f;
                m_isStickHeld = false;
            }
            if (fabsf(direction) > 0.5f) {
                if (direction > 0.0f) {
                    ChangeBenchPos(false);
                } else {
                    ChangeBenchPos(true);
                }
            }
            if (!m_isBusy) {
                if (JustPressed(pad, PM_ACTION_PASS)) {
                    Flip(true);
                }
                if (JustPressed(pad, PM_ACTION_FLICK) || JustPressed(pad, PM_ACTION_FLICK_ALT)) {
                    Flip(false);
                }
            }
        } else {
            move->SetFlags(0);
        }
    } else {
        UpdateComputer(a_dt);
    }
    UpdateAnimations(move, anim);
}

// 0x8010A764
// The computer player: when it's time to think, it goes to food ready on its bench and flips it;
// else it goes where food flying to it comes down. With nothing to do it now and then wanders
void IThink_PM_Player::UpdateComputer(float a_dt) {
    m_computer.m_thinkTimer += a_dt;
    if (m_isBusy) {
        return;
    }
    if (m_computer.m_thinkTimer > 1.0f / m_computer.m_thinkRate) {
        int pos = -1;
        int type = PM_FOOD_KRABBY_PATTIE;
        bool isFound = false;
        GameObject* managerObject = GetObject(m_manager);
        if (managerObject != 0 && managerObject->GetType() == GOT_PM_BURGER_MANAGER) {
            IThink_PM_BurgerManager* manager = static_cast<IThink_PM_BurgerManager*>(managerObject->m_think);
            if (manager != 0) {
                isFound = manager->FindReadyFood(m_bench, &pos, &type);
            }
        }
        if (isFound) {
            if (pos > m_benchPos) {
                ChangeBenchPos(false);
                return;
            }
            if (pos < m_benchPos) {
                ChangeBenchPos(true);
                return;
            }
            m_computer.m_thinkTimer = 0.0f;
            // A higher chance passes a chum burger on more often here, but in QueueMove it
            // keeps away from one coming to it more often
            if (type == PM_FOOD_CHUM_BURGER && RandRange(0.0f, 1.0f) > m_computer.m_badFoodChance) {
                Flip(false);
                return;
            }
            Flip(true);
            return;
        }
        float roll = RandRange(0.0f, 1.0f);
        if (roll < 0.05f) {
            ChangeBenchPos(true);
            return;
        }
        if (roll < 0.1f) {
            ChangeBenchPos(false);
        }
    } else {
        int target = -1;
        if (m_computer.m_queue.m_first != 0) {
            target = m_computer.m_queue.m_first->m_pos;
        }
        if (target >= 0) {
            if (target > m_benchPos) {
                ChangeBenchPos(false);
                return;
            }
            if (target < m_benchPos) {
                ChangeBenchPos(true);
            }
        } else {
            float roll = RandRange(0.0f, 1.0f);
            if (roll < 0.05f) {
                ChangeBenchPos(true);
                return;
            }
            if (roll < 0.1f) {
                ChangeBenchPos(false);
            }
        }
    }
}

// 0x8010AA1C
void IThink_PM_Player::UpdateScripted() {
    UpdateAnimations(GetOwner()->m_move, GetOwner()->m_animate);
}

// 0x8010AA48
void IThink_PM_Player::UpdateMoving(float a_dt) {
    IAnimate* anim = GetOwner()->m_animate;
    IMove* move = GetOwner()->m_move;
    if (UpdateMove(a_dt)) {
        if (m_state != PM_PLAYER_SCRIPTED) {
            if (m_state == PM_PLAYER_STARTING) {
                m_pendingState = PM_PLAYER_WAITING;
            } else if (m_state != PM_PLAYER_WAITING) {
                m_isBusy = false;
                m_state = PM_PLAYER_WAITING;
            }
        }
    }
    UpdateAnimations(move, anim);
}

// 0x8010AADC
// One position along the bench, if there is one; calls the script's OnStartMove
void IThink_PM_Player::ChangeBenchPos(bool a_isLeft) {
    if ((!a_isLeft || m_benchPos != 0) && (a_isLeft || m_benchPos != 2)) {
        // the computer player waits between moves
        if (m_padIndex < 0) {
            if (m_computer.m_moveTimer < m_computer.m_moveDelay) {
                return;
            }
            m_computer.m_moveTimer = 0.0f;
        }
        m_previousPos = m_benchPos;
        if (a_isLeft) {
            m_benchPos--;
        } else {
            m_benchPos++;
        }
        StartMove(&m_standPoints[m_previousPos], &m_standPoints[m_benchPos], m_moveTime, m_moveStretch, m_moveEase);
        GameObject* owner = GetOwner();
        IScript* script = owner->m_script;
        if (script != 0 && gmCallScript::BeginObject("OnStartMove", &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)owner;
            gmCallScript::End();
        }
        m_isBusy = false;
        m_isFlipping = false;
        if (m_state == PM_PLAYER_STARTING) {
            m_pendingState = PM_PLAYER_MOVING;
            return;
        }
        if (m_state != PM_PLAYER_MOVING) {
            m_state = PM_PLAYER_MOVING;
        }
    }
}

// 0x8010ADD4
// Flips the food at its position (the flip animation plays even if there's none); calls the script's
// OnFlip
void IThink_PM_Player::Flip(bool a_isPass) {
    GameObject* managerObject = GetObject(m_manager);
    if (managerObject != 0 && managerObject->GetType() == GOT_PM_BURGER_MANAGER) {
        IThink_PM_BurgerManager* manager = static_cast<IThink_PM_BurgerManager*>(managerObject->m_think);
        if (manager != 0) {
            int score = 0;
            int result = manager->Flip(m_bench, m_benchPos, a_isPass, &score);
            if (result == PM_FLIP_NOT_ALLOWED) {
                return;
            }
            AddToScore(score);
            if (result == PM_FLIP_FLICKED || result == PM_FLIP_NOTHING_TO_FLICK) {
                m_isFlickingAway = true;
            } else {
                m_isFlickingAway = false;
            }
            bool isFlipped = true;
            if (result != PM_FLIP_PASSED && result != PM_FLIP_FLICKED) {
                isFlipped = false;
            }
            GameObject* const owner = GetOwner();
            IScript* script = owner->m_script;
            if (script != 0 && gmCallScript::BeginObject("OnFlip", &script->m_table, script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)owner;
                gmCallScript::AddParamString(m_managerName);
                gmCallScript::AddParamInt(m_bench);
                gmCallScript::AddParamInt(m_benchPos);
                gmCallScript::AddParamInt(isFlipped ? 1 : 0);
                gmCallScript::AddParamInt(m_isFlickingAway && isFlipped ? 1 : 0);  // a chum burger went
                gmCallScript::End();
            }
        }
    }
    m_isBusy = true;
    m_isFlipping = true;
}

// 0x8010B254
// Scores for a catch and calls the script's OnCatch; not while the script has control
void IThink_PM_Player::Catch(int a_score, int a_type) {
    if (m_state != PM_PLAYER_SCRIPTED) {
        m_isCatching = true;
        if (a_type == PM_FOOD_KRABBY_PATTIE) {
            m_consecCatches++;
        } else {
            m_consecCatches = 0;
        }
        AddToScore(a_score);
        GameObject* owner = GetOwner();
        IScript* script = owner->m_script;
        if (script != 0 && gmCallScript::BeginObject("OnCatch", &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)owner;
            gmCallScript::AddParamInt(a_type);
            gmCallScript::AddParamInt(m_consecCatches);
            gmCallScript::AddParamInt(a_score);
            gmCallScript::End();
        }
    }
}

// 0x8010B56C
// Cooking, unless it's flipping (to the side the food goes) or catching
void IThink_PM_Player::UpdateAnimations(IMove* a_move, IAnimate* a_anim) {
    if (m_isFlipping) {
        float phase;
        if ((m_bench == 1 && !m_isFlickingAway) || (m_bench == 0 && m_isFlickingAway)) {
            phase = m_anims[PM_ANIM_FLIP_L].GetPhase();
        } else {
            phase = m_anims[PM_ANIM_FLIP_R].GetPhase();
        }
        if (phase > 0.5f) {
            m_isBusy = false;
        }
        if (phase > 0.9f || (phase < 0.5f && !m_isBusy)) {
            m_isFlipping = false;
        }
    } else if (m_isCatching) {
        if (m_anims[PM_ANIM_CATCH].GetPhase() > 0.9f) {
            m_isCatching = false;
        }
    }
    m_animController.BeginUpdate(a_anim);
    if (m_isFlipping) {
        if ((m_bench == 1 && !m_isFlickingAway) || (m_bench == 0 && m_isFlickingAway)) {
            m_isCatching = false;
            if (m_anims[PM_ANIM_FLIP_L].m_blend == 0) {
                m_animController.FadeOutAll(0.01f);
            }
            m_anims[PM_ANIM_FLIP_L].m_weight = 1.0f;
        } else {
            m_isCatching = false;
            if (m_anims[PM_ANIM_FLIP_R].m_blend == 0) {
                m_animController.FadeOutAll(0.01f);
            }
            m_anims[PM_ANIM_FLIP_R].m_weight = 1.0f;
        }
    } else if (m_isCatching) {
        if (m_anims[PM_ANIM_CATCH].m_blend == 0) {
            m_animController.FadeOutAll(0.01f);
        }
        m_anims[PM_ANIM_CATCH].m_weight = 1.0f;
    } else {
        m_anims[PM_ANIM_COOK].m_weight = 1.0f;
    }
    m_animController.EndUpdate();
}

// 0x8010B784
void IThink_PM_Player::NameAnimations() {
    m_anims[PM_ANIM_COOK].m_flags = ANIM_CYCLE;
    m_anims[PM_ANIM_COOK].m_name = "Cook";
    m_anims[PM_ANIM_CATCH].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[PM_ANIM_CATCH].m_name = "Catch";
    m_anims[PM_ANIM_CATCH].m_fadeOutTime = 0.25f;
    m_anims[PM_ANIM_FLIP_L].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[PM_ANIM_FLIP_L].m_name = "Flip_L";
    m_anims[PM_ANIM_FLIP_L].m_fadeOutTime = 0.05f;
    m_anims[PM_ANIM_FLIP_R].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[PM_ANIM_FLIP_R].m_name = "Flip_R";
    m_anims[PM_ANIM_FLIP_R].m_fadeOutTime = 0.05f;
}

gmFunctionEntry s_PMLib[] = {
    {"PM_GetScore", gmfPM_GetScore},
    {"PM_AddToScore", gmfPM_AddToScore},
    {"PM_ScriptStateEnable", gmfPM_ScriptStateEnable},
};

// The player a script function is called on (NULL if it isn't one)
static IThink_PM_Player* ThisPlayer(gmThread* a_thread) {
    GameObject* object = GetThisObject(a_thread);
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_PM_PLAYER) {
        return 0;
    }
    return static_cast<IThink_PM_Player*>(object->m_think);
}

// 0x8010B834
// PM_GetScore(): the player's own score (no script in the game calls it)
int gmfPM_GetScore(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_PM_Player* player = ThisPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(player->m_score);
    return GM_OK;
}

// 0x8010B914
// PM_AddToScore(points)
int gmfPM_AddToScore(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_PM_Player* player = ThisPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(points, 0);
    player->AddToScore(points);
    return GM_OK;
}

// 0x8010B9EC
// PM_ScriptStateEnable(on): gives the script control of the player, or gives it back
int gmfPM_ScriptStateEnable(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_PM_Player* player = ThisPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(on, 0);
    if (on == 0) {
        player->SetState(player->m_stateBeforeScript, false);
    } else {
        player->SetState(PM_PLAYER_SCRIPTED, false);
    }
    return GM_OK;
}

// 0x8010BBC8
void BindPMLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_PMLib, ARRAY_SIZE(s_PMLib));
}
