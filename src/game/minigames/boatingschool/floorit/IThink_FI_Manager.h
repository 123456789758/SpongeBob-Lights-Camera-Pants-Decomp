#ifndef GAME_ITHINK_FI_MANAGER_H
#define GAME_ITHINK_FI_MANAGER_H

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include "engine/physics/Transform.h"

class gmMachine;
struct PartData;

// Floor It: The race manager's think part: the racers' places, laps and times on a track of nodes,
// and the way the computer's cars go.
// The file name is made up (the original's isn't known), as are the names; unknown things keep
// their address names.

enum { FI_MAX_RACERS = 5 };

// What the manager's think part is made from
struct IThink_FI_ManagerData : public ObjectData {
    /* 0x60 */ PartData* m_scriptData;
    /* 0x64 */ float m_wrongWayDelay;  // seconds the wrong way before the script hears of it
};

// A racer's place in the race
struct FI_Racer {
    // 0x80212CFC
    FI_Racer() {
        m_object = 0;
        m_lap = 0;
        m_bestLap = 0;
        m_place = 0;
        m_nextNode = 0;
        m_direction = 0;
        m_sideOffset = PickSideOffset();
        m_raceTime = RandRange(0.0f, 100.0f);
        m_distance = 0.0f;
        m_wrongWayTime = 0.0f;
        m_isPlaced = false;
    }
    float PickSideOffset() { return m_sideOffset = RandRange(-1.5f, 1.5f); }

    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ int m_lap;      // laps done; -1 before it crosses the line
    /* 0x08 */ int m_bestLap;  // the most laps done
    /* 0x0C */ int m_place;    // 1 is first
    /* 0x10 */ int m_nextNode;
    /* 0x14 */ int m_direction;  // -1 once it goes back past the track's start, else 1
    /* 0x18 */ float m_raceTime;  // random before the first race; orders the start places
    /* 0x1C */ float m_sideOffset;  // where the computer drives, across from the nodes
    /* 0x20 */ float m_distance;    // laps and nodes done
    /* 0x24 */ float m_wrongWayTime;
    /* 0x28 */ bool m_isPlaced;  // has its start place
};

class IThink_FI_Manager : public IThink {
public:
    IThink_FI_Manager();
    virtual ~IThink_FI_Manager();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();

    GameObject* GetOwnerObject() const { return IComponent::m_owner; }

    void AddRacer(const GameObjectHandle& a_object);
    // NULL if there's none
    GameObject* GetRacer(int a_index);
    // Loads the track's nodes, puts the racers on the start places and resets their records
    void SetTrack(const char* a_track);
    // Follows each racer along the nodes
    void UpdateRacers(float a_dt);
    void UpdatePlaces();
    // Which way a computer's car should head, and how far across from its line it is
    bool GetSteering(GameObject* a_object, Vector3* a_direction, float* a_side);
    // Call a function of its object's script about a racer
    void CallScript(const char* a_name, GameObject* a_racer);
    void CallScriptWithInt(const char* a_name, GameObject* a_racer, int a_value);
    void CallScriptWithFloat(const char* a_name, GameObject* a_racer, float a_value);

    /* 0x28 */ int m_racerCount;
    /* 0x2C */ int m_finishedCount;
    /* 0x30 */ FI_Racer m_racers[FI_MAX_RACERS];
    /* 0x10C */ float m_wrongWayDelay;
    /* 0x110 */ Array<Transform> m_nodes;  // along the track
    /* 0x120 */ int m_lapCount;            // the race's laps
};

IThink_FI_Manager* CreateIThink_FI_Manager(GameObject* a_object, IThink_FI_ManagerData* a_data);
void BindFIManagerLib(gmMachine* a_machine);

#endif
