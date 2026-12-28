#ifndef GAME_ITHINK_SR_MANAGER_H
#define GAME_ITHINK_SR_MANAGER_H

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"

class gmMachine;
class gmThread;

// Surf Resc-Goo: The manager's think part, which drifts the items out to sea and can hold a whirlpool
// that pulls them in (IThink_SR_Manager.cpp). The SR_ script function names are real (scripts);
// the other names and the file name are made up.

// A stretch of the water (the buoys mark them) and what an item caught in it is worth
struct SR_Band {
    /* 0x00 */ int m_points;
    /* 0x04 */ int m_beachBallPoints;
    /* 0x08 */ float m_end;  // where it ends, in z from the manager's object
};

// What the manager's think part is made from
struct IThink_SR_ManagerData : public ObjectData {
    /* 0x60 */ PartData* m_scriptData;
    /* 0x64 */ SR_Band m_bands[4];
    /* 0x94 */ float m_horizon;  // z from the manager's object; casts reach this far at full power
    /* 0x98 */ float m_waveAmplitude;
    /* 0x9C */ float m_wavePeriod;
    /* 0xA0 */ float m_waveScale;  // z is divided by this before it shifts the wave's phase
};

// An item drifting out to sea
struct SR_Item {
    // Inline; only used by SR_RegisterItem
    SR_Item(float a_speed) {
        m_band = 0;
        m_object.m_value = 0;
        m_points = 0;
        m_isInWhirlpool = false;
        m_isBeachBall = false;
        m_velocity.x = a_speed;
        m_velocity.y = 0.0f;
        m_velocity.z = 0.0f;
        m_isSinking = false;
    }

    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ int m_band;    // the stretch of water it's in
    /* 0x08 */ int m_points;  // set when it's caught
    /* 0x0C */ bool m_isInWhirlpool;
    /* 0x10 */ Vector3 m_velocity;  // until the whirlpool has it, x is its speed out to sea
    /* 0x1C */ bool m_isBeachBall;
    /* 0x1D */ bool m_isSinking;  // past the last stretch or destroyed: it can't be caught
};

// The whirlpool that pulls items, set by SR_ActivateWhirlPool. No script calls that: the level's
// whirlpools only shoot out beach balls.
struct SR_Whirlpool {
    // Inline in the factory
    SR_Whirlpool() {
        m_object.m_value = 0;
        m_innerRadius = m_outerRadius = 0.0f;
        m_swirlSpeed = m_pullSpeed = 0.0f;
        m_lastPos.x = m_lastPos.y = m_lastPos.z = 0.0f;
    }

    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ float m_innerRadius;  // an item this near is swallowed
    /* 0x08 */ float m_outerRadius;  // and this near, caught
    /* 0x0C */ float m_swirlSpeed;   // round the middle, at the middle
    /* 0x10 */ float m_pullSpeed;    // towards the middle
    /* 0x14 */ Vector3 m_lastPos;
};

// The manager's think part
class IThink_SR_Manager : public IThink {
public:
    IThink_SR_Manager();
    virtual ~IThink_SR_Manager();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();

    // The object it's a part of
    GameObject* GetManagerObject() const { return IComponent::m_owner; }

    // Drifts, swirls and sinks the items
    void UpdateItems(float a_dt);
    // Frees an item and destroys its object
    void DestroyItem(SR_Item* a_item);
    // Whether the object's item can still be caught
    bool IsItemAfloat(GameObjectHandle a_object);
    // Sinks all the items (a_sink), or destroys them
    void DestroyAllItems(bool a_sink);
    // Where a cast of the power lands (a_target), and the item there
    GameObjectHandle AimCast(float a_power, float a_range, Vector3& a_start, Vector3& a_target);
    // The first item in range of the target, moving the target onto it
    GameObjectHandle FindItemNear(float a_range, Vector3& a_target, const Vector3& a_from);
    // Takes out the item nearest the position, if one's in range
    SR_Item* CatchItem(float a_range, const Vector3& a_pos);
    // An item for the computer to go for
    GameObjectHandle PickItem(GameObjectHandle a_exclude);
    // How far out the object's item is (0 to 1 of the way to the horizon)
    float GetItemDistance(GameObjectHandle a_object);
    // The water's height at z
    float GetWaterHeight(float a_z);

    /* 0x28 */ SR_Whirlpool m_whirlpool;
    /* 0x48 */ Array<SR_Item*> m_items;
    /* 0x58 */ float m_time;
    /* 0x5C */ float m_waveAmplitude;
    /* 0x60 */ float m_wavePeriod;
    /* 0x64 */ float m_waveScale;
    /* 0x68 */ SR_Band m_bands[4];
    /* 0x98 */ float m_horizon;
    /* 0x9C */ float m_startZ;  // the manager object's z, where the water starts
};

// Makes the think part of a manager's object
IThink_SR_Manager* CreateIThink_SR_Manager(GameObject* a_object, IThink_SR_ManagerData* a_data);
// Registers the manager's script functions
void BindSRManagerLib(gmMachine* a_machine);
// The think part of the script's object (NULL if it isn't a manager)
IThink_SR_Manager* GetSRManager(gmThread* a_thread);

// Named after their script functions (real); the gmf prefix is made up
int gmfSR_RegisterItem(gmThread* a_thread);
int gmfSR_ActivateWhirlPool(gmThread* a_thread);

#endif
