// The file name is made up (the original's isn't known).
// The widgets' colour change effect. The names are made up.
#include "game/ui/widgets/WidgetColorEffect.h"
#include "engine/math/FrustumSetup.h"

// Sets a_color to the colour a_fraction of the way from a_from to a_to (the widgets' colour type and
// the engine's stand for the same type)
static inline void Blend(WidgetColor& a_color, const WidgetColor& a_from, const WidgetColor& a_to,
                         float a_fraction)
{
    BlendColor(reinterpret_cast<PackedColor*>(&a_color), reinterpret_cast<const PackedColor*>(&a_from),
               reinterpret_cast<const PackedColor*>(&a_to), a_fraction);
}

// 0x8026E97C
void WidgetColorEffect::Start(const WidgetColor* a_color, float a_time)
{
    m_from = m_widget->GetColor();
    m_to = *a_color;
    m_time = 0.0f;
    m_rate = 1.0f / a_time;
}

// 0x8026E9B4
// Steps the change on, stopping itself at the end
void WidgetColorEffect::Update(float a_dt)
{
    m_time += a_dt;
    float fraction = m_time * m_rate;
    if (fraction < 1.0f) {
        WidgetColor color;
        Blend(color, m_from, m_to, fraction);
        m_widget->Recolor(color);
    } else {
        m_widget->Recolor(m_to);
        StopWidgetEffect(this);
    }
}

// 0x8026EA38

WidgetColorEffect::~WidgetColorEffect()
{
}

// 0x8026EA94
int WidgetColorEffect::GetKind()
{
    return EFFECT_KIND_COLOR;
}

// 0x8026EA9C
int WidgetColorEffect::GetType()
{
    return EFFECT_COLOR;
}
