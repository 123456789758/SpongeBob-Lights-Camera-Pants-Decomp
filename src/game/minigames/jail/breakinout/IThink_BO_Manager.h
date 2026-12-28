#ifndef GAME_ITHINK_BO_MANAGER_H
#define GAME_ITHINK_BO_MANAGER_H

#include "engine/objects/GameObject.h"
#include "engine/util/SharedString.h"
#include "engine/world/World.h"

// Breakin' Out: the manager's think part (IThink_BO_Manager.cpp).
// The names are made up.

class BOManager;
struct CollisionObject;
struct Plane;
class gmMachine;

// A spot a springpad can go to (DUM_springPadSafeArea, DUM_springPadHotSpot), taken while one has it
struct BO_SpringpadSpot {
    BO_SpringpadSpot() {}
    BO_SpringpadSpot(bool a_isTaken, const Vector3& a_position) : m_isTaken(a_isTaken), m_position(a_position) {}

    /* 0x00 */ bool m_isTaken;
    /* 0x04 */ Vector3 m_position;
};

// A position from the level and its number in the list it's from
struct BO_IndexedPlace {
    BO_IndexedPlace() {
        m_position.x = m_position.y = m_position.z = 0.0f;
        m_index = 0;
    }
    BO_IndexedPlace(const Vector3& a_position, int a_index) : m_position(a_position), m_index(a_index) {}

    /* 0x00 */ Vector3 m_position;
    /* 0x0C */ int m_index;
};

// A place by a sheet rope, and the rope nearest to it
struct BO_RopePlace : BO_IndexedPlace {
    BO_RopePlace() {}
    BO_RopePlace(const Vector3& a_position, int a_index, const GameObjectHandle& a_rope)
        : BO_IndexedPlace(a_position, a_index), m_rope(a_rope) {}

    /* 0x10 */ GameObjectHandle m_rope;
};

// How something goes round what's in its way
struct BO_GoRoundState {
    BO_GoRoundState()
        : m_side(0), m_start(0.0f, 0.0f, 0.0f), m_radius(0.0f), m_obstacleRadius(0.0f), m_isSteering(false) {
        m_time = 0.0f;
    }

    /* 0x00 */ int m_side;              // 0 until picked, then 1 or 2
    /* 0x04 */ Vector3 m_start;         // where it was going when it met the first obstacle
    /* 0x10 */ float m_radius;
    /* 0x14 */ float m_obstacleRadius;
    /* 0x18 */ bool m_isSteering;
    /* 0x1C */ Array<GameObjectHandle> m_visited;  // the obstacles it has met on this way
    /* 0x2C */ GameObjectHandle m_obstacle;
    /* 0x30 */ float m_time;            // how long it has been going round m_obstacle
};

// Watches whether something still gets nearer to where it's going
struct BO_StuckCheck {
    BO_StuckCheck()
        : m_target(0.0f, 0.0f, 0.0f), m_direction(0.0f, 0.0f, 0.0f), m_distance(3.4028235e38f),
          m_heldTime(0.0f), m_isSet(false) {}

    /* 0x00 */ Vector3 m_target;     // the mover's target
    /* 0x0C */ Vector3 m_direction;  // the way it faced
    /* 0x18 */ float m_distance;     // the distance left
    /* 0x1C */ float m_heldTime;     // how long none of that has improved
    /* 0x20 */ bool m_isSet;
};

// What the manager is made from
struct IThink_BO_ManagerData {
    /* 0x00 */ char m_pad[0x78];
    /* 0x78 */ float m_collectReach;  // how near its rope a player has to be to collect an inmate
    /* 0x7C */ const char* m_safeSpotName;  // the names of level objects, without their numbers
    /* 0x80 */ const char* m_hotSpotName;
    /* 0x84 */ const char* m_collectionName;
    /* 0x88 */ const char* m_escapeName;
    /* 0x8C */ const char* m_spawnName;
    /* 0x90 */ const char* m_containmentName;
    /* 0x94 */ const char* m_ropeName;
    /* 0x98 */ const char* m_lightWallName;
    /* 0x9C */ const char* m_lightBoundsName;
    /* 0xA0 */ const char* m_collisionWallName;
};

class IThink_BO_Manager : public IThink {
public:
    // The sets of springpad spots, and of places by the ropes
    enum { SPOTS_SAFE, SPOTS_HOT, SPOT_SET_COUNT };
    enum { PLACES_COLLECTION, PLACES_ESCAPE, PLACE_SET_COUNT };

    IThink_BO_Manager();
    virtual ~IThink_BO_Manager();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();

