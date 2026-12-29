// The Bouncers: A team manager's think part: updates its players and object manager, sorts its
// squares, calls its script and has the team managers' script functions.
// The file name is made up (the original's isn't known). The script parts of the gmf names are
// real, the other names made up.

#include "game/minigames/krustykrab/thebouncers/IThink_TB_TeamManager.h"
#include "game/minigames/krustykrab/thebouncers/TBTeamManager.h"
#include "game/minigames/krustykrab/thebouncers/TBObjectManager.h"
#include "engine/objects/GameObject.h"
#include "engine/util/ObjectArray.h"
#include "game/minigames/krustykrab/thebouncers/IThink_TB_Player.h"
#include "engine/memory/EngineHeap.h"
#include "game/minigames/krustykrab/thebouncers/IThink_TB_ObjectManager.h"
#include "engine/objects/parts/IPfx.h"
#include "gmCallScript.h"
#include "game/ui/DisplayLayout.h"
#include "engine/world/World.h"
#include "engine/macros.h"

// A square being sorted
struct TB_SquareSort {
    /* 0x00 */ int m_index;
    /* 0x04 */ float m_x;
};

extern gmFunctionEntry s_TB_TeamManagerLib[3];

bool g_tbSortBackwards;

// 0x801DFF1C
int CompareSquares(const void* a_left, const void* a_right)
{
    const TB_SquareSort* left = (const TB_SquareSort*)a_left;
    const TB_SquareSort* right = (const TB_SquareSort*)a_right;
    if (left->m_x < right->m_x) {
        return g_tbSortBackwards ? 1 : -1;
    }
    if (left->m_x > right->m_x) {
        return g_tbSortBackwards ? -1 : 1;
    }
    return 0;
}

// 0x801DFF68
IThink_TB_TeamManager::~IThink_TB_TeamManager()
{
}

// 0x801DFFE4
IThink_TB_TeamManager* CreateIThink_TB_TeamManager(GameObject* a_object, ObjectData* a_data)
{
    IThink_TB_TeamManager* team = new (MemAlloc(sizeof(IThink_TB_TeamManager), 0)) IThink_TB_TeamManager();
    team->SetOwner(a_object);
    BindTBTeamManagerLib(g_scriptMachine);
    return team;
}

// A player's think part (NULL if the player's gone)
static inline IThink_TB_Player* PlayerOf(const GameObjectHandle& a_player)
{
    GameObject* object = GetObject(a_player);
    return object != 0 ? static_cast<IThink_TB_Player*>(object->m_think) : 0;
}

// 0x801E00A8
void IThink_TB_TeamManager::Release()
{
    this->~IThink_TB_TeamManager();
    MemFree(this);
}

// 0x801E00EC
// Nothing runs until both players are there
void IThink_TB_TeamManager::Update(float a_dt)
{
    if (GetPlayerObject(0) != 0 && GetPlayerObject(1) != 0) {
        GetPlayer(0)->Update(a_dt);
        GetPlayer(1)->Update(a_dt);
        GetObjectManager()->Update(a_dt);
    }
}

// 0x801E01A0
bool IThink_TB_TeamManager::Activate()
{
    TBTeamManager* owner = static_cast<TBTeamManager*>(IComponent::m_owner);
    m_objectManager = owner->m_world->FindObject(owner->m_objectManagerName.m_chars);
    GetObjectManager()->SetTeamManager(GameObjectHandle(owner));
    FindSquares();
    return true;
}

// 0x801E0218
void IThink_TB_TeamManager::Deactivate()
{
}

// 0x801E021C
void IThink_TB_TeamManager::CallScript(const String& a_name, GameObject* a_first, GameObject* a_second)
{
    IScript* script = IComponent::m_owner->m_script;
    if (gmCallScript::BeginObject(a_name.m_chars, &script->m_table, script->GetUserObject())) {
        if (a_first != 0) {
            gmCallScript::AddParamUser(a_first->GetOrCreateScript()->GetUserObject());
        }
        if (a_second != 0) {
            gmCallScript::AddParamUser(a_second->GetOrCreateScript()->GetUserObject());
        }
        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
        gmCallScript::End();
    }
}

// 0x801E0500
GameObject* IThink_TB_TeamManager::GetObjectManagerObject() const
{
    return GetObject(m_objectManager);
}

// 0x801E0538
// NULL if the object manager's gone
IThink_TB_ObjectManager* IThink_TB_TeamManager::GetObjectManager() const
{
    GameObject* object = GetObject(m_objectManager);
    if (!object) {
        return 0;
    } else {
        return static_cast<IThink_TB_ObjectManager*>(object->m_think);
    }
}

// 0x801E0584
GameObject* IThink_TB_TeamManager::GetPlayerObject(int a_index) const
{
    const GameObjectHandle& player = a_index == 0 ? m_firstPlayer : m_secondPlayer;
    return GetObject(player);
}

// 0x801E05D0
// NULL if the player's gone
IThink_TB_Player* IThink_TB_TeamManager::GetPlayer(int a_index) const
{
    const GameObjectHandle& player = a_index == 0 ? m_firstPlayer : m_secondPlayer;
    GameObject* object = GetObject(player);
    if (!object) {
        return 0;
    } else {
        return static_cast<IThink_TB_Player*>(object->m_think);
    }
}

// 0x801E0630
void IThink_TB_TeamManager::AddPlayer(GameObject* a_player)
{
    if (m_firstPlayer.m_value == 0) {
        m_firstPlayer = a_player;
    } else {
        m_secondPlayer = a_player;
    }
}

// 0x801E066C
Vector3 IThink_TB_TeamManager::GetSquarePos(int a_square)
{
    Vector3 pos(RwFrameGetLTM(GetObject(m_squares.m_data[a_square])->m_frame)->pos);
    return pos;
}

