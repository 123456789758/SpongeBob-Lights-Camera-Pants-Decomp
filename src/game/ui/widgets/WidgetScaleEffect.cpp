// The file name is made up (the original's isn't known).
// The widgets' scaling, throbbing and wobbling effects. The names are made up, and unknown
// things keep their address names.
#include "game/ui/widgets/WidgetScaleEffect.h"

// 0x8026F2A0
void WidgetScaleEffect::Start(float a_x, float a_y, float a_time, int a_ease)
{
    m_fromX = m_scale.x;
    m_fromY = m_scale.y;
    m_toX = a_x;
    m_toY = a_y;
    m_progressX = m_progressY = 0.0f;
    m_rateX = m_rateY = 1.0f / a_time;
    m_easeY = m_easeX = a_ease;
}

// 0x8026F2E0
// At once if a_time is 0
void WidgetScaleEffect::StartX(float a_x, float a_time, int a_ease)
{
    if (a_time > 0.000001f) {
        m_fromX = m_scale.x;
        m_toX = a_x;
        m_progressX = 0.0f;
        m_rateX = 1.0f / a_time;
        m_easeX = a_ease;
    } else {
        m_scale.x = a_x;
        m_progressX = 1.0f;
        m_rateX = 0.0f;
        m_widget->ScaleTo(m_scale);
        if (m_progressY >= 1.0f) {
            StopWidgetEffect(this);
        }
    }
}

// 0x8026F36C
// At once if a_time is 0
void WidgetScaleEffect::StartY(float a_y, float a_time, int a_ease)
{
    if (a_time > 0.000001f) {
        m_fromY = m_scale.y;
        m_toY = a_y;
        m_progressY = 0.0f;
        m_rateY = 1.0f / a_time;
        m_easeY = a_ease;
    } else {
        m_scale.y = a_y;
        m_progressY = 1.0f;
        m_rateY = 0.0f;
        m_widget->ScaleTo(m_scale);
        if (m_progressX >= 1.0f) {
            StopWidgetEffect(this);
        }
    }
}

// 0x8026F3F8
// Steps the scaling on, stopping itself once both are done
void WidgetScaleEffect::Update(float a_dt)
{
    bool done = true;
    if (m_progressX < 1.0f) {
        m_progressX += a_dt * m_rateX;
        if (m_progressX < 1.0f) {
            done = false;
            float fraction;
            Ease(fraction, m_easeX, m_progressX);
            m_scale.x = m_fromX + fraction * (m_toX - m_fromX);
        } else {
            m_scale.x = m_toX;
        }
    }
    if (m_progressY < 1.0f) {
        m_progressY += a_dt * m_rateY;
        if (m_progressY < 1.0f) {
            done = false;
            float fraction;
            Ease(fraction, m_easeY, m_progressY);
            m_scale.y = m_fromY + fraction * (m_toY - m_fromY);
        } else {
            m_scale.y = m_toY;
        }
    }
    m_widget->ScaleTo(m_scale);
    if (done) {
        StopWidgetEffect(this);
    }
}

// 0x8026F5F4
void WidgetThrobEffect::SetThrob(float a_min, float a_max, float a_period, float a_time)
{
    if (a_time > 0.000001f) {
        Settle();
        m_progress = 0.0f;
        m_rate = 1.0f / a_time;
    } else {
        m_progress = 1.0f;
        m_rate = 0.0f;
    }
    m_toMin = a_min;
    m_toMax = a_max;
    m_toFrequency = 1.0f / a_period;
}

// 0x8026F6AC
// Dies down over a_time; at once if it's 0
void WidgetThrobEffect::Stop(float a_time)
{
    if (a_time > 0.000001f) {
        Settle();
        m_toMax = 1.0f;
        m_toMin = 1.0f;
        m_toFrequency = m_fromFrequency;
        m_progress = 0.0f;
        m_rate = 1.0f / a_time;
    } else {
        StopWidgetEffect(this);
    }
}

// 0x8026F76C
void WidgetThrobEffect::Update(float a_dt)
{
    float min = m_toMin;
    float max = m_toMax;
    float frequency = m_toFrequency;
    if (m_progress < 1.0f) {
        m_progress += a_dt * m_rate;
        if (m_progress < 1.0f) {
            min = m_fromMin + m_progress * (m_toMin - m_fromMin);
            max = m_fromMax + m_progress * (m_toMax - m_fromMax);
            frequency = Lerp(m_fromFrequency, m_toFrequency, m_progress);
        } else if (IsAtRest()) {
            StopWidgetEffect(this);
            return;
        }
    }
    m_phase += a_dt * frequency;
    float wave;
    Ease(wave, EASE_SMOOTH, m_phase);
    float scale = min + wave * (max - min);
    m_widget->ScaleTo(m_scale.x * scale, m_scale.y * scale);
}

// 0x8026F8C8
void WidgetWobbleEffect::SetWobble(float a_min, float a_max, float a_period, float a_time)
{
    if (a_time > 0.000001f) {
        Settle();
        m_progress = 0.0f;
        m_rate = 1.0f / a_time;
    } else {
        m_progress = 1.0f;
        m_rate = 0.0f;
    }
    m_toMin = a_min;
    m_toMax = a_max;
    m_toFrequency = 1.0f / a_period;
}

// 0x8026F980
// Dies down over a_time; at once if it's 0
void WidgetWobbleEffect::Stop(float a_time)
{
    if (a_time > 0.000001f) {
        Settle();
        m_toMax = 1.0f;
        m_toMin = 1.0f;
        m_toFrequency = m_fromFrequency;
        m_progress = 0.0f;
        m_rate = 1.0f / a_time;
    } else {
        StopWidgetEffect(this);
    }
}

// 0x8026FA40
void WidgetWobbleEffect::Update(float a_dt)
{
    float min = m_toMin;
    float max = m_toMax;
    float frequency = m_toFrequency;
    if (m_progress < 1.0f) {
        m_progress += a_dt * m_rate;
        if (m_progress < 1.0f) {
            min = m_fromMin + m_progress * (m_toMin - m_fromMin);
            max = m_fromMax + m_progress * (m_toMax - m_fromMax);
            frequency = Lerp(m_fromFrequency, m_toFrequency, m_progress);
        } else if (IsAtRest()) {
            StopWidgetEffect(this);
            return;
        }
    }
    m_phase += a_dt * frequency;
    float wave;
    Ease(wave, EASE_SMOOTH, m_phase);
    Vector2 scale = m_scale;
    scale.x *= Lerp(min, max, wave);
    scale.y *= Lerp(max, min, wave);
    m_widget->ScaleTo(scale);
}
