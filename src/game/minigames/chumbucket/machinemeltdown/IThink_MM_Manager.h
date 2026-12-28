#ifndef GAME_ITHINK_MM_MANAGER_H
#define GAME_ITHINK_MM_MANAGER_H

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include <stdlib.h>

// Machine Meltdown: the manager of the machines and the two players who repair them, and its script
// functions (IThink_MM_Manager.cpp).
// The file name is made up (the original's isn't known). The names after gmf are real (scripts),
// the rest made up.

class gmMachine;
class gmThread;

class IThink_MM_Manager : public IThink {
public:
    IThink_MM_Manager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
        m_generatorIndex = -1;
        m_players[0] = m_players[1] = 0;
        m_playerCount = 0;
        m_swapTime = RandRange(0.0f, 10.0f);
    }
    virtual ~IThink_MM_Manager();
    virtual void Release();
    virtual void Update(float a_dt);

    void AddMachine(GameObject* a_machine);
    void SetGenerator(GameObject* a_machine);
    void AddPlayer(GameObject* a_player);
    // The first player, or the second if a_player is the first
    GameObject* GetTeammate(GameObject* a_player);
    bool IsLeader(GameObject* a_player);
    // The least efficient machine with an efficiency between a_low and a_high
    GameObject* FindWorstMachine(float a_high, float a_low);
    // The same, among those near a_from
    GameObject* FindWorstMachineNear(GameObject* a_from, float a_high, float a_low, float a_distance);

    /* 0x28 */ Array<GameObjectHandle> m_machines;
    /* 0x38 */ int m_generatorIndex;  // into m_machines; -1 for none
    /* 0x3C */ GameObjectHandle m_players[2];  // the first is the leader
    /* 0x44 */ int m_playerCount;
    /* 0x48 */ float m_swapTime;  // until the players swap places
};

IThink_MM_Manager* CreateIThink_MM_Manager(GameObject* a_object, ObjectData* a_data);

// Named after their script functions (real); the gmf prefix is made up
int gmfMM_Manager_GetEfficiency(gmThread* a_thread);
int gmfMM_Manager_GetPlayer(gmThread* a_thread);

// Registers the script functions above
void BindMMManagerLib(gmMachine* a_machine);

#endif
