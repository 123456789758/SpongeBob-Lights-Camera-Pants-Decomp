#ifndef GAME_ITHINK_TW_MANAGER_H
#define GAME_ITHINK_TW_MANAGER_H

#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"

// Tethered & Weathered: The manager (IThink_TW_Manager.cpp): the think part of the type 0x3C
// object. It runs the wind and everything it blows past the players.
// The file name is made up (the original's isn't known). The gmf functions are named after their
// script functions (real); the other names are made up. Unknown things keep their address names.

class gmMachine;
class gmThread;

// The manager's tuning from the object data, copied field by field
struct IThink_TW_ManagerSettings {
    /* 0x00 */ float m_windChangeTimeMin;
    /* 0x04 */ float m_windChangeTimeMax;
    /* 0x08 */ float m_windAcceleration;
    /* 0x0C */ float m_gustStrengthMin;
    /* 0x10 */ float m_gustStrengthMax;
    /* 0x14 */ float m_gustTimeMin;
    /* 0x18 */ float m_gustTimeMax;
    /* 0x1C */ float m_gustPauseMin;
    /* 0x20 */ float m_gustPauseMax;
    /* 0x24 */ float m_clamSpawnTimeMin;
    /* 0x28 */ float m_clamSpawnTimeMax;
    /* 0x2C */ float m_edgeX;  // things past this x on either side are gone
    /* 0x30 */ float m_clamSpeedMin;  // times the wind
    /* 0x34 */ float m_clamSpeedMax;
    /* 0x38 */ float m_clamHeightMin;
    /* 0x3C */ float m_clamHeightMax;
    /* 0x40 */ float m_clamCatchRadius;
    /* 0x44 */ float m_clamBobSpeed;
    /* 0x48 */ float m_clamThrowSpeed;
    /* 0x4C */ float m_clamThrowBoost;  // extra per unit outside the throw boost x range
    /* 0x50 */ float m_clamGravity;
    /* 0x54 */ float m_clamFallWindFactor;
    /* 0x58 */ float m_clamJitterTime;   // on the floor before it jitters
    /* 0x5C */ float m_clamFlyAwayTime;  // on the floor before it flies away
    /* 0x60 */ float unk60;              // loaded from the level, never read
    /* 0x64 */ float m_clamScatterRiseMin;
    /* 0x68 */ float m_clamScatterRiseMax;
    /* 0x6C */ float unk6C;              // loaded from the level, never read
    /* 0x70 */ float m_clamFlyAwayRise;
    /* 0x74 */ float m_clamJitterSpeed;
    /* 0x78 */ float m_clamJitterChance;
    /* 0x7C */ float m_tumbleweedSpawnTimeMin;
    /* 0x80 */ float m_tumbleweedSpawnTimeMax;
    /* 0x84 */ float m_tumbleweedSpeedMin;
    /* 0x88 */ float m_tumbleweedSpeedMax;
    /* 0x8C */ float m_tumbleweedFloorY;
    /* 0x90 */ float m_tumbleweedKickBounce;  // off a runner holding the kite
    /* 0x94 */ float m_tumbleweedBounceMin;
    /* 0x98 */ float m_tumbleweedBounceMax;
    /* 0x9C */ float m_tumbleweedGravity;
    /* 0xA0 */ float m_tumbleweedBounciness;
    /* 0xA4 */ float m_tumbleweedHitRadius;
    /* 0xA8 */ float m_jellyfishWindFactor;
    /* 0xAC */ float m_jellyfishMinY;
    /* 0xB0 */ float m_jellyfishMaxY;
    /* 0xB4 */ float m_jellyfishDriftTimeMin;
    /* 0xB8 */ float m_jellyfishDriftTimeMax;
    /* 0xBC */ float m_jellyfishDriftSpeed;
    /* 0xC0 */ float m_jellyfishDriftRangeX;
    /* 0xC4 */ float m_jellyfishDriftRangeY;
    /* 0xC8 */ float unkC8;  // loaded from the level, never read
    /* 0xCC */ float unkCC;  // loaded from the level, never read
    /* 0xD0 */ float unkD0;  // loaded from the level, never read
    /* 0xD4 */ float unkD4;  // loaded from the level, never read
    /* 0xD8 */ float unkD8;  // loaded from the level, never read
    /* 0xDC */ float m_debrisSpawnTimeMin;
    /* 0xE0 */ float m_debrisSpawnTimeMax;
    /* 0xE4 */ float m_debrisSpeedMin;
    /* 0xE8 */ float m_debrisSpeedMax;
    /* 0xEC */ float m_debrisHeightMin;
    /* 0xF0 */ float m_debrisHeightMax;
    /* 0xF4 */ float m_debrisWindFactor;
    /* 0xF8 */ float m_throwBoostMinX;
    /* 0xFC */ float m_throwBoostMaxX;
};

// The type 0x3C object's data
struct TWManagerData : public ScriptedObjectData {
    /* 0x78 */ IThink_TW_ManagerSettings m_settings;
};

struct TW_Clam {
    // m_state
    enum {
        STATE_FLYING,
        STATE_ON_TAIL,  // held on a kite's tail
        STATE_THROWN,
        STATE_ON_GROUND,
        STATE_SCATTERED,  // falling after its kite crashed
        STATE_FLYING_AWAY
    };

    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ float m_speed;      // across; times the wind while it flies
    /* 0x08 */ float m_riseSpeed;
    /* 0x0C */ float m_height;     // where it came in
    /* 0x10 */ int m_state;
    /* 0x14 */ GameObjectHandle m_kite;
    /* 0x18 */ int m_tailIndex;    // which pair of tail points
    /* 0x1C */ float m_groundTime;
};

