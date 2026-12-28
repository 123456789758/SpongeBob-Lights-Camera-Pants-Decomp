#ifndef GAME_IP_PANTSAIR_H
#define GAME_IP_PANTSAIR_H

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"

// Inflatable Pants: The air in a player's pants (IP_PantsAir.cpp): pumped in, leaking out, and let
// out through the release valve.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

struct IP_PantsAirParams {
    /* 0x00 */ float m_pumpRate;            // how fast pumped air goes in
    /* 0x04 */ float m_leakRate;            // how fast it loses air by itself
    /* 0x08 */ float m_releaseRate;         // how fast it goes down while air is let out,
    /* 0x0C */ float m_releaseRatePerOutflow;  // and how much faster the harder it comes out
    /* 0x10 */ float m_emptyOutflow;        // how hard air comes out when empty,
    /* 0x14 */ float m_fillOutflow;         // and how much harder when full
    /* 0x18 */ float m_maxAmount;           // the most it holds
    /* 0x1C */ float m_overInflatedAmount;  // from this much the pants are over inflated
    /* 0x20 */ float m_maxShownLead;        // how far the shown amount can get ahead
    /* 0x24 */ float m_showSpeed;           // how fast the shown amount follows
    /* 0x28 */ float m_shownShare;          // the share of pumped air that shows at once
    /* 0x2C */ float unk2C;                 // loaded from the level, never read
    /* 0x30 */ float m_turnSpeed;           // of m_angle, in degrees a second
};

class IP_PantsAir {
public:
    IP_PantsAir();
    virtual ~IP_PantsAir();
    void Empty();
    void Update(float a_dt);
    float GetOverInflatedAmount() const;
    // How hard air comes out when it's this full
    float CalcOutflow(float a_fill) const;
    // What the leak rate is multiplied by (more when fuller)
    float GetLeakFactor() const;
    float GetMaxAmount() const;
    float GetMaxShownLead() const;
    void Pump(float a_amount);
    float GetAmount() const { return m_amount; }
    float GetShowSpeed() const;
    // The part of a_amount that shows at once
    float GetShownShare(float a_amount) const;
    // The amount and the shown amount over the most it holds
    float GetFill() const;
    float GetShownFill() const;
    float GetTurnSpeed() const;
    // Fills it to a_proportion of the over inflated amount
    void SetInflationAsProportion(float a_proportion);
    float GetOutflow() const;
    // 0 closed to 1 open
    void SetReleaseValve(float a_open);

    /* 0x04 */ float m_pumped;       // pumped but not in yet
    /* 0x08 */ float m_amount;
    /* 0x0C */ float m_shownAmount;  // what the pants look to hold
    /* 0x10 */ float m_releaseValve;
    /* 0x14 */ float m_outflow;      // how hard air is coming out
    /* 0x18 */ float m_angle;        // in radians; nothing reads it
    /* 0x1C */ bool m_isOverInflated;
    /* 0x20 */ GameObjectHandle m_player;  // nothing reads it
    /* 0x24 */ IP_PantsAirParams m_params;
};

#endif
