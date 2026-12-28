#ifndef GAME_ITHINK_LS_MANAGER_H
#define GAME_ITHINK_LS_MANAGER_H

// Loot Scootin': The manager's think part (IThink_LS_Manager.cpp): the ingots thrown into the chest
// or dropped on the deck, the cannonballs and the rocking of the ship.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

#include "engine/EngineTypes.h"
#include "engine/util/ValueArray.h"
#include "engine/objects/GameObject.h"
#include "game/util/RenderMatrix.h"
#include "engine/objects/ModelObject.h"
#include "engine/camera/Camera.h"
#include "engine/objects/ScriptedObject.h"

// An ingot knocked off a stack
struct LSDroppedIngot {
    LSDroppedIngot(const Vector3& a_pivot, float a_radius, const GameObjectHandle& a_ingot,
                   const GameObjectHandle& a_player)
        : m_pivot(a_pivot), m_radius(a_radius), m_ingot(a_ingot), m_player(a_player) {}

    /* 0x00 */ Vector3 m_pivot;  // where the toppling stack stood
    /* 0x0C */ float m_radius;   // from the pivot; -1 if it was only scattered
    /* 0x10 */ float unk10;      // never used
    /* 0x14 */ GameObjectHandle m_ingot;
    /* 0x18 */ GameObjectHandle m_player;  // whose it was
};

// A thrown ingot's height: square t^2 + linear t + constant
struct LSThrowCurve {
    /* 0x00 */ float m_square;
    /* 0x04 */ float m_linear;
    /* 0x08 */ float m_constant;
};

// An ingot flying into the chest
struct LSThrownIngot {
    LSThrownIngot(const GameObjectHandle& a_ingot, const GameObjectHandle& a_player)
        : m_ingot(a_ingot), m_player(a_player), unk8(-1.0f), unkC(0.0f) {}

    /* 0x00 */ GameObjectHandle m_ingot;
    /* 0x04 */ GameObjectHandle m_player;
    /* 0x08 */ float unk8;     // set to -1, never read
    /* 0x0C */ float unkC;     // set to 0, never read
    /* 0x10 */ float m_speed;  // how far along the curve it gets; more than 1 arrives early
    /* 0x14 */ LSThrowCurve m_curve;
    /* 0x20 */ float m_startTime;
    /* 0x24 */ float m_fallSpeed;  // for the last part of the flight, under gravity
    /* 0x28 */ Vector3 m_start;
    /* 0x34 */ bool m_hasEnteredChest;
};

// A player a cannonball is touching
struct LSCannonballContact {
    LSCannonballContact(const GameObjectHandle& a_player, float a_timeLeft)
        : m_player(a_player), m_timeLeft(a_timeLeft) {}
    bool operator==(const GameObjectHandle& a_player) const { return m_player == a_player; }

    /* 0x00 */ GameObjectHandle m_player;
    /* 0x04 */ float m_timeLeft;  // out of touch, until it can hit them again
};

struct LSCannonball {
    LSCannonball(const GameObjectHandle& a_ball, const RwV3d& a_position)
        : m_ball(a_ball), m_lastPosition(a_position) {}

    /* 0x00 */ GameObjectHandle m_ball;
    /* 0x04 */ Vector3 m_lastPosition;
    /* 0x10 */ ValueArray<LSCannonballContact> m_contacts;
};

// Something the scripts put on the ship, and where
struct LSStationaryObject {
    /* 0x00 */ GameObjectHandle m_object;
    /* 0x10 */ RenderMatrix m_matrix;
};

// The manager's tuning from the object data
struct LSManagerParams {
    /* 0x00 */ float m_throwSpeed;  // of a thrown ingot's flight
    /* 0x04 */ float unk4;          // only copied with m_params
    /* 0x08 */ float unk8;          // only copied with m_params
    /* 0x0C */ float m_lightSway;              // how far the ship's lean moves the light
    /* 0x10 */ const char* m_lightMaterial;    // its animation is set from the ship's lean
    /* 0x14 */ const char* m_shipName;         // the object whose rotation rocks the ship
    /* 0x18 */ const char* m_boundsPrefix;     // the objects marking where players can be
    /* 0x1C */ const char* m_chestName;
};

