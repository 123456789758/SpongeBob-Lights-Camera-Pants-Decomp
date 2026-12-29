// The Bouncers: An object manager's think part: lists when the flying packages come down, works out
// which kinds can be thrown, and has the object managers' script functions.
// The file name is made up (the original's isn't known). The script parts of the gmf names are
// real, the other names made up.
#include "game/minigames/krustykrab/thebouncers/IThink_TB_ObjectManager.h"
#include "game/minigames/krustykrab/thebouncers/TBObjectManager.h"
#include "game/minigames/krustykrab/thebouncers/IThink_TB_TeamManager.h"
#include "engine/util/ObjectArray.h"
#include "engine/world/World.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/memory/EngineHeap.h"
#include "engine/macros.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <string.h>
#include <stdlib.h>

// How many arrivals a list has room for
enum { TB_MAX_ARRIVALS = 250 };

static inline const GameObjectHandle& HandleAt(const ObjectArray<GameObjectHandle>& a_list, unsigned int a_index)
{
    return a_list.m_data[a_index];
}

// 0x801DC55C
// qsort comparer: the sooner first
static int CompareArrivals(const void* a_left, const void* a_right)
{
    if (((const TB_Arrival*)a_left)->m_time < ((const TB_Arrival*)a_right)->m_time) {
        return -1;
    }
    return ((const TB_Arrival*)a_left)->m_time > ((const TB_Arrival*)a_right)->m_time;
}

// 0x801DC580
IThink_TB_ObjectManager::~IThink_TB_ObjectManager()
{
}

// 0x801DC5E8
IThink_TB_ObjectManager* IThink_TB_ObjectManager::Create(GameObject* a_object, ObjectData* a_data)
{
    IThink_TB_ObjectManager* manager =
        (IThink_TB_ObjectManager*)MemAlloc(sizeof(IThink_TB_ObjectManager), 0);
    new (manager) IThink_TB_ObjectManager();
    manager->SetOwner(a_object);
    BindTBObjectManagerLib(g_scriptMachine);
    for (int i = 0; i < ARRAY_SIZE(manager->m_arrivals); i++) {
        manager->m_arrivals[i] = new TB_Arrival[TB_MAX_ARRIVALS];
    }
    return manager;
}

// 0x801DC70C
void IThink_TB_ObjectManager::Release()
{
    for (int i = 0; i < ARRAY_SIZE(m_arrivals); i++) {
        delete[] m_arrivals[i];
    }
    this->~IThink_TB_ObjectManager();
    MemFree(this);
}

// 0x801DC784
void IThink_TB_ObjectManager::Update(float a_dt)
{
    TBObjectManager* owner = static_cast<TBObjectManager*>(IComponent::m_owner);
    m_time += a_dt;
    if (!m_areTemplatesReady) {
        // one update each, so they work out their flight times
        for (int i = 0; i < ARRAY_SIZE(owner->m_templates); i++) {
            GetObject(owner->m_templates[i])->m_think->Update(a_dt);
            m_areTemplatesReady = true;
        }
    }
    for (int i = 0; i < (int)owner->m_items.m_size; i++) {
        GetObject(HandleAt(owner->m_items, i))->m_think->Update(a_dt);
    }
    owner->m_spawnTimers[0] += a_dt;
    owner->m_spawnTimers[1] += a_dt;
    owner->m_spawnTimers[2] += a_dt;
    ListArrivals();
    UpdateSpawning(a_dt, m_spawnWorkingTime);
}

// 0x801DC8F8
bool IThink_TB_ObjectManager::Activate()
{
    TBObjectManager* owner = static_cast<TBObjectManager*>(IComponent::m_owner);
    m_start = owner->m_world->FindObject(owner->m_startName.m_chars);
    m_finish = owner->m_world->FindObject(owner->m_finishName.m_chars);
    m_failureTarget = owner->m_world->FindObject(owner->m_failureTargetName.m_chars);
    return true;
}

// 0x801DC978
void IThink_TB_ObjectManager::Deactivate()
{
}

// 0x801DC97C
void IThink_TB_ObjectManager::CallScript(const String& a_name, GameObject* a_first, GameObject* a_second)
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

