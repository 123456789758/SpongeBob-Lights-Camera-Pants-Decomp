// The file name is made up (the original's isn't known).
// The widgets' fade: an effect that takes a widget to an alpha over time. The names are made up.
#include "game/ui/widgets/WidgetFadeEffect.h"

// 0x8026E87C
void WidgetFadeEffect::Start(float a_alpha, float a_time)
{
    m_from = m_widget->m_alpha;
    m_to = a_alpha;
    m_time = 0.0f;
    m_rate = 1.0f / a_time;
}

// 0x8026E8A4
// Steps the fade on, stopping itself at the end
void WidgetFadeEffect::Update(float a_dt)
{
    m_time += a_dt;
    float fraction = m_time * m_rate;
    if (fraction < 1.0f) {
        m_widget->m_alpha = m_from + fraction * (m_to - m_from);
    } else {
        m_widget->m_alpha = m_to;
        StopWidgetEffect(this);
    }
}

// 0x8026E910
WidgetFadeEffect::~WidgetFadeEffect()
{
}

// 0x8026E96C
int WidgetFadeEffect::GetKind()
{
    return EFFECT_KIND_ALPHA;
}

// 0x8026E974
int WidgetFadeEffect::GetType()
{
    return EFFECT_FADE;
}
