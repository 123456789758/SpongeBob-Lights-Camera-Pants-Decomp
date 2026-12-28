// The Bouncers: A player's think part: hops two squares along the row to get under the next package on
// its own squares, by pad or computer, and bounces it. Also TB_Player_Freeze.
// The file name is made up (the original's isn't known). The names are made up, except
// IThink_TB_Player, the state names and the script part of the gmf name.
#include "game/minigames/krustykrab/thebouncers/IThink_TB_Player.h"
#include "game/minigames/krustykrab/thebouncers/IThink_TB_ObjectManager.h"
#include "game/util/RenderMatrix.h"
#include "game/minigames/krustykrab/thebouncers/TBObjectManager.h"
#include "game/minigames/krustykrab/thebouncers/IThink_TB_TeamManager.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/objects/parts/Module.h"
#include "engine/world/Zone.h"
#include "engine/world/World.h"
#include "engine/input/Gamepad.h"
#include "engine/system/GameLoop.h"
#include "engine/memory/EngineHeap.h"
#include "engine/macros.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <stdlib.h>

// A team manager's think part (NULL if it's gone)
static inline IThink_TB_TeamManager* TeamOf(const GameObjectHandle& a_teamManager)
{
    GameObject* object = GetObject(a_teamManager);
    return object != 0 ? static_cast<IThink_TB_TeamManager*>(object->m_think) : 0;
}

static inline IThink_TB_Object* ItemOf(const GameObjectHandle& a_item)
{
    GameObject* object = GetObject(a_item);
    return object != 0 ? static_cast<IThink_TB_Object*>(object->m_think) : 0;
}

static inline int TargetSquareOf(const GameObjectHandle& a_item)
{
    return ItemOf(a_item)->m_square;
}

// 0x801DDCD0
IThink_TB_Player::IThink_TB_Player()
{
    m_action = TB_ACTION_NONE;
    m_role = 0;
    m_moveDir = TB_MOVE_NONE;
    m_previousSquare = 0;
    m_square = 0;
    m_targetSquare = 0;
    m_isStickReleased = true;
    m_isFrozen = false;
    m_reactionTimer = 0.0f;
    m_restTimer = 0.0f;
    m_teamManager.m_value = 0;
    m_watchedItem.m_value = 0;
    FSMTable* table = GetFSMTable();
    FSMDef* def;
    if ((def = table->FindDef("IThink_TB_Player")) == 0) {
        def = table->CreateDef("IThink_TB_Player", 0);
        def->AddState("None", new FSMState("None", 0, 0, 0));
        def->AddState(
            "Idle",
            new FSMState("Idle",
                                      static_cast<FSMBegin>(&IThink_TB_Player::EnterIdle), 0,
                                      static_cast<FSMStep>(&IThink_TB_Player::StepIdle)));
        def->AddState(
            "Move",
            new FSMState("Move",
                                      static_cast<FSMBegin>(&IThink_TB_Player::EnterMove), 0,
                                      static_cast<FSMStep>(&IThink_TB_Player::StepMove)));
    } else {
        def->m_refCount++;
    }
    Init(def);
}

// 0x801DE0FC
IThink_TB_Player::~IThink_TB_Player()
{
    FSMTable* table = GetFSMTable();
    FSMDef* def = table->FindDef("IThink_TB_Player");
    if (--def->m_refCount <= 0) {
        table->RemoveDef("IThink_TB_Player");
    }
}

// 0x801DE214
IThink_TB_Player* CreateIThink_TB_Player(GameObject* a_object, ObjectData* a_data)
{
    IThink_TB_Player* player = static_cast<IThink_TB_Player*>(MemAlloc(sizeof(IThink_TB_Player), 0));
    new (player) IThink_TB_Player;
    player->SetOwner(a_object);
    player->SetUp(reinterpret_cast<IThinkPlayerData*>(a_data), true);
    player->IThink::m_updateFlags = UPDATE_BY_OWNER;  // its team manager updates it
    BindTBPlayerLib(g_scriptMachine);
    return player;
}

// 0x801DE2A4
void IThink_TB_Player::Release()
{
    this->~IThink_TB_Player();
    MemFree(this);
}

// 0x801DE2E8
void IThink_TB_Player::Update(float a_dt)
{
    if (IsPadControlled() && !m_isStickReleased) {
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            float stick = (float)pad->GetAxis(0) / 127.0f;
            if (stick > -0.2f && stick < 0.2f) {
                m_isStickReleased = true;
            }
        }
    }
    StepState(a_dt);
    UpdateEffects(a_dt);
}

