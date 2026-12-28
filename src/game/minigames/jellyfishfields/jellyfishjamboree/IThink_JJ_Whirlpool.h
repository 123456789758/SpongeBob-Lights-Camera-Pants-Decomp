#ifndef GAME_ITHINK_JJ_WHIRLPOOL_H
#define GAME_ITHINK_JJ_WHIRLPOOL_H

// Jellyfish Jamboree: A whirlpool's think part (IThink_JJ_Whirlpool.cpp): it pulls the players and
// jellyfish near it in, spins them round and flings them out.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJManager.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Jellyfish.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Player.h"

class gmMachine;
class IThink_JJ_Player;
class OccupantTracker;

// A vector that starts at zero
struct IThink_JJ_ZeroVector : public Vector3 {
    IThink_JJ_ZeroVector() { x = y = z = 0.0f; }
    using Vector3::operator=;
};

class IThink_JJ_Whirlpool : public IThink {
public:
    // Inlined in CreateIThink_JJ_Whirlpool
    IThink_JJ_Whirlpool() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0), m_size(0.0f), unk3C(true), m_isFullyGrown(false),
        m_entryRadius(0.0f), m_thresholdHysteresis(0.0f), m_shrinkRate(0.0f), m_spinRadiusRateOfChange(0.0f), m_spinRadiusMin(0.0f), m_spinRadiusMax(0.0f),
        m_circleForce(0.0f), m_pullForce(0.0f), m_playerSpeedMultiplier(0.0f), m_playerExitSpeedMultiplier(0.0f), m_playerExitSpeedMin(0.0f), m_jellyfishSpeedMultiplier(0.0f),
        m_jellyfishExitSpeedMultiplier(0.0f), m_jellyfishExitSpeedMin(0.0f), m_jellyfishExitDeceleration(0.0f), m_whirlpoolLifetime(0.0f), m_originYOffset(0.0f), m_jellyfishCaughtSpinSpeed(0.0f),
        m_jellyfishSpinAcceleration(0.0f), m_whirlpoolTime(0.0f), m_exitBlockCheckRadius(0.0f) {
        m_stuckFlingCount = 0;
        m_age = 0.0f;
        m_spinRadius = 0.4f;
    }
    virtual ~IThink_JJ_Whirlpool();
    virtual void Update(float a_dt);
    // Hides the object
    virtual bool Activate();
    virtual void Release();
    // Adds it to the manager's whirlpools and reads its values from its script
    virtual void OnPostLoaded();
    virtual void Deactivate();

    // Ends its life now
    void Expire();
    // Grows it towards its full size
    void Grow(float a_dt);
    float GetRadius() const;
    // The radius within which a_object is caught
    float GetRadiusFor(GameObject* a_object) const;
    float GetPlayerRadius(IThink_JJ_Player* a_player) const;
    // From 0.8 to 1.2 times the entry radius, by a_skill
    float GetRadiusAt(float a_skill) const;
    // A random change of the spinning radius, per second
    float GetRandomRadiusChange() const;
    // Pulls a caught a_object round and in, or flings it out
    void PullIn(GameObject* a_object, OccupantTracker* a_tracker, float a_dt);
    void MovePlayer(GameObject* a_player, OccupantTracker* a_tracker, Vector3 a_velocity,
                    bool a_isFlingingOut, float a_dt, float a_closeness);
    void MoveJellyfish(GameObject* a_jellyfish, OccupantTracker* a_tracker, Vector3 a_velocity,
                       bool a_isFlingingOut, float a_dt, float a_closeness);
    // Whether to fling a_object out now, a player only if the way out is clear
    bool ShouldFlingOut(GameObject* a_object, const Vector3* a_position, OccupantTracker* a_tracker,
                        Vector3 a_direction);
    bool IsExitClear(const Vector3* a_position, const Vector3* a_direction);
    // The manager's object (found by name the first time)
    GameObject* GetManagerObject();
    // Catches or lets go of a jellyfish or a player (T is its think part) at a_distanceSq from it,
    // and moves it if caught
    template <class T>
    void UpdateCatch(GameObject* a_object, float a_distanceSq, float a_dt);

    /* 0x28 */ float m_age;
    /* 0x2C */ float m_spinRadius;
    /* 0x30 */ int m_stuckFlingCount;  // flings in a row that didn't get a player out; 3 end it
    /* 0x34 */ bool m_hasJustExpired;
    /* 0x38 */ float m_size;  // how far it has grown, from 0 to 1
    /* 0x3C */ bool unk3C;    // set to true, never read
    /* 0x3D */ bool m_isFullyGrown;
    // Values from its script
    /* 0x40 */ float m_entryRadius;
    /* 0x44 */ float m_thresholdHysteresis;  // how much further out a caught one is let go
    /* 0x48 */ float m_shrinkRate;
    /* 0x4C */ float m_spinRadiusRateOfChange;
    /* 0x50 */ float m_spinRadiusMin;
    /* 0x54 */ float m_spinRadiusMax;
    /* 0x58 */ float m_circleForce;
    /* 0x5C */ float m_pullForce;
    /* 0x60 */ float m_playerSpeedMultiplier;
    /* 0x64 */ float m_playerExitSpeedMultiplier;
    /* 0x68 */ float m_playerExitSpeedMin;
    /* 0x6C */ float m_jellyfishSpeedMultiplier;
    /* 0x70 */ float m_jellyfishExitSpeedMultiplier;
    /* 0x74 */ float m_jellyfishExitSpeedMin;
    /* 0x78 */ float m_jellyfishExitDeceleration;
    /* 0x7C */ float m_whirlpoolLifetime;
    /* 0x80 */ float m_originYOffset;
    /* 0x84 */ float m_jellyfishCaughtSpinSpeed;
    /* 0x88 */ float m_jellyfishSpinAcceleration;
    /* 0x8C */ IThink_JJ_ZeroVector m_jellyfishSpinAxis;
    /* 0x98 */ float m_whirlpoolTime;  // how long before a player is flung out
    /* 0x9C */ float m_exitBlockCheckRadius;
    /* 0xA0 */ Array<GameObjectHandle> unkA0;  // never used
    /* 0xB0 */ GameObjectHandle m_manager;
};

