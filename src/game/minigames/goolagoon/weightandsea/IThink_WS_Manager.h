#ifndef GAME_ITHINK_WS_MANAGER_H
#define GAME_ITHINK_WS_MANAGER_H

#include "engine/util/SharedString.h"
#include "engine/objects/GameObject.h"
#include "engine/physics/Transform.h"

class gmMachine;
class gmThread;
class IThink_WS_Lifter;

// Weight & Sea: The manager's think part (IThink_WS_Manager.cpp): the weights registered with it,
// lying about, carried, on a bar, thrown off or returning. The WS_Manager_ script function names are
// real (scripts); the other names and the file name are made up.

// The data of the manager's object
struct IThink_WS_ManagerData : public ObjectData {
    /* 0x60 */ PartData* m_scriptData;
    /* 0x64 */ float m_bounciness;
    /* 0x68 */ float m_weightThickness;
    /* 0x6C */ float m_gravity;
    /* 0x70 */ float m_carrySpeeds[3];
    /* 0x7C */ float m_weightRadius;
    /* 0x80 */ float m_fastReturnSpeed;
    /* 0x84 */ float m_slowReturnSpeed;
    /* 0x88 */ float m_hopSpeed;
    /* 0x8C */ float m_clearSpeed;
    /* 0x90 */ const char* m_returnSpotNames[4];
    /* 0xA0 */ float m_pickUpRange;
};

// One of the weights
struct WS_Weight {
    enum State {
        STATE_LYING,
        STATE_CARRIED,
        STATE_ON_BAR,
        STATE_THROWN_OFF,
        STATE_RETURNING
    };

    WS_Weight()
    {
        m_velocity = Vector3(0.0f, 0.0f, 0.0f);
        m_barOffset = 0.0f;
        m_object = 0;
        m_size = 0;
        m_state = STATE_LYING;
        m_holder = 0;
        m_bone0 = -1;
        m_bone1 = -1;
        m_bone2 = -1;
        m_rollAngle = 0.0f;
        m_returnSpeed = 1.0f;
    }

    /* 0x00 */ Vector3 m_velocity;
    /* 0x0C */ Vector3 m_home;     // where it returns to
    /* 0x18 */ float m_barOffset;  // in from the end of the bar
    /* 0x1C */ GameObjectHandle m_object;
    /* 0x20 */ int m_size;  // 0 to 2: letters A to C
    /* 0x24 */ int m_state;
    /* 0x28 */ GameObjectHandle m_holder;  // the player or lifter
    /* 0x2C */ int m_bone0;                // the holder's bones it's held by
    /* 0x30 */ int m_bone1;
    /* 0x34 */ int m_bone2;
    /* 0x38 */ float m_rollAngle;  // while returning
    /* 0x3C */ float m_returnSpeed;
};

// How the manager moves the weights
struct WS_ManagerSettings {
    WS_ManagerSettings()
    {
        m_bounciness = 1.0f;
        m_weightThickness = 1.0f;
        m_gravity = 0.0f;
        m_fastReturnSpeed = 1.0f;
    }

    /* 0x00 */ float m_bounciness;  // how much of its speed a weight keeps when it bounces
    /* 0x04 */ float m_weightThickness;
    /* 0x08 */ float m_gravity;
    /* 0x0C */ float m_carrySpeeds[3];  // of a player carrying each size, of the usual
    /* 0x18 */ float m_weightRadius;
    /* 0x1C */ float m_fastReturnSpeed;  // a returning weight's speed is picked between these
    /* 0x20 */ float m_slowReturnSpeed;
    /* 0x24 */ float m_hopSpeed;    // up, when a weight gets back
    /* 0x28 */ float m_clearSpeed;  // coming off the bar
    /* 0x2C */ const char* m_returnSpotNames[4];
    /* 0x3C */ GameObjectHandle m_returnSpots[4];  // where fallen weights come back from
    /* 0x4C */ float m_pickUpRange;
};

// The manager's think part (its object is GOT_WS_MANAGER)
class IThink_WS_Manager : public IThink {
public:
    enum { PLAYER_COUNT = 4 };

    IThink_WS_Manager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
        m_playerCount = 0;
    }
    virtual ~IThink_WS_Manager();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();

    // The object it's a part of
    GameObject* GetManagerObject() const { return IComponent::m_owner; }

    void AddPlayer(const GameObjectHandle& a_player);
    // Another player with the same lifter
    GameObject* FindPartner(GameObject* a_player);
    void UpdateWeights(float a_dt);
    // The nearest weight a player could pick up
    GameObject* FindWeightNear(GameObject* a_player);
    // Gives the weight to the player, held by the three bones; puts its size in a_size
    bool GrabWeight(GameObject* a_player, const char* a_leftBone, const char* a_rightBone,
                    const char* a_chestBone, GameObject* a_weight, int* a_size);
    void AttachToPlayer(WS_Weight* a_weight, GameObject* a_player, const char* a_leftBone,
                        const char* a_rightBone, const char* a_chestBone);
    // Puts the weight on the lifter's bar, a_count weights in from the end
    void PutOnBar(GameObject* a_weight, GameObject* a_lifter, const char* a_endBone,
                  const char* a_centreBone, int a_count);
    // Makes the player drop the weight it carries
    GameObject* DropWeight(GameObject* a_player);
    // Throws off all the weights on the lifter's bar, or the last one on the end by the bone
    void ThrowOffAll(GameObject* a_lifter);
    void ThrowOffOutermost(GameObject* a_lifter, const char* a_endBone);
    // The weight's letter (0 if it isn't one of them)
    unsigned char GetLetter(GameObject* a_weight);
    // The weight the object holds
    GameObject* GetHeldWeight(GameObject* a_holder);
    // The nearest weight with the letter that's lying about
    GameObject* FindLyingWeight(unsigned char a_letter, GameObject* a_player);
    // Move a weight in each state
    void UpdateLying(float a_dt, WS_Weight* a_weight, GameObject* a_object);
    void UpdateCarried(float a_dt, WS_Weight* a_weight, GameObject* a_object);
    void UpdateOnBar(float a_dt, WS_Weight* a_weight, GameObject* a_object);
    void UpdateThrownOff(float a_dt, WS_Weight* a_weight, GameObject* a_object);
    void UpdateReturning(float a_dt, WS_Weight* a_weight, GameObject* a_object);
    // Call functions in the object's script
    void CallScript(const char* a_event, GameObject* a_object);
    void CallScript(const char* a_event, GameObject* a_object, float a_value);
    void CallScript(const char* a_event, GameObject* a_object, GameObject* a_other);

    /* 0x28 */ int m_playerCount;
    /* 0x2C */ GameObjectHandle m_players[PLAYER_COUNT];
    /* 0x3C */ WS_ManagerSettings m_settings;
    /* 0x8C */ Array<WS_Weight*> m_weights;
};

// Makes the think part of a manager's object
IThink* CreateIThink_WS_Manager(GameObject* a_object, ObjectData* a_data);

// Named after their script functions (real); the gmf prefix is made up
int gmfWS_Manager_RegisterWeight(gmThread* a_thread);
int gmfWS_Manager_UnregisterWeight(gmThread* a_thread);
// Registers the manager's script functions
void BindWSManagerLib(gmMachine* a_machine);

#endif
