#ifndef GAME_FSCLIMBINGHOLDMANAGER_H
#define GAME_FSCLIMBINGHOLDMANAGER_H

#include "engine/EngineTypes.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/util/ObjectArray.h"
#include "game/system/GameObjectType.h"

// Flingin' & Swingin': The climbing hold manager (type 0x43): it lists the holds of one zone and
// picks one by distance or by direction.
// The file name is made up (the original's isn't known). The names are made up.

// The directions FindHoldsAround looks in
enum {
    AROUND_UP_RIGHT,
    AROUND_UP,
    AROUND_UP_LEFT,
    AROUND_LEFT,
    AROUND_DOWN_LEFT,
    AROUND_DOWN,
    AROUND_DOWN_RIGHT,
    AROUND_RIGHT,
    AROUND_COUNT
};

// A hold and its distance, to sort them by
struct FSHoldDistance {
    /* 0x00 */ int m_index;  // into m_holds
    /* 0x04 */ float m_distance;
};

class FSClimbingHoldManager : public ScriptedObject {
public:
    FSClimbingHoldManager(const GameObjectHandle& a_handle);
    virtual ~FSClimbingHoldManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void OnLoaded();
    // 0x8013A060
    virtual unsigned int GetType() { return GOT_FS_CLIMBING_HOLD_MANAGER; }

    void AddHold(const GameObjectHandle& a_hold);
    // Sorts the visible holds by distance and returns the one a_fraction (0 to 1) along the list
    GameObjectHandle PickByDistance(const GameObjectHandle& a_exclude, const Vector3& a_position,
                                    bool a_skipTaken, bool a_limitDistance, float a_fraction,
                                    float a_maxDistance);
    // The hold within a_maxDistance that lies most in a_direction. With a_preferSide, holds on the
    // side a_direction leans to come first.
    GameObjectHandle PickByDirection(const GameObjectHandle& a_exclude, const Vector3& a_position,
                                     const Vector3& a_direction, bool a_preferSide, bool a_skipTaken,
                                     float a_maxDistance);
    // Fills a_around (AROUND_COUNT entries) with the free holds about a_distance from a_hold
    void FindHoldsAround(const GameObjectHandle& a_hold, GameObjectHandle* a_around, float a_distance);
    bool IsWithinReach(const GameObjectHandle& a_hold, const Vector3& a_position, float a_maxDistance);
    GameObjectHandle FindByWaypoint(unsigned int a_waypoint);

    /* 0x70 */ ObjectArray<GameObjectHandle> m_holds;
};

#endif
