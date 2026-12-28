#ifndef GAME_ITHINK_TB_OBJECTMANAGER_H
#define GAME_ITHINK_TB_OBJECTMANAGER_H

// The Bouncers: An object manager's think part: it flies its packages, and tells its script which kinds
// it can throw without two landing too close together for a player. Also the object managers' script
// functions. IThink_TB_ObjectManager.cpp.
// The script parts of the gmf names are real; the other names are made up.

#include "engine/objects/GameObject.h"
#include "game/minigames/krustykrab/thebouncers/IThink_TB_Object.h"

class gmThread;
class IThink_TB_TeamManager;
class gmMachine;

// A package coming down on a square: one of the list of landings to come
struct TB_Arrival {
    /* 0x00 */ int m_item;  // its index in the flying packages (-(kind + 1) for one not thrown yet)
    /* 0x04 */ float m_time;  // how long until then
    /* 0x08 */ int m_square;
};

// The lists of arrivals
enum {
    TB_ARRIVALS_CURRENT,  // the flying packages'
    TB_ARRIVALS_TRIAL,    // with one more package added, to try it out
    TB_ARRIVALS_COUNT
};

class IThink_TB_ObjectManager : public IThink {
public:
    static IThink_TB_ObjectManager* Create(GameObject* a_object, ObjectData* a_data);
    IThink_TB_ObjectManager() : IThink(0, UPDATE_BY_OWNER, 0) {
        m_time = 0.0f;
        m_spawnTimer = 100.0f;
        m_isSetUp = false;
        m_spawnTimeDelay = 0.0f;
        m_spawnWorkingTime = 0.0f;
        m_areTemplatesReady = false;
        memset(m_arrivals, 0, sizeof(m_arrivals));
        memset(m_arrivalCounts, 0, sizeof(m_arrivalCounts));
        m_teamManager.m_value = 0;
        m_start.m_value = 0;
        m_finish.m_value = 0;
    }
    virtual ~IThink_TB_ObjectManager();
    virtual void Release();
    virtual bool Activate();
    virtual void Deactivate();
    virtual void Update(float a_dt);

    // Calls the object manager's script, with up to two objects
    void CallScript(const String& a_name, GameObject* a_first, GameObject* a_second);
    // With three flags
    void CallScript(const String& a_name, bool a_first, bool a_second, bool a_third);
    // NULL if it's gone
    IThink_TB_TeamManager* GetTeamManager();
    void SetTeamManager(const GameObjectHandle& a_teamManager);
    // The start or the finish
    Vector3 GetEndPos(bool a_isStart);
    // Where a package missed at a square comes down
    Vector3 GetMissPos(int a_square);
    int GetArrivalCount(int a_list);
    TB_Arrival* GetArrivals(int a_list);
    // Ends the wait between throws
    void SpawnNow();
    // Makes the current list again
    void ListArrivals();
    void AddArrival(int a_list, TB_Arrival& a_arrival);
    void SortArrivals(int a_list);
    void ClearArrivals(int a_list);
    void UpdateSpawning(float a_dt, float a_gap);

    /* 0x28 */ GameObjectHandle m_teamManager;
    /* 0x2C */ GameObjectHandle m_start;
    /* 0x30 */ GameObjectHandle m_finish;
    /* 0x34 */ GameObjectHandle m_failureTarget;
    /* 0x38 */ float m_time;  // since it started (never read)
    /* 0x3C */ float m_spawnTimer;  // since the script was last asked to throw
    /* 0x40 */ bool m_isSetUp;   // OnSetupSpawning has been called
    /* 0x44 */ TB_Arrival* m_arrivals[TB_ARRIVALS_COUNT];
    /* 0x4C */ int m_arrivalCounts[TB_ARRIVALS_COUNT];
    /* 0x54 */ float m_spawnTimeDelay;  // the least wait between throws
    /* 0x58 */ float m_spawnWorkingTime;  // the least time between two landings on a player's squares
    /* 0x5C */ bool m_areTemplatesReady;
};

// The script functions
// Named after their script functions (real); the gmf prefix is made up
int gmfTB_ObjectManager_SpawnObject(gmThread* a_thread);
int gmfTB_ObjectManager_SetSpawnWorkingTime(gmThread* a_thread);
int gmfTB_ObjectManager_SetSpawnTimeDelay(gmThread* a_thread);
int gmfTB_ObjectManager_SetObjectSpawnTimeDelay(gmThread* a_thread);
int gmfTB_ObjectManager_FreezeAllObjects(gmThread* a_thread);
int gmfTB_ObjectManager_GetSpawnedObjectCount(gmThread* a_thread);
void BindTBObjectManagerLib(gmMachine* a_machine);

#endif