// 0x801E06F0
int IThink_TB_TeamManager::FindPlayerOnSquare(int a_square) const
{
    if (a_square == PlayerOf(m_firstPlayer)->m_square) {
        return 0;
    }
    if (a_square == PlayerOf(m_secondPlayer)->m_square) {
        return 1;
    }
    return -1;
}

// 0x801E07A0
// Goes by the first player's costume
bool IThink_TB_TeamManager::IsTeamA() const
{
    if (PlayerOf(m_firstPlayer)->m_textureSuffix[0] == 'a') {
        return true;
    }
    return false;
}

static inline void AddSquare(ObjectArray<GameObjectHandle>& a_squares, GameObject* const& a_square)
{
    if (a_squares.m_size >= a_squares.m_capacity) {
        a_squares.Reserve(a_squares.m_size + 1, false);
    }
    new (&a_squares.m_data[a_squares.m_size]) GameObjectHandle(a_square);
    a_squares.m_size++;
}

// 0x801E0808
void IThink_TB_TeamManager::FindSquares()
{
    TBTeamManager* owner = static_cast<TBTeamManager*>(IComponent::m_owner);
    ObjectGroup* group = owner->m_world->FindGroup(owner->m_squareGroupName.m_chars);
    Array<GameObject*> list(group->m_objects);
    TB_SquareSort* sorted =
        (TB_SquareSort*)__alloca(list.m_size * sizeof(TB_SquareSort));
    for (int i = 0; i < (int)list.m_size; i++) {
        float squareX = RwFrameGetLTM(list[i]->m_frame)->pos.x;
        sorted[i].m_index = i;
        sorted[i].m_x = squareX;
    }
    g_tbSortBackwards = owner->m_sortBackwards;
    qsort(sorted, list.m_size, sizeof(TB_SquareSort), CompareSquares);
    for (int i = 0; i < (int)list.m_size; i++) {
        AddSquare(m_squares, list[sorted[i].m_index]);
    }
}

// 0x801E0994
// TB_TeamManager_SetGameSpeedMultiplier(multiplier): refused while packages are flying
int gmfTB_TeamManager_SetGameSpeedMultiplier(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(multiplier, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThink_TB_TeamManager* team = static_cast<IThink_TB_TeamManager*>(object->m_think);
    if (team == 0) {
        return GM_EXCEPTION;
    }
    if (static_cast<TBObjectManager*>(GetObject(team->m_objectManager))->GetSpawnedObjectCount() != 0) {
        return GM_EXCEPTION;
    }
    team->m_gameSpeedMultiplier = multiplier;
    return GM_OK;
}

static inline IThink_TB_ObjectManager* ObjectManagerOf(const GameObjectHandle& a_objectManager)
{
    GameObject* object = GetObject(a_objectManager);
    return object != 0 ? static_cast<IThink_TB_ObjectManager*>(object->m_think) : 0;
}

static inline bool IsInState(FSM& a_machine, const char* a_name)
{
    return IsState(a_machine.GetCurrentState(), a_name);
}

static inline bool IsIdle(const GameObjectHandle& a_player)
{
    return IsState(PlayerOf(a_player)->GetMachine().GetCurrentState(), "Idle");
}

static inline bool ArePlayersIdle(IThink_TB_TeamManager* a_team)
{
    //! @bug: tests the first player twice and the second never. No effect in the finished game:
    //! the script freezes the players over a second before it swaps them, and a hop takes 0.1 s
#if FIX_BUGS
    if (IsIdle(a_team->m_firstPlayer) &&
        IsInState(PlayerOf(a_team->m_secondPlayer)->GetMachine(), "Idle"))
#else
    if (IsIdle(a_team->m_firstPlayer) &&
        IsInState(PlayerOf(a_team->m_firstPlayer)->GetMachine(), "Idle"))
#endif
    {
        return true;
    }
    return false;
}

// 0x801E0AC4
// TB_TeamManager_CanSwapPlayerRoles(): no script in the game calls it
int gmfTB_TeamManager_CanSwapPlayerRoles(gmThread* a_thread)
{
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThink_TB_TeamManager* team = static_cast<IThink_TB_TeamManager*>(object->m_think);
    if (team == 0) {
        return GM_EXCEPTION;
    }
    if (ArePlayersIdle(team)) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x801E0CFC
// TB_TeamManager_SwapPlayerRoles(): swaps the players' squares and throws again at once
int gmfTB_TeamManager_SwapPlayerRoles(gmThread* a_thread)
{
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThink_TB_TeamManager* team = static_cast<IThink_TB_TeamManager*>(object->m_think);
    if (team == 0) {
        return GM_EXCEPTION;
    }
    if (!ArePlayersIdle(team)) {
        return GM_EXCEPTION;
    }
    team->m_isSwapped = !team->m_isSwapped;
    PlayerOf(team->m_firstPlayer)->SwapRole();
    PlayerOf(team->m_secondPlayer)->SwapRole();
    ObjectManagerOf(team->m_objectManager)->SpawnNow();
    return GM_OK;
}

// 0x801E0FB8
void BindTBTeamManagerLib(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_TB_TeamManagerLib, ARRAY_SIZE(s_TB_TeamManagerLib));
}

gmFunctionEntry s_TB_TeamManagerLib[] = {
    { "TB_TeamManager_SetGameSpeedMultiplier", gmfTB_TeamManager_SetGameSpeedMultiplier },
    { "TB_TeamManager_CanSwapPlayerRoles", gmfTB_TeamManager_CanSwapPlayerRoles },
    { "TB_TeamManager_SwapPlayerRoles", gmfTB_TeamManager_SwapPlayerRoles },
};