IThink_JJ_Whirlpool* CreateIThink_JJ_Whirlpool(GameObject* a_object, ObjectData* a_data);
// Registers nothing: the whirlpool has no script functions
void BindJJWhirlpoolLib(gmMachine* a_machine);

// The think part of a jellyfish or a player, the OccupantTracker it keeps, and whether it lets
// a_whirlpool catch it (or go on having it)
template <class T>
inline T* JJ_GetThinkPart(GameObject* a_object);
template <>
inline IThink_JJ_Jellyfish* JJ_GetThinkPart<IThink_JJ_Jellyfish>(GameObject* a_object)
{
    return JJ_GetJellyfishThink(a_object);
}
template <>
inline IThink_JJ_Player* JJ_GetThinkPart<IThink_JJ_Player>(GameObject* a_object)
{
    return JJ_GetPlayerThink(a_object);
}
inline OccupantTracker* JJ_GetWhirlpoolTracker(IThink_JJ_Jellyfish* a_jellyfish)
{
    OccupantTracker* tracker = &a_jellyfish->m_whirlpool;
    return tracker;
}
inline OccupantTracker* JJ_GetWhirlpoolTracker(IThink_JJ_Player* a_player)
{
    OccupantTracker* tracker = &a_player->m_whirlpool;
    return tracker;
}
inline bool JJ_TrackWhirlpool(IThink_JJ_Jellyfish* a_jellyfish, GameObject* a_whirlpool, bool a_isInside,
                              float a_dt)
{
    return a_jellyfish->TrackWhirlpool(a_whirlpool, a_isInside, a_dt);
}
inline bool JJ_TrackWhirlpool(IThink_JJ_Player* a_player, GameObject* a_whirlpool, bool a_isInside,
                              float a_dt)
{
    return a_player->TrackWhirlpool(a_whirlpool, a_isInside, a_dt);
}

inline bool JJ_IsOccupant(OccupantTracker* a_tracker, GameObject* a_object)
{
    return a_tracker->GetOccupant() == a_object;
}

// 0x801932F8, 0x80193470
template <class T>
void IThink_JJ_Whirlpool::UpdateCatch(GameObject* a_object, float a_distanceSq, float a_dt)
{
    float radius = GetRadiusFor(a_object);
    float hysteresis = m_thresholdHysteresis;
    GameObject* self = IComponent::m_owner;
    OccupantTracker* tracker = JJ_GetWhirlpoolTracker(JJ_GetThinkPart<T>(a_object));
    float outerRadius = radius + hysteresis;
    if (a_distanceSq >= outerRadius * outerRadius || (m_age > m_whirlpoolLifetime && !m_hasJustExpired)) {
        JJ_TrackWhirlpool(JJ_GetThinkPart<T>(a_object), self, false, a_dt);
        return;
    }
    if (a_distanceSq <= radius * radius || JJ_IsOccupant(tracker, IComponent::m_owner)) {
        if (JJ_TrackWhirlpool(JJ_GetThinkPart<T>(a_object), self, true, a_dt)) {
            PullIn(a_object, tracker, a_dt);
        }
    }
}

#endif