// 0x801DCC60
void IThink_TB_ObjectManager::CallScript(const String& a_name, bool a_first, bool a_second, bool a_third)
{
    IScript* script = IComponent::m_owner->m_script;
    if (gmCallScript::BeginObject(a_name.m_chars, &script->m_table, script->GetUserObject())) {
        gmCallScript::AddParamInt(a_first);
        gmCallScript::AddParamInt(a_second);
        gmCallScript::AddParamInt(a_third);
        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
        gmCallScript::End();
    }
}

// 0x801DCF44
IThink_TB_TeamManager* IThink_TB_ObjectManager::GetTeamManager()
{
    GameObject* object = GetObject(m_teamManager);
    if (!object) {
        return 0;
    }
    return static_cast<IThink_TB_TeamManager*>(object->m_think);
}

// 0x801DCF90
void IThink_TB_ObjectManager::SetTeamManager(const GameObjectHandle& a_teamManager)
{
    m_teamManager = a_teamManager;
}

// 0x801DCF9C
Vector3 IThink_TB_ObjectManager::GetEndPos(bool a_isStart)
{
    const GameObjectHandle& end = a_isStart ? m_start : m_finish;
    Vector3 pos(RwFrameGetLTM(GetObject(end)->m_frame)->pos);
    return pos;
}

// 0x801DD02C
// The square's x, the failure target's y and z
Vector3 IThink_TB_ObjectManager::GetMissPos(int a_square)
{
    Vector3 target = RwFrameGetLTM(GetObject(m_failureTarget)->m_frame)->pos;
    Vector3 square = GetTeamManager()->GetSquarePos(a_square);
    return Vector3(square.x, target.y, target.z);
}

// 0x801DD134
int IThink_TB_ObjectManager::GetArrivalCount(int a_list)
{
    return m_arrivalCounts[a_list];
}

// 0x801DD144
TB_Arrival* IThink_TB_ObjectManager::GetArrivals(int a_list)
{
    return m_arrivals[a_list];
}

// 0x801DD154
void IThink_TB_ObjectManager::SpawnNow()
{
    m_spawnTimer = 1000.0f;
}

// 0x801DD160
// Every landing still ahead of each package that can still be bounced
void IThink_TB_ObjectManager::ListArrivals()
{
    TBObjectManager* owner = static_cast<TBObjectManager*>(IComponent::m_owner);
    ClearArrivals(TB_ARRIVALS_CURRENT);
    for (int i = 0; i < (int)owner->m_items.m_size; i++) {
        IThink_TB_Object* item =
            static_cast<IThink_TB_Object*>(GetObject(HandleAt(owner->m_items, i))->m_think);
        if (item->CanStillBeHit()) {
            TB_Arrival arrival;
            arrival.m_item = i;
            float start = item->GetTimeToCatch();
            for (int j = 0; j < GetTeamManager()->GetSquareCount() - item->m_square; j++) {
                arrival.m_time = j * item->GetMiddleCatchTime() + start;
                arrival.m_square = j + item->m_square;
                AddArrival(TB_ARRIVALS_CURRENT, arrival);
            }
        }
    }
    SortArrivals(TB_ARRIVALS_CURRENT);
    int count = m_arrivalCounts[TB_ARRIVALS_CURRENT];
    // an empty loop is all that's left here
    if (count != 0) {
        for (int i = count; i > 0; i--) {
        }
    }
}

// 0x801DD308
void IThink_TB_ObjectManager::AddArrival(int a_list, TB_Arrival& a_arrival)
{
    // the lists have no limit of their own
#if AVOID_UB
    if (m_arrivalCounts[a_list] >= TB_MAX_ARRIVALS) {
        return;
    }
#endif
    TB_Arrival& arrival = m_arrivals[a_list][m_arrivalCounts[a_list]++];
    arrival.m_item = a_arrival.m_item;
    arrival.m_time = a_arrival.m_time;
    arrival.m_square = a_arrival.m_square;
}

// 0x801DD344
void IThink_TB_ObjectManager::SortArrivals(int a_list)
{
    qsort(m_arrivals[a_list], m_arrivalCounts[a_list], sizeof(TB_Arrival), CompareArrivals);
}

// 0x801DD380
void IThink_TB_ObjectManager::ClearArrivals(int a_list)
{
    m_arrivalCounts[a_list] = 0;
}

