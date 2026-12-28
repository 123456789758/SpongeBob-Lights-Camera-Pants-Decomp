// The file name is made up (the original's isn't known).
// The widgets' movement effect. The names are made up.
#include "game/ui/widgets/WidgetMoveEffect.h"

// 0x8026EAA4
void WidgetMoveEffect::Start(float a_x, float a_y, float a_time, int a_ease)
{
    const Widget* widget = m_widget;
    m_from.x = widget->m_x;
    m_from.y = widget->m_y;
    m_to.x = a_x;
    m_to.y = a_y;
    m_progress = 0.0f;
    m_rate = 1.0f / a_time;
    m_ease = a_ease;
}

// 0x8026EADC
// Steps the move on, stopping itself at the end
void WidgetMoveEffect::Update(float a_dt)
{
    m_progress += a_dt * m_rate;
    if (m_progress < 1.0f) {
        float fraction;
        Ease(fraction, m_ease, m_progress);
        m_widget->MoveTo(m_from.x + fraction * (m_to.x - m_from.x),
                         m_from.y + fraction * (m_to.y - m_from.y));
    } else {
        m_widget->MoveTo(m_to);
        StopWidgetEffect(this);
    }
}

// 0x8026EBEC
WidgetMoveEffect::~WidgetMoveEffect()
{
}

// 0x8026EC48
int WidgetMoveEffect::GetKind()
{
    return EFFECT_KIND_POSITION;
}

// 0x8026EC50
int WidgetMoveEffect::GetType()
{
    return EFFECT_MOVE;
}