// 0x801DE3E0
// Joins its team, gets its tray and goes to its starting square
bool IThink_TB_Player::Activate()
{
    TBPlayer* owner = GetTBPlayer();
    IThinkPlayer::Activate();
    m_teamManager = owner->m_world->FindObject(owner->m_teamManagerName.m_chars);
    m_role = m_textureSuffix[1] != '1';
    GetTeamManager()->AddPlayer(owner);
    CreateTray();
    PlaceOnSquare(m_role);
    GetMachine().SetState("Idle", true, 0.0f);
    return true;
}

// 0x801DE4B4
void IThink_TB_Player::Deactivate()
{
    IThinkPlayer::Deactivate();
}

// 0x801DE4D4
void TB_PreDrawPlayer(IRender* a_render)
{
    static_cast<IThink_TB_Player*>(a_render->IComponent::m_owner->m_think)->UpdateTray();
}

// 0x801DE4FC
void IThink_TB_Player::NameAnimations()
{
    m_anims[TB_PLAYER_ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[TB_PLAYER_ANIM_IDLE].m_name = "Idle";
    m_anims[TB_PLAYER_ANIM_BOUNCE].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[TB_PLAYER_ANIM_BOUNCE].m_name = "BounceObject";
    m_anims[TB_PLAYER_ANIM_BOUNCE].m_blendOutTime = 0.25f;
    m_anims[TB_PLAYER_ANIM_FALL].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[TB_PLAYER_ANIM_FALL].m_name = "ObjectFallOffTray";
    m_anims[TB_PLAYER_ANIM_FALL].m_blendOutTime = 0.25f;
}

// 0x801DE588
void IThink_TB_Player::CallScript(const String& a_name, int a_value)
{
    IScript* script = IComponent::m_owner->m_script;
    if (gmCallScript::BeginObject(a_name.m_chars, &script->m_table, script->GetUserObject())) {
        gmCallScript::AddParamInt(a_value);
        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
        gmCallScript::End();
    }
}

// 0x801DE7E0
void IThink_TB_Player::CallScript(const String& a_name, GameObject* a_object, int a_value)
{
    IScript* script = IComponent::m_owner->m_script;
    if (gmCallScript::BeginObject(a_name.m_chars, &script->m_table, script->GetUserObject())) {
        gmCallScript::AddParamUser(a_object->GetOrCreateScript()->GetUserObject());
        gmCallScript::AddParamInt(a_value);
        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
        gmCallScript::End();
    }
}

// 0x801DEA98
IThink_TB_TeamManager* IThink_TB_Player::GetTeamManager() const
{
    GameObject* object = GetObject(m_teamManager);
    if (object == 0) {
        return 0;
    }
    return static_cast<IThink_TB_TeamManager*>(object->m_think);
}

// 0x801DEAE4
void IThink_TB_Player::PlaceOnSquare(int a_square)
{
    SetPos(&TeamOf(m_teamManager)->GetSquarePos(a_square));
    m_previousSquare = m_square;
    m_square = a_square;
    m_targetSquare = -1;
}

// 0x801DEB88
void IThink_TB_Player::SetPos(const Vector3* a_pos)
{
    Matrix matrix = IComponent::m_owner->GetMatrix();
    matrix.pos.x = a_pos->x;
    matrix.pos.y = a_pos->y;
    matrix.pos.z = a_pos->z;
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(IComponent::m_owner->m_frame, &matrix, 0);
}

// 0x801DEC6C
Vector3 IThink_TB_Player::GetPos()
{
    Vector3 pos(RwFrameGetLTM(IComponent::m_owner->m_frame)->pos);
    return pos;
}

// 0x801DECB8
void IThink_TB_Player::SwapRole()
{
    if (m_role % 2 == 0) {
        m_role = 1;
    } else {
        m_role = 0;
    }
    int square = m_role;
    Vector3 pos = TeamOf(m_teamManager)->GetSquarePos(square);
    Matrix matrix = IComponent::m_owner->GetMatrix();
    matrix.pos.x = pos.x;
    matrix.pos.y = pos.y;
    matrix.pos.z = pos.z;
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(IComponent::m_owner->m_frame, &matrix, 0);
    m_previousSquare = m_square;
    m_square = square;
    m_targetSquare = -1;
}

// 0x801DEE48
void IThink_TB_Player::StartBounce()
{
    m_action = TB_ACTION_BOUNCE;
}

// 0x801DEE54
void IThink_TB_Player::StartFall()
{
    m_action = TB_ACTION_FALL;
}

// 0x801DEE60
void IThink_TB_Player::CreateTray()
{
    TBPlayer* owner = GetTBPlayer();
    GameObject* tray =
        owner->m_world->CreateObject(owner->m_trayName.m_chars, 0, owner->m_zones[0]->m_data->m_name, true);
    owner->GetOrCreateHierarchy()->AddChild(tray->GetOrCreateHierarchy(), 0);
    RenderMatrix identity(1.0f);
    identity.m_matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(tray->m_frame, &identity.m_matrix, 0);
    m_tray = tray;
}

// 0x801DEF70
void IThink_TB_Player::UpdateTray()
{
    TBPlayer* owner = GetTBPlayer();
    int bone = owner->GetOrCreateHierarchy()->FindBoneId(owner->m_trayBone.m_chars);
    GameObject* tray = LookUpHandle(m_tray);
    RwFrameTransform(tray->m_frame, owner->m_animate->GetBoneMatrix(bone, true).Changed(), 0);
}

// 0x801DF024
// A push of the stick hops two squares that way (to the other way round for team 'b'), as far as
// the second square from either end
void IThink_TB_Player::UpdatePad()
{
    Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
    if (pad != 0 && m_isStickReleased) {
        float stick = (float)pad->GetAxis(0) / 127.0f;
        m_moveDir = TB_MOVE_NONE;
        if (stick > 0.3f) {
            if (TeamOf(m_teamManager)->IsTeamA()) {
                if (m_square < TeamOf(m_teamManager)->GetSquareCount() - 2) {
                    m_moveDir = TB_MOVE_HIGHER;
                }
            } else if (m_square > 1) {
                m_moveDir = TB_MOVE_LOWER;
            }
            if (m_moveDir != TB_MOVE_NONE) {
                m_isStickReleased = false;
                GetMachine().SetState("Move", true, 0.0f);
            }
        } else if (stick < -0.3f) {
            if (TeamOf(m_teamManager)->IsTeamA()) {
                if (m_square > 1) {
                    m_moveDir = TB_MOVE_LOWER;
                }
            } else if (m_square < TeamOf(m_teamManager)->GetSquareCount() - 2) {
                m_moveDir = TB_MOVE_HIGHER;
            }
            if (m_moveDir != TB_MOVE_NONE) {
                m_isStickReleased = false;
                GetMachine().SetState("Move", true, 0.0f);
            }
        }
    }
}

// 0x801DF318
void IThink_TB_Player::EnterIdle()
{
    m_action = TB_ACTION_IDLE;
    m_watchedItem.m_value = 0;
}

static inline float GameSpeedOf(const IThink_TB_TeamManager* a_team)
{
    return a_team->m_gameSpeedMultiplier;
}

// 0x801DF32C
// The computer player watches the next package due on its squares and hops toward it: at once if its
// partner is a person, else after a moment
void IThink_TB_Player::StepIdle(float a_dt)
{
    TBPlayer* owner = GetTBPlayer();
    m_restTimer -= a_dt;
    if (m_action == TB_ACTION_IDLE) {
        if (!m_isFrozen) {
            if (IsPadControlled()) {
                UpdatePad();
            } else {
                m_reactionTimer -= a_dt;
                bool isEven = m_role % 2 == 0;
                GameObjectHandle next =
                    static_cast<TBObjectManager*>(TeamOf(m_teamManager)->GetObjectManagerObject())
                        ->FindNextItem(isEven);
                GameObject* found = LookUpHandle(next);
                if (found != GetObject(m_watchedItem)) {
                    m_watchedItem = next;
                    if (GetObject(m_watchedItem) != 0) {
                        int square = TargetSquareOf(m_watchedItem);
                        if (square != m_square) {
                            m_reactionTimer = 1.0f - GetCurveValue(0, true, m_difficulty);
                            float random = RandRange(1.0f, 2.0f);
                            m_reactionTimer = m_reactionTimer * random * GameSpeedOf(TeamOf(m_teamManager));
                        }
                    }
                }
                if (GetObject(m_watchedItem) != 0) {
                    int square = TargetSquareOf(m_watchedItem);
                    if ((m_role % 2 == 0 && square % 2 == 1) || (m_role % 2 != 0 && square % 2 == 0)) {
                        m_watchedItem.m_value = 0;
                    } else if (square != m_square) {
                        IThink_TB_Player* first = TeamOf(m_teamManager)->GetPlayer(0);
                        IThink_TB_Player* second = TeamOf(m_teamManager)->GetPlayer(1);
                        bool isPartnerComputer =
                            this == first ? !second->IsPadControlled() : !first->IsPadControlled();
                        if (!isPartnerComputer) {
                            GetMachine().SetState("Move", true, 0.0f);
                        } else if (m_reactionTimer <= 0.0f && m_restTimer <= 0.0f) {
                            GetMachine().SetState("Move", true, 0.0f);
                        }
                    }
                }
            }
        }
        m_animController.BeginUpdate(owner->m_animate);
        m_anims[TB_PLAYER_ANIM_IDLE].m_weight = 1.0f;
        m_animController.EndUpdate();
    } else if (m_action == TB_ACTION_BOUNCE) {
        if (!m_isFrozen) {
            if (IsPadControlled()) {
                UpdatePad();
            }
            float phase = m_anims[TB_PLAYER_ANIM_BOUNCE].m_blend != 0
                              ? m_anims[TB_PLAYER_ANIM_BOUNCE].m_blend->GetPhase()
                              : 0.0f;
            if (phase > 0.95f) {
                m_action = TB_ACTION_IDLE;
            } else {
                m_animController.BeginUpdate(owner->m_animate);
                m_anims[TB_PLAYER_ANIM_BOUNCE].m_weight = 1.0f;
                m_animController.EndUpdate();
            }
        }
    } else if (m_action == TB_ACTION_FALL) {
        float phase = m_anims[TB_PLAYER_ANIM_FALL].m_blend != 0
                          ? m_anims[TB_PLAYER_ANIM_FALL].m_blend->GetPhase()
                          : 0.0f;
        if (phase > 0.95f) {
            m_action = TB_ACTION_IDLE;
        } else {
            m_animController.BeginUpdate(owner->m_animate);
            m_anims[TB_PLAYER_ANIM_FALL].m_weight = 1.0f;
            m_animController.EndUpdate();
        }
    }
}

// 0x801DF944
// Picks the square to hop to, starts the hop and calls the script's OnMove
void IThink_TB_Player::EnterMove()
{
    TBPlayer* owner = GetTBPlayer();
    if (IsPadControlled()) {
        if (m_moveDir == TB_MOVE_HIGHER) {
            m_targetSquare = m_square + 2;
        } else {
            m_targetSquare = m_square - 2;
        }
    } else {
        int square = ItemOf(m_watchedItem)->m_square;
        m_targetSquare = square < m_square ? m_square - 2 : m_square + 2;
        if (square < m_square) {
            m_moveDir = TB_MOVE_LOWER;
        } else {
            m_moveDir = TB_MOVE_HIGHER;
        }
    }
    RwMatrixTag* matrix = RwFrameGetLTM(IComponent::m_owner->m_frame);
    float posX = matrix->pos.x;
    float posY = matrix->pos.y;
    float posZ = matrix->pos.z;
    Vector3 from(posX, posY, posZ);
    StartMove(&from, &TeamOf(m_teamManager)->GetSquarePos(m_targetSquare), owner->m_moveTime,
              owner->m_moveStretch, 0.0f);
    CallScript("OnMove", m_targetSquare);
}

// 0x801DFB04
// A computer player rests after a hop
void IThink_TB_Player::StepMove(float a_dt)
{
    TBPlayer* owner = GetTBPlayer();
    if (UpdateMove(a_dt)) {
        m_previousSquare = m_square;
        m_square = m_targetSquare;
        m_targetSquare = -1;
        if (IsPadControlled()) {
            GetMachine().SetState("Idle", true, 0.0f);
        } else {
            GetMachine().SetState("Idle", true, 0.0f);
            float slowness = 1.0f - GetCurveValue(0, true, m_difficulty);
            m_restTimer = slowness * RandRange(0.4f, 0.8f);
            return;
        }
    }
    m_animController.BeginUpdate(owner->m_animate);
    m_anims[TB_PLAYER_ANIM_IDLE].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x801DFC80
// TB_Player_Freeze(on)
int gmfTB_Player_Freeze(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThink_TB_Player* player = static_cast<IThink_TB_Player*>(object->m_think);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    player->m_isFrozen = on == 1;
    return GM_OK;
}

gmFunctionEntry s_TB_PlayerLib[] = {
    {"TB_Player_Freeze", gmfTB_Player_Freeze},
};

// 0x801DFD0C
void BindTBPlayerLib(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_TB_PlayerLib, ARRAY_SIZE(s_TB_PlayerLib));
}