// 0x801DD394
// Tries adding one package of each kind to the landings: a kind can be thrown if no two landings on the
// even squares, or on the odd ones, would be less than a_gap apart. The script is told which can
void IThink_TB_ObjectManager::UpdateSpawning(float a_dt, float a_gap)
{
    TBObjectManager* owner = static_cast<TBObjectManager*>(IComponent::m_owner);
    IThink_TB_Object* first = static_cast<IThink_TB_Object*>(GetObject(owner->m_templates[0])->m_think);
    if (first->m_areTimesKnown) {
        if (!m_isSetUp) {
            CallScript("OnSetupSpawning", 0, 0);
            m_isSetUp = true;
        }
        m_spawnTimer += a_dt;
        if (m_spawnTimer < m_spawnTimeDelay) {
            return;
        }
        bool isFree[3];
        //! @bug: a kind still in its own delay is left marked as free, so the script would be told
        //! it can throw it and SpawnObject would then fail. No effect: the scripts set every delay
        //! to 0
        memset(isFree, 1, sizeof(isFree));
#if FIX_BUGS
        for (int i = 0; i < ARRAY_SIZE(isFree); i++) {
            if (owner->m_spawnTimers[i] < owner->m_spawnDelays[i]) {
                isFree[i] = false;
            }
        }
#endif
        if (m_arrivalCounts[TB_ARRIVALS_CURRENT] != 0) {
            for (int i = 0; i < ARRAY_SIZE(isFree); i++) {
                if (owner->m_spawnTimers[i] >= owner->m_spawnDelays[i]) {
                    IThink_TB_Object* item =
                        static_cast<IThink_TB_Object*>(GetObject(owner->m_templates[i])->m_think);
                    m_arrivalCounts[TB_ARRIVALS_TRIAL] = 0;
                    int count = m_arrivalCounts[TB_ARRIVALS_CURRENT];
                    if (count != 0) {
                        m_arrivalCounts[TB_ARRIVALS_TRIAL] = 0;
                        memcpy(m_arrivals[TB_ARRIVALS_TRIAL], m_arrivals[TB_ARRIVALS_CURRENT],
                               count * sizeof(TB_Arrival));
                        m_arrivalCounts[TB_ARRIVALS_TRIAL] = count;
                    }
                    for (int j = 0; j < GetTeamManager()->GetSquareCount(); j++) {
#if AVOID_UB
                        if (m_arrivalCounts[TB_ARRIVALS_TRIAL] >= TB_MAX_ARRIVALS) {
                            break;
                        }
#endif
                        float start = item->GetFirstCatchTime();
                        float time = j * item->GetMiddleCatchTime() + start;
                        TB_Arrival& arrival =
                            m_arrivals[TB_ARRIVALS_TRIAL][m_arrivalCounts[TB_ARRIVALS_TRIAL]++];
                        arrival.m_item = -(i + 1);
                        arrival.m_time = time;
                        arrival.m_square = j;
                    }
                    qsort(m_arrivals[TB_ARRIVALS_TRIAL], m_arrivalCounts[TB_ARRIVALS_TRIAL],
                          sizeof(TB_Arrival), CompareArrivals);
                    // nothing limits how many landings are even, or odd
#if AVOID_UB
                    float evenTimes[TB_MAX_ARRIVALS];
                    float oddTimes[TB_MAX_ARRIVALS];
#else
                    float evenTimes[50];
                    float oddTimes[50];
#endif
                    int evenCount = 0;
                    int oddCount = 0;
                    for (int j = 0; j < m_arrivalCounts[TB_ARRIVALS_TRIAL]; j++) {
                        if (m_arrivals[TB_ARRIVALS_TRIAL][j].m_square % 2 == 0) {
                            evenTimes[evenCount++] = m_arrivals[TB_ARRIVALS_TRIAL][j].m_time;
                        } else {
                            oddTimes[oddCount++] = m_arrivals[TB_ARRIVALS_TRIAL][j].m_time;
                        }
                    }
                    for (int j = 1; j < evenCount; j++) {
                        if (evenTimes[j] - evenTimes[j - 1] < a_gap) {
                            isFree[i] = false;
                            break;
                        }
                    }
                    for (int j = 1; j < oddCount; j++) {
                        if (oddTimes[j] - oddTimes[j - 1] < a_gap) {
                            isFree[i] = false;
                            break;
                        }
                    }
                }
            }
        }
        if (isFree[0] || isFree[1] || isFree[2]) {
            CallScript("OnReadyToSpawnObject", isFree[0], isFree[1], isFree[2]);
            m_spawnTimer = 0.0f;
        }
    }
}