// Tumbleweeds are a leftover: the script turns them off, so none is made
struct TW_Tumbleweed {
    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ float m_speed;  // times the wind
    /* 0x08 */ float m_riseSpeed;
    /* 0x0C */ float m_bounceSpeed;
    /* 0x10 */ float m_topSpeed;
};

// Jellyfish are a leftover too: none is made
struct TW_Jellyfish {
    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ float m_speed;  // from the script; its sign is the way it swims
    /* 0x08 */ Vector3 m_drift;
    /* 0x14 */ float m_driftTimer;  // until it picks a new target
    /* 0x18 */ Vector3 m_driftTarget;
};

// Freed when its time is up (nothing adds any)
struct TW_TimedObject {
    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ float m_timeLeft;
};

struct TW_Debris {
    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ float m_speed;
    /* 0x08 */ float unk8;  // never used
    /* 0x0C */ float unkC;  // never used
};

class IThink_TW_Manager : public IThink, public IThink_TW_ManagerSettings {
public:
    IThink_TW_Manager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
        m_windChangeTimer = 5.0f;
        m_wind = -1.0f;
        m_targetWind = -1.0f;
        m_clamTimer = 0.0f;
        m_tumbleweedTimer = 0.0f;
        m_debrisTimer = 0.0f;
        m_gustStrength = 0.0f;
        m_gustTimer = 0.0f;
        m_windTurned = false;
        m_gustFade = 0.0f;
        m_jellyfishEnabled = false;
        m_clamsEnabled = false;
        m_debrisEnabled = false;
        m_tumbleweedsEnabled = false;
        m_windChangeEnabled = false;
    }
    virtual ~IThink_TW_Manager();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();

    // The wind (negative blows left): the steady wind plus the gust
    float GetWind() const {
        return m_wind < 0.0f ? m_wind - m_gustFade * m_gustStrength
                             : m_wind + m_gustFade * m_gustStrength;
    }
    void UpdateWind(float a_dt);
    void UpdateClams(float a_dt);
    void UpdateTumbleweeds(float a_dt);
    void UpdateJellyfish(float a_dt);
    void UpdateTimedObjects(float a_dt);
    void UpdateDebris(float a_dt);
    // A runner under a clam collects it
    bool TryCollectClam(const Vector3* a_position, GameObject* a_clam);
    // A kite near a clam takes it on its tail
    bool TryGrabClam(TW_Clam* a_clam);
    void LandClam(TW_Clam* a_clam, GameObject* a_object);
    // The clams on a kite's tail are scattered (after a crash) or thrown
    void DropClams(GameObject* a_kite, bool a_crashed, float a_direction);
    // Whether there's a tumbleweed upwind of a_position within reach
    bool IsTumbleweedNear(const float* a_position, float a_radius);
    // Moves a_position to the thrown or landed clam nearest it along x
    bool FindNearestClam(float* a_position);
    void ManagerCreateJellyfish(Vector3* a_position, float a_speed);

    // Set by the scripts
    /* 0x128 */ bool m_jellyfishEnabled;
    /* 0x129 */ bool m_debrisEnabled;
    /* 0x12A */ bool m_clamsEnabled;
    /* 0x12B */ bool m_tumbleweedsEnabled;
    /* 0x12C */ bool m_windChangeEnabled;
    /* 0x130 */ int m_playerCount;
    /* 0x134 */ Array<Vector3> m_playerPositions;
    /* 0x144 */ Array<GameObject*> m_players;
    /* 0x154 */ float m_wind;
    /* 0x158 */ float m_windChangeTimer;
    /* 0x15C */ bool m_windTurned;  // it changed direction this step
    /* 0x160 */ float m_targetWind;
    /* 0x164 */ float m_gustStrength;  // 0 between gusts
    /* 0x168 */ float m_gustTimer;
    /* 0x16C */ float m_gustFade;  // how much of the gust is felt, 0 to 1
    /* 0x170 */ Array<TW_Clam> m_clams;
    /* 0x180 */ float m_clamTimer;
    /* 0x184 */ Array<TW_Tumbleweed> m_tumbleweeds;
    /* 0x194 */ float m_tumbleweedTimer;
    /* 0x198 */ Array<TW_Jellyfish> m_jellyfish;
    /* 0x1A8 */ Array<TW_TimedObject> m_timedObjects;
    /* 0x1B8 */ Array<TW_Debris> m_debris;
    /* 0x1C8 */ float m_debrisTimer;
};

IThink_TW_Manager* CreateIThink_TW_Manager(GameObject* a_object, TWManagerData* a_data);
// -20 if there's no floor under a_position
float TW_GetFloorHeight(GameObject* a_object, const float* a_position);

// Named after their script functions (real); the gmf prefix is made up
int gmfTW_ManagerCreateJellyfish(gmThread* a_thread);
int gmfTW_ManagerEnableJellyfish(gmThread* a_thread);
int gmfTW_ManagerEnableDebris(gmThread* a_thread);
int gmfTW_ManagerEnableClams(gmThread* a_thread);
int gmfTW_ManagerEnableTumbleweed(gmThread* a_thread);
int gmfTW_ManagerEnableWindChange(gmThread* a_thread);
int gmfTW_ManagerGetWindVelocity(gmThread* a_thread);
int gmfTW_DestroyAllClams(gmThread* a_thread);

void BindTWManagerLib(gmMachine* a_machine);

#endif
