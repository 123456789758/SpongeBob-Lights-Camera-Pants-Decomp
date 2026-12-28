// The file name is made up (the original's isn't known).
// The blinking widget effect: starts it, switches the widget on and off, and ends it. The names are
// made up; unknown ones keep their addresses.
#include "game/movies/WidgetFlashEffect.h"
#include <new>

// 0x802B5EFC
void WidgetFlashEffect::Start(float a_period)
{
    m_time = 0.0f;
    m_period = a_period;
    m_isShown = true;
}

// 0x802B5F14
void WidgetFlashEffect::Update(float a_dt)
{
    m_time += a_dt;
    if (m_time >= m_period) {
        m_time = 0.0f;
        m_isShown = !m_isShown;
        m_widget->SetVisible(m_isShown);
    }
}

// 0x802B5F84
void WidgetFlashEffect::Stop(bool a_isShown)
{
    m_widget->SetVisible(a_isShown);
    StopWidgetEffect(this);
}

// 0x802B5FC8
WidgetFlashEffect::~WidgetFlashEffect()
{
}

// 0x802B6024
int WidgetFlashEffect::GetKind()
{
    return EFFECT_KIND_VISIBILITY;
}

// 0x802B602C
int WidgetFlashEffect::GetType()
{
    return EFFECT_FLASH;
}

// 0x802B6034
bool WidgetFlashEffect::CanRestart()
{
    return true;
}