struct LSManagerData : public ScriptedObjectData {
    /* 0x78 */ LSManagerParams m_params;
};

// The manager: the think part of the level's manager object
class IThink_LS_Manager : public IThink {
public:
    IThink_LS_Manager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0)
    {
        m_playerCount = 0;
        m_isSetUp = false;
        m_lightAnimLength = 0.0f;
        m_time = 0.0f;
        m_minX = 3.4028235e38f;
        m_maxX = -3.4028235e38f;
        m_minZ = 3.4028235e38f;
        m_maxZ = -3.4028235e38f;
    }
    virtual ~IThink_LS_Manager();
    virtual void Release();
    virtual bool Activate();
    virtual void Deactivate();
    virtual void Update(float a_dt);

    // The ship's down direction
    Vector3 GetShipDown();
    // Once every player has had a step, drops their old contacts
    void NotePlayerUpdated(GameObject* a_player);
    // The ingots of a_source's stack fall over around a_pivot
    void ToppleStack(const GameObject* a_source, const Vector3& a_pivot,
                     const Array<GameObjectHandle>& a_ingots);
    // The ingots of a_source's stack are thrown about
    void ScatterStack(const GameObject* a_source, const Vector3& a_position,
                      const Array<GameObjectHandle>& a_ingots);
    void ThrowIntoChest(IThink* a_source, const Array<GameObjectHandle>& a_ingots);
    // a_order: 0 for the first ingot, towards 1 for the last
    void ThrowIngot(IThink* a_source, GameObjectHandle a_ingot, float a_order);
    // Once the zone's ready, finds its cameras and stops the light's animation
    void SetUpShip();
    GameObject* GetChest();
    // Widens the player bounds to take a_object in
    void AddToBounds(GameObject* a_object);
    void UpdateRocking(float a_dt);
    void UpdateIngots(float a_dt);
    void UpdateCannonballs(float a_dt);
    // False once it's hit something and is gone
    bool UpdateDroppedIngot(LSDroppedIngot& a_dropped, float a_dt);
    float GetLightAnimLength();
    GameObject* GetShip();
    // Takes a_object off its parent and starts its physics
    void DetachIngot(GameObject* a_object, bool a_isDropped);

    /* 0x28 */ Array<GameObjectHandle> m_updatedPlayers;
    /* 0x38 */ Array<LSDroppedIngot> m_droppedIngots;
    /* 0x48 */ Array<LSThrownIngot> m_thrownIngots;
    /* 0x58 */ float m_time;
    /* 0x5C */ ValueArray<LSCannonball> m_cannonballs;
    /* 0x6C */ LSManagerParams m_params;
    /* 0x8C */ Array<LSStationaryObject> m_stationaryObjects;
    /* 0x9C */ Array<GameObjectHandle> m_cameras;
    /* 0xAC */ GameObjectHandle m_dutchman;
    /* 0xB0 */ GameObjectHandle m_ship;
    /* 0xB4 */ GameObjectHandle m_chest;
    /* 0xB8 */ float m_lightAnimLength;
    /* 0xBC */ bool m_isSetUp;
    /* 0xC0 */ unsigned int m_playerCount;
    // Where players can be
    /* 0xC4 */ float m_minX;
    /* 0xC8 */ float m_maxX;
    /* 0xCC */ float m_minZ;
    /* 0xD0 */ float m_maxZ;
};

// Makes a_object's think part
IThink* CreateIThink_LS_Manager(GameObject* a_object, LSManagerData* a_data);
// Where the line straight up from the point meets the near plane (no more than 25 up)
Vector3 LS_PointAboveOnNearPlane(const Vector3& a_point);

#endif
