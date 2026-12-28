// The file name is made up (the original's isn't known).
// The texture widget's texture coordinate effect: moves the coordinates to new ones over time,
// with an easing per axis. The names are made up, and unknown things keep their address names.
#include "game/ui/widgets/WidgetUVEffect.h"
#include "game/ui/widgets/StopWidgetEffect.h"
#include <math.h>
#include <new>

// 0x802B7504
void WidgetUVEffect::Start(float a_u0, float a_v0, float a_u1, float a_v1, float a_time, int a_ease)
{
    m_fromUV[0].x = m_uv[0].x;
    m_fromUV[0].y = m_uv[0].y;
    m_fromUV[1].x = m_uv[1].x;
    m_fromUV[1].y = m_uv[1].y;
    m_toUV[0].x = a_u0;
    m_toUV[0].y = a_v0;
    m_toUV[1].x = a_u1;
    m_toUV[1].y = a_v1;
    m_progressU = m_progressV = 0.0f;
    m_rateU = m_rateV = 1.0f / a_time;
    m_easeU = m_easeV = a_ease;
}

// 0x802B755C
void WidgetUVEffect::StartU(float a_u0, float a_u1, float a_time, int a_ease)
{
    if (a_time > 0.000001f) {
        m_fromUV[0].x = m_uv[0].x;
        m_fromUV[1].x = m_uv[1].x;
        m_toUV[0].x = a_u0;
        m_toUV[1].x = a_u1;
        m_progressU = 0.0f;
        m_rateU = 1.0f / a_time;
        m_easeU = a_ease;
    } else {
        m_uv[0].x = a_u0;
        m_uv[1].x = a_u1;
        m_progressU = 1.0f;
        m_rateU = 0.0f;
        TextureWidget* widget = static_cast<TextureWidget*>(m_widget);
        widget->m_uv[0].x = m_uv[0].x;
        widget->m_uv[0].y = m_uv[0].y;
        widget->m_uv[1].x = m_uv[1].x;
        widget->m_uv[1].y = m_uv[1].y;
        if (m_progressV >= 1.0f) {
            StopWidgetEffect(this);
        }
    }
}

// 0x802B7608
void WidgetUVEffect::Update(float a_dt)
{
    if (!m_widget->IsSprite()) {
        StopWidgetEffect(this);
        return;
    }
    bool done = true;
    if (m_progressU < 1.0f) {
        m_progressU += a_dt * m_rateU;
        if (m_progressU < 1.0f) {
            done = false;
            float fraction;
            Ease(fraction, m_easeU, m_progressU);
            m_uv[0].x = fraction * (m_toUV[0].x - m_fromUV[0].x) + m_fromUV[0].x;
            m_uv[1].x = fraction * (m_toUV[1].x - m_fromUV[1].x) + m_fromUV[1].x;
        } else {
            m_uv[0].x = m_toUV[0].x;
            m_uv[1].x = m_toUV[1].x;
        }
    }
    if (m_progressV < 1.0f) {
        m_progressV += a_dt * m_rateV;
        if (m_progressV < 1.0f) {
            done = false;
            float fraction;
            Ease(fraction, m_easeV, m_progressV);
            m_uv[0].y = fraction * (m_toUV[0].y - m_fromUV[0].y) + m_fromUV[0].y;
            m_uv[1].y = fraction * (m_toUV[1].y - m_fromUV[1].y) + m_fromUV[1].y;
        } else {
            m_uv[0].y = m_toUV[0].y;
            m_uv[1].y = m_toUV[1].y;
        }
    }
    TextureWidget* widget = static_cast<TextureWidget*>(m_widget);
    widget->m_uv[0].x = m_uv[0].x;
    widget->m_uv[0].y = m_uv[0].y;
    widget->m_uv[1].x = m_uv[1].x;
    widget->m_uv[1].y = m_uv[1].y;
    if (done) {
        StopWidgetEffect(this);
    }
}

// 0x802B7874
WidgetUVEffect::~WidgetUVEffect()
{
}

// 0x802B78D0
int WidgetUVEffect::GetKind()
{
    return EFFECT_KIND_TEXTURE_UV;
}

// 0x802B78D8
int WidgetUVEffect::GetType()
{
    return EFFECT_TEXTURE_UV;
}

// 0x802B78E0
bool WidgetUVEffect::CanRestart()
{
    return true;
}
