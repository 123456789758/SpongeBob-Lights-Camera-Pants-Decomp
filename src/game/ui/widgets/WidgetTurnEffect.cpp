// The file name is made up (the original's isn't known).
// The widgets' turning, spinning and rocking effects. The names are made up, and unknown
// things keep their address names.
#include "game/ui/widgets/WidgetTurnEffect.h"

// 0x8026EC58
void WidgetTurnEffect::Start(float a_angle, float a_time, int a_ease)
{
    m_from = m_widget->m_rotation;
    m_to = a_angle;
    m_progress = 0.0f;
    m_rate = 1.0f / a_time;
    m_ease = a_ease;
}

// 0x8026EC84
void WidgetTurnEffect::Update(float a_dt)
{
    m_progress += a_dt * m_rate;
    if (m_progress < 1.0f) {
        float fraction;
        Ease(fraction, m_ease, m_progress);
        m_widget->m_rotation = Lerp(m_from, m_to, fraction);
    } else {
        m_widget->m_rotation = m_to;
        StopWidgetEffect(this);
    }
}

// 0x8026ED78
void WidgetSpinEffect::SetSpeed(float a_speed, float a_time)
{
    if (a_time > 0.000001f) {
        m_fromSpeed = GetSpeed();
        m_toSpeed = a_speed;
        m_progress = 0.0f;
        m_rate = 1.0f / a_time;
    } else {
        m_toSpeed = a_speed;
        m_progress = 1.0f;
        m_rate = 0.0f;
    }
}

// 0x8026EDE4
// Slows to a stop over a_time; at once if it's 0
void WidgetSpinEffect::Stop(float a_time)
{
    if (a_time > 0.000001f) {
        m_fromSpeed = GetSpeed();
        m_toSpeed = 0.0f;
        m_progress = 0.0f;
        m_rate = 1.0f / a_time;
    } else {
        StopWidgetEffect(this);
    }
}

// 0x8026EE58
void WidgetSpinEffect::Update(float a_dt)
{
    m_progress += a_dt * m_rate;
    if (m_progress < 1.0f) {
        m_angle += a_dt * GetSpeed();
    } else if (fabsf(m_toSpeed) > 0.000001f) {
        m_angle += a_dt * m_toSpeed;
    } else {
        StopWidgetEffect(this);
        return;
    }
    if (m_angle < 0.0f) {
        m_angle += 6.2831855f;
    }
    if (m_angle > 6.2831855f) {
        m_angle -= 6.2831855f;
    }
    m_widget->m_rotation = m_angle;
}

// 0x8026EF30
void WidgetRockEffect::SetRock(float a_angle, float a_period, float a_time)
{
    if (a_time > 0.000001f) {
        Settle();
        m_progress = 0.0f;
        m_rate = 1.0f / a_time;
    } else {
        m_progress = 1.0f;
        m_rate = 0.0f;
    }
    m_toSize = a_angle;
    m_toFrequency = 1.0f / a_period;
}

// 0x8026EFC8
// Dies down over a_time; at once if it's 0
void WidgetRockEffect::Stop(float a_time)
{
    if (a_time > 0.000001f) {
        Settle();
        m_toSize = 0.0f;
        m_toFrequency = 0.0f;
        m_progress = 0.0f;
        m_rate = 1.0f / a_time;
    } else {
        StopWidgetEffect(this);
    }
}

// 0x8026F064
void WidgetRockEffect::Update(float a_dt)
{
    float size = m_toSize;
    float frequency = m_toFrequency;
    if (m_progress < 1.0f) {
        m_progress += a_dt * m_rate;
        if (m_progress < 1.0f) {
            size = Lerp(m_fromSize, m_toSize, m_progress);
            frequency = Lerp(m_fromFrequency, m_toFrequency, m_progress);
        } else if (fabsf(m_toSize) < 0.000001f) {
            StopWidgetEffect(this);
            return;
        }
    }
    m_phase += 6.2831855f * (a_dt * frequency);
    m_widget->m_rotation = m_angle + size * sinf(m_phase);
}