// 0x801DD77C
// TB_ObjectManager_SpawnObject(kind): returns the package
int gmfTB_ObjectManager_SpawnObject(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(kind, 0);
    TBObjectManager* owner = (TBObjectManager*)a_thread->ThisUser_NoChecks();
    if (owner == 0) {
        return GM_EXCEPTION;
    }
    if (owner->m_think == 0) {
        return GM_EXCEPTION;
    }
    GameObject* item = owner->SpawnObject(kind);
    if (item == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushUser(item->m_script->GetUserObject());
    return GM_OK;
}

// 0x801DD880
// TB_ObjectManager_SetSpawnWorkingTime(seconds)
int gmfTB_ObjectManager_SetSpawnWorkingTime(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(seconds, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThink_TB_ObjectManager* manager = static_cast<IThink_TB_ObjectManager*>(object->m_think);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    manager->m_spawnWorkingTime = seconds;
    return GM_OK;
}

// 0x801DD940
// TB_ObjectManager_SetSpawnTimeDelay(seconds)
int gmfTB_ObjectManager_SetSpawnTimeDelay(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(seconds, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThink_TB_ObjectManager* manager = static_cast<IThink_TB_ObjectManager*>(object->m_think);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    manager->m_spawnTimeDelay = seconds;
    return GM_OK;
}

// 0x801DDA00
// TB_ObjectManager_SetObjectSpawnTimeDelay(kind, seconds)
int gmfTB_ObjectManager_SetObjectSpawnTimeDelay(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_INT_PARAM(kind, 0);
    GM_CHECK_FLOAT_PARAM(seconds, 1);
    TBObjectManager* owner = (TBObjectManager*)a_thread->ThisUser_NoChecks();
    if (owner == 0) {
        return GM_EXCEPTION;
    }
    if (owner->m_think == 0) {
        return GM_EXCEPTION;
    }
    if (kind < 0 || kind >= ARRAY_SIZE(owner->m_spawnDelays)) {
        return GM_EXCEPTION;
    }
    owner->m_spawnDelays[kind] = seconds;
    return GM_OK;
}

static inline IThink_TB_Object* ItemOf(const GameObjectHandle& a_item)
{
    return static_cast<IThink_TB_Object*>(GetObject(a_item)->m_think);
}

static inline void SetItemsFrozen(IThink_TB_ObjectManager* a_manager, bool a_isFrozen) {
    TBObjectManager* owner = static_cast<TBObjectManager*>(a_manager->IComponent::m_owner);
    for (int i = 0; i < (int)owner->m_items.m_size; i++) {
        ItemOf(HandleAt(owner->m_items, i))->SetFrozen(a_isFrozen);
    }
}

// 0x801DDAF8
// TB_ObjectManager_FreezeAllObjects(on): no script in the game calls it
int gmfTB_ObjectManager_FreezeAllObjects(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThink_TB_ObjectManager* manager = static_cast<IThink_TB_ObjectManager*>(object->m_think);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    SetItemsFrozen(manager, on == 1);
    return GM_OK;
}

// 0x801DDC08
// TB_ObjectManager_GetSpawnedObjectCount(): the flying packages
int gmfTB_ObjectManager_GetSpawnedObjectCount(gmThread* a_thread)
{
    TBObjectManager* owner = (TBObjectManager*)a_thread->ThisUser_NoChecks();
    if (owner == 0) {
        return GM_EXCEPTION;
    }
    if (owner->m_think == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(owner->m_items.m_size);
    return GM_OK;
}

gmFunctionEntry s_TB_ObjectManagerLib[] = {
    {"TB_ObjectManager_SpawnObject", gmfTB_ObjectManager_SpawnObject},
    {"TB_ObjectManager_SetSpawnWorkingTime", gmfTB_ObjectManager_SetSpawnWorkingTime},
    {"TB_ObjectManager_SetSpawnTimeDelay", gmfTB_ObjectManager_SetSpawnTimeDelay},
    {"TB_ObjectManager_SetObjectSpawnTimeDelay", gmfTB_ObjectManager_SetObjectSpawnTimeDelay},
    {"TB_ObjectManager_FreezeAllObjects", gmfTB_ObjectManager_FreezeAllObjects},
    {"TB_ObjectManager_GetSpawnedObjectCount", gmfTB_ObjectManager_GetSpawnedObjectCount},
};

// 0x801DDC80
void BindTBObjectManagerLib(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_TB_ObjectManagerLib, ARRAY_SIZE(s_TB_ObjectManagerLib));
}
