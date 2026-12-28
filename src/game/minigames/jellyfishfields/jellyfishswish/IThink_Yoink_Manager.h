#ifndef GAME_ITHINK_YOINK_MANAGER_H
#define GAME_ITHINK_YOINK_MANAGER_H

#include "engine/objects/GameObject.h"

// Jellyfish Swish: The manager's think part (IThink_Yoink_Manager.cpp), which keeps the jellyfish
// and flies the caught ones into the bins, and its script functions.
// The file name is made up (the original's isn't known). The gmf functions are named after their
// script functions (real); the other names are made up.

struct PartData;
class YoinkManager;
class gmMachine;
class gmThread;

// What the manager is made from (only what's read is named)
struct Yoink_ManagerData : public ObjectData {
    /* 0x60 */ PartData* m_scriptData;
    // A flight's length in seconds and height, each plus or minus its variance
    /* 0x64 */ float m_flightTime;
    /* 0x68 */ float m_flightTimeVariance;
    /* 0x6C */ float m_flightHeight;
    /* 0x70 */ float m_flightHeightVariance;
};

// A jellyfish the scripts registered
struct Yoink_Jellyfish {
    enum { SWIMMING, CAUGHT, SLUNG, BINNED };

    Yoink_Jellyfish() {
        m_object = 0;
        m_catcher = 0;
        m_score = 0;
        m_state = SWIMMING;
        m_flightTimeLeft = 0.0f;
        m_flightTime = 0.0f;
        m_flightHeight = 0.0f;
        m_from.z = m_from.y = m_from.x = 0.0f;
        m_to.z = m_to.y = m_to.x = 0.0f;
    }

    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ GameObjectHandle m_catcher;  // the player
    /* 0x08 */ int m_score;
    /* 0x0C */ int m_state;
    // The flight to the bin
    /* 0x10 */ float m_flightTimeLeft;
    /* 0x14 */ float m_flightTime;
    /* 0x18 */ float m_flightHeight;
    /* 0x1C */ Vector3 m_from;
    /* 0x28 */ Vector3 m_to;
};

// A registered player
struct Yoink_PlayerEntry {
    // 0x8024A360
    Yoink_PlayerEntry() {
        m_player = 0;
    }
    /* 0x00 */ GameObjectHandle m_player;
};

class IThink_Yoink_Manager : public IThink {
public:
    IThink_Yoink_Manager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) { m_playerCount = 0; }
    virtual ~IThink_Yoink_Manager();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();

    // Nothing reads the list
    void AddPlayer(const GameObjectHandle& a_player);
    void UpdateSlungJellyfish(float a_dt);
    // Catches the swimming jellyfish within a_radius of a_position (z is ignored)
    void CatchJellyfish(float a_radius, const Vector3* a_position, GameObject* a_catcher);
    bool IsHoldingJellyfish(GameObject* a_player);
    // Calls OnSlung on the jellyfish a_player holds
    void CallOnSlung(GameObject* a_player);
    // NULL if none is swimming
    GameObject* PickSwimmingJellyfish();
    bool IsSwimming(GameObject* a_jellyfish);
    // Call the manager's script function, and a jellyfish's
    void CallManagerScript(const char* a_name, GameObject* a_catcher, int a_score);
    void CallJellyfishScript(GameObject* a_jellyfish, const char* a_name);
    void CallJellyfishScriptWithPlayer(GameObject* a_jellyfish, const char* a_name, GameObject* a_catcher);

    /* 0x28 */ int m_playerCount;
    /* 0x2C */ Yoink_PlayerEntry m_players[4];
    // As in Yoink_ManagerData
    /* 0x3C */ float m_flightTime;
    /* 0x40 */ float m_flightTimeVariance;
    /* 0x44 */ float m_flightHeight;
    /* 0x48 */ float m_flightHeightVariance;
    /* 0x4C */ Array<Yoink_Jellyfish*> m_jellyfish;
};

IThink_Yoink_Manager* CreateIThink_Yoink_Manager(YoinkManager* a_object, Yoink_ManagerData* a_data);

// Named after their script functions (real); the gmf prefix is made up
int gmfYoink_Manager_RegisterJellyFish(gmThread* a_thread);
int gmfYoink_Manager_UnregisterJellyFish(gmThread* a_thread);
int gmfYoink_Manager_SetBinTarget(gmThread* a_thread);
void BindYoinkManagerLib(gmMachine* a_machine);

#endif
