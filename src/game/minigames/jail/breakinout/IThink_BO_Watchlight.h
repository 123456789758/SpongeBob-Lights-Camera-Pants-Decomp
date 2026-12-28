#ifndef GAME_ITHINK_BO_WATCHLIGHT_H
#define GAME_ITHINK_BO_WATCHLIGHT_H

#include "engine/objects/ScriptedObject.h"
#include "engine/text/TextRenderer.h"

// Breakin' Out: the watch lights' think part (IThink_BO_Watchlight.cpp).
// The names are made up.

class gmMachine;
class gmThread;
class BOManager;
struct AnimControllerEntry;
struct CollisionObject;
struct BO_WatchlightWall;

// A player the light has just lost sight of or left for another, and how long they've been out of it
struct BO_LostPlayer {
    BO_LostPlayer(const GameObjectHandle& a_player, float a_timeOut) : m_player(a_player), m_timeOut(a_timeOut) {}

    operator const GameObjectHandle&() const { return m_player; }

    /* 0x00 */ GameObjectHandle m_player;
    /* 0x04 */ float m_timeOut;
};

// The light's settings, from the level
struct BO_WatchlightParams {
    /* 0x00 */ Vector3 m_idleColor;
    /* 0x0C */ Vector3 m_chargedColor;
    /* 0x18 */ Vector3 m_caughtColor;       // once a player has been in it for m_catchTime
    /* 0x24 */ float m_catchTime;
    /* 0x28 */ float m_followBoostMin;      // extra acceleration while following, growing with the charge
    /* 0x2C */ float m_followBoostMax;
    /* 0x30 */ float m_followBoostTime;     // the charge at which it's full
    /* 0x34 */ float m_acceleration;        // and deceleration
    /* 0x38 */ float m_wanderSpeed;         // the top speeds
    /* 0x3C */ float m_followSpeed;
    /* 0x40 */ float m_chargedRadius;       // the radius with a full charge, and with none
    /* 0x44 */ float m_radius;
    /* 0x48 */ float m_radiusSpeed;
    /* 0x4C */ const char* m_spotName;      // the template of the spots on the ground and walls
    /* 0x50 */ const char* m_beamName;      // never read: BOInitialise gives the beam's name
    /* 0x54 */ const char* m_beamSourceName;
    /* 0x58 */ const char* m_armName;       // the police arm's template
    /* 0x5C */ const char* m_managerName;
};

// What the light's think part is made from
struct IThink_BO_WatchlightData : public ScriptedObjectData {
    /* 0x78 */ BO_WatchlightParams m_params;
};

class IThink_BO_Watchlight : public IThink {
public:
    IThink_BO_Watchlight();
    virtual ~IThink_BO_Watchlight();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();

    GameObject* GetGameObject() { return IComponent::m_owner; }

    void SetParams(IThink_BO_WatchlightData* a_data);
    // Of the spot on the ground
    float GetRadius();
    void UpdateTarget(float a_dt);
    void UpdateFollow(float a_dt);
    void UpdateWander(float a_dt);
    void UpdateBeamWidth(float a_dt);
    void Move(float a_dt);
    void UpdateColor(float a_dt);
    void SetColor(bool a_isTinted, const RwRGBA* a_color);
    void PlaceWallSpots(const Vector3* a_source, const Vector3* a_spotScale);
    bool FitSpotToPlane(GameObject* a_spot, const Plane* a_plane, const Vector3* a_source);
    float GetWallDistanceSq(const BO_WatchlightWall* a_wall, const Vector3* a_point);
    bool Brake(float a_deceleration, float a_dt);
    float GetFollowBoost();
    void SetTarget(GameObject* a_player);
    void SendPoliceArm(GameObject* a_player);
    bool CreatePoliceArm(const GameObjectHandle& a_player);
    BOManager* GetManager();
    void Initialise(const String& a_beamName);
    void CreateWalls();
    void CheckBounds(float a_dt);
    void TurnToMiddle();
    const Vector3* GetBeamSource();
    Vector3 GetPosition();

    /* 0x28 */ Array<BO_WatchlightWall> m_walls;
    /* 0x38 */ GameObjectHandle m_wallSpots[2];
    /* 0x40 */ GameObjectHandle m_groundSpot;
    /* 0x44 */ Vector3 m_velocity;
    /* 0x50 */ Vector3 m_wanderDirection;
    /* 0x5C */ Vector3 m_spotScale;        // the ground spot's scale at the start
    /* 0x68 */ Vector3 m_beamDirection;
    /* 0x74 */ float m_beamAngle;          // half its width, as an angle
    /* 0x78 */ float m_lampRadius;
    /* 0x7C */ float m_targetRadius;
    /* 0x80 */ float m_radius;
    /* 0x84 */ float m_outTime;            // how long the target has been out of it
    /* 0x88 */ float m_wanderDelay;        // until it wanders again
    /* 0x8C */ float m_charge;
    /* 0x90 */ float m_armTimer;           // since the police arm was last called
    /* 0x94 */ float m_boundsTimer;
    /* 0x98 */ float m_colorCharge;        // the charge the colour shows
    /* 0x9C */ GameObjectHandle m_target;
    /* 0xA0 */ GameObjectHandle m_policeArm;
    /* 0xA4 */ bool m_isInitialised;
    /* 0xA5 */ bool m_isScripted;          // stopped by BOLightSetScriptedState
    /* 0xA6 */ bool m_isTurning;
    /* 0xA8 */ Array<BO_LostPlayer> m_lostPlayers;
    /* 0xB8 */ GameObjectHandle m_manager;
    /* 0xBC */ BO_WatchlightParams m_params;
    /* 0x11C */ GameObjectHandle m_beam;
    /* 0x120 */ GameObjectHandle m_beamSource;
    /* 0x124 */ GameObjectHandle m_lamp;   // the point light
};

IThink_BO_Watchlight* CreateIThink_BO_Watchlight(GameObject* a_owner, IThink_BO_WatchlightData* a_data);
// Half the size of a collision body along x
float BO_GetExtentX(CollisionObject* a_body);
void BO_SteerTowards(Vector3* a_velocity, const Vector3* a_position, const Vector3* a_goal, float a_acceleration,
                     float a_deceleration, float a_maxSpeed, float a_dt);
// Binds BOSetWanderingDirection, BOLightSetScriptedState and BOInitialise
void BindBOWatchlightLib(gmMachine* a_machine);

#endif