    // Takes the nearest free spot of a set (NULL if none)
    Vector3* TakeSpot(const Vector3* a_position, int a_set);
    void FreeSpot(const Vector3* a_position, int a_set);
    Vector3 GetNearestHotSpot(const Vector3* a_position);
    // The nearest place of a set (DUM_inmateCollection, DUM_inmateEscape)
    BO_RopePlace GetCollectionPlace(const Vector3* a_position);
    BO_RopePlace GetEscapePlace(const Vector3* a_position);
    BO_RopePlace GetRopePlace(const Vector3* a_position, int a_which);
    // Takes the nearest free place in the containment pen, and gives one back
    BO_IndexedPlace TakeContainmentPlace(const Vector3* a_position);
    void ReturnContainmentPlace(const BO_IndexedPlace& a_place);
    GameObjectHandle FindInmate(const RwV3d* a_position, bool a_keep, bool a_readyOnly);
    // The nearest springpad that can take inmates
    GameObjectHandle FindReadySpringpad(const Vector3* a_position);
    bool HasInmateInReach(const GameObject* a_object);
    static bool IsSpringpadReady(const GameObjectHandle* a_handle, IThink_BO_Manager* a_manager);
    void OnPlayerUpdated(GameObject* a_player);
    // The level objects named m_lightBoundsName and m_collisionWallName
    GameObjectHandle GetLightBounds();
    GameObjectHandle GetCollisionWall();
    const RwV3d& GetMiddle();
    void AddInmate(const GameObjectHandle& a_handle);
    BOManager* GetManagerObject();
    float GetCollectReachSq();
    void UpdateLighting();
    // Grows the bounds to hold the object
    void AddToBounds(GameObject* a_object);
    // Each takes a position from a level object
    void AddSpringpadSpot(GameObject* a_object, int a_set);
    void AddRopePlace(GameObject* a_object, int a_which);
    void AddContainmentPlace(GameObject* a_object);
    void AddSpawnPlace(GameObject* a_object);
    GameObject* SpawnInmate(const char* a_templateName);

    /* 0x028 */ Array<BO_SpringpadSpot> m_springpadSpots[SPOT_SET_COUNT];
    /* 0x048 */ Array<BO_RopePlace> m_ropePlaces[PLACE_SET_COUNT];
    /* 0x068 */ Array<BO_RopePlace> m_spawnPlaces;  // the free ones (DUM_inmateSpawn)
    /* 0x078 */ Array<BO_IndexedPlace> m_containmentPlaces;  // the free ones (DUM_playerContainment)
    /* 0x088 */ Array<GameObjectHandle> m_updatedPlayers;    // the players updated this frame
    /* 0x098 */ Array<GameObjectHandle> m_collectableInmates;
    /* 0x0A8 */ int m_playerCount;
    /* 0x0AC */ float m_collectReach;
    /* 0x0B0 */ const char* m_safeSpotName;
    /* 0x0B4 */ const char* m_hotSpotName;
    /* 0x0B8 */ const char* m_collectionName;
    /* 0x0BC */ const char* m_escapeName;
    /* 0x0C0 */ const char* m_spawnName;
    /* 0x0C4 */ const char* m_containmentName;
    /* 0x0C8 */ const char* m_ropeName;
    /* 0x0CC */ const char* m_lightWallName;
    /* 0x0D0 */ const char* m_lightBoundsName;
    /* 0x0D4 */ const char* m_collisionWallName;
    /* 0x0D8 */ GameObjectHandle m_lightBounds;
    /* 0x0DC */ GameObjectHandle m_collisionWall;
    /* 0x0E0 */ float m_minX;  // the area between the DUM_lightwall objects
    /* 0x0E4 */ float m_maxX;
    /* 0x0E8 */ float m_minZ;
    /* 0x0EC */ float m_maxZ;
};

IThink_BO_Manager* CreateIThink_BO_Manager(GameObject* a_owner, IThink_BO_ManagerData* a_data);
// Both are for a mover on its way somewhere: true while there's an obstacle, and while it's stuck
bool BO_UpdateGoRound(GameObject* a_object, int a_side, BO_GoRoundState* a_state, float a_dt);
bool BO_UpdateStuckCheck(GameObject* a_object, BO_StuckCheck* a_check, float a_dt);
Plane BO_GetViewPlane();
Vector3 BO_ProjectUp(const Vector3& a_position);
// Binds BOGetJailFishCount and BOSpawnJailFish
void BindBOJailfishLib(gmMachine* a_machine);

// 0x80238130
// Fills a_list with the objects named a_prefix followed by a_number, a_number + 1, ... (a_digits long),
// up to the first that's missing
template <class T>
void FindNumberedObjects(Array<T*>* a_list, const char* a_prefix, int a_number, int a_digits, bool a_clear) {
    if (a_clear) {
        a_list->Resize(0);
    }
    String format;
    format.Format("%%s%%0%dd", a_digits);
    String name;
    for (;;) {
        name.Format((const char*)format.m_chars, a_prefix, a_number);
        T* object = g_world->FindObject(name.m_chars);
        if (object == 0) {
            break;
        }
        a_list->Add(object);
        a_number++;
    }
}

// 0x8023826C, 0x80238394
// The entry nearest a_position along the ground (a default one if the list is empty), taken out if
// a_remove
template <class T>
T BO_FindNearestPlace(const Vector3* a_position, Array<T>& a_list, bool a_remove) {
    unsigned int best = -1;
    float bestDistance = 3.4028235e38f;
    for (unsigned int i = 0; i < a_list.m_size; i++) {
        Vector3 offset = a_list.m_data[i].m_position - *a_position;
        float distance = offset.x * offset.x + offset.z * offset.z;
        if (distance < bestDistance) {
            best = i;
            bestDistance = distance;
        }
    }
    if (best != -1) {
        T result = a_list.m_data[best];
        if (a_remove) {
            a_list.RemoveAt(best);
        }
        return result;
    }
    return T();
}

#endif
