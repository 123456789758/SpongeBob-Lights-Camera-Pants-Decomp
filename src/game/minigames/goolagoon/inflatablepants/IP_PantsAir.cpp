// Inflatable Pants: The air in a player's pants: pumped air goes in over time, the shown amount
// follows it, it leaks, and the release valve lets it out (less hard as it empties).
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/goolagoon/inflatablepants/IP_PantsAir.h"
#include "game/minigames/bonus/tetheredandweathered/TWGroundPlayer.h"
#include <string.h>

static inline float ClampMax(float a_value, const float& a_max) {
    if (a_max < a_value) {
        a_value = a_max;
    }
    return a_value;
}

// The angle turned by a_delta and brought back into -pi to pi
static inline float AddAngle(float a_angle, float a_delta) {
    a_angle += a_delta;
    while (a_angle > 3.14159265f) {
        a_angle -= 6.2831853f;
    }
    while (a_angle < -3.14159265f) {
        a_angle += 6.2831853f;
    }
    return a_angle;
}

// 0x801B9994
IP_PantsAir::IP_PantsAir() {
    memset(&m_params, 0, sizeof(m_params));
    Empty();
    m_player.m_value = 0;
}

// 0x801B99F4
IP_PantsAir::~IP_PantsAir() {
}

// 0x801B9A3C
void IP_PantsAir::Empty() {
    m_amount = 0.0f;
    m_shownAmount = 0.0f;
    m_releaseValve = 0.0f;
    m_outflow = 0.0f;
    m_angle = 0.0f;
    m_pumped = 0.0f;
    m_isOverInflated = false;
}

// 0x801B9A64
void IP_PantsAir::Update(float a_dt) {
    if (m_amount < GetOverInflatedAmount()) {
        m_isOverInflated = false;
    }
    if (m_pumped > 0.0f) {
        float step = a_dt * m_params.m_pumpRate;
        MoveTowards(&m_amount, m_amount + m_pumped, step);
        MoveTowards(&m_pumped, 0.0f, step);
        m_shownAmount += GetShownShare(step);
        m_shownAmount = ClampMax(m_shownAmount, m_amount + GetMaxShownLead());
        if (m_amount >= GetOverInflatedAmount()) {
            m_amount = Lesser(m_amount, 0.5f + GetOverInflatedAmount());
            m_isOverInflated = true;
        }
        if (m_shownAmount > GetMaxAmount()) {
            m_shownAmount = GetMaxAmount();
            m_pumped = 0.0f;
        }
    } else {
        if (m_shownAmount != m_amount) {
            MoveTowards(&m_shownAmount, m_amount, a_dt * GetShowSpeed());
        }
    }
    if (m_releaseValve > 0.0f && m_amount > 0.0f) {
        m_outflow = m_releaseValve * CalcOutflow(m_amount / GetMaxAmount());
        float step = a_dt * (m_outflow * m_params.m_releaseRatePerOutflow + m_params.m_releaseRate);
        MoveTowards(&m_amount, 0.0f, step);
        MoveTowards(&m_shownAmount, 0.0f, step);
    } else {
        m_outflow = 0.0f;
    }
    m_angle = AddAngle(m_angle, a_dt * (0.017453292f * GetTurnSpeed()));
    float leak = m_params.m_leakRate * (a_dt * GetLeakFactor());
    MoveTowards(&m_amount, 0.0f, leak);
    MoveTowards(&m_shownAmount, 0.0f, leak);
}

// 0x801B9CE0
float IP_PantsAir::GetOverInflatedAmount() const {
    return m_params.m_overInflatedAmount;
}

// 0x801B9CE8
float IP_PantsAir::CalcOutflow(float a_fill) const {
    return a_fill * m_params.m_fillOutflow + m_params.m_emptyOutflow;
}

// 0x801B9CF8
float IP_PantsAir::GetLeakFactor() const {
    float factor = 4.0f + m_amount / GetMaxAmount();
    return factor;
}

// 0x801B9D34
float IP_PantsAir::GetMaxAmount() const {
    return m_params.m_maxAmount;
}

// 0x801B9D3C
float IP_PantsAir::GetMaxShownLead() const {
    return m_params.m_maxShownLead;
}

// The accessors below are defined after their callers, so that they aren't inlined into them.

// 0x801B9D44
void IP_PantsAir::Pump(float a_amount) {
    m_pumped += a_amount;
}

// 0x801B9D54
float IP_PantsAir::GetShowSpeed() const {
    return m_params.m_showSpeed;
}

// 0x801B9D5C
float IP_PantsAir::GetShownShare(float a_amount) const {
    return a_amount * m_params.m_shownShare;
}

// 0x801B9D68
float IP_PantsAir::GetFill() const {
    return Clamp(m_amount / m_params.m_maxAmount, 0.0f, 1.0f);
}

// 0x801B9D94
float IP_PantsAir::GetShownFill() const {
    return m_shownAmount / m_params.m_maxAmount;
}

// 0x801B9DA4
float IP_PantsAir::GetTurnSpeed() const {
    return m_params.m_turnSpeed;
}

// 0x801B9DAC
void IP_PantsAir::SetInflationAsProportion(float a_proportion) {
    m_amount = a_proportion * m_params.m_overInflatedAmount;
    m_shownAmount = m_amount;
}

// 0x801B9DC4
float IP_PantsAir::GetOutflow() const {
    return m_outflow;
}

// 0x801B9DCC
void IP_PantsAir::SetReleaseValve(float a_open) {
    m_releaseValve = a_open;
}
