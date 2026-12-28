#ifndef GAME_WIDGETSCALEEFFECT_H
#define GAME_WIDGETSCALEEFFECT_H

// The file name is made up (the original's isn't known).
// The widgets' scaling, throbbing and wobbling (WidgetScaleEffect.cpp). The names are
// made up, and unknown things keep their address names.

#include "game/ui/widgets/StopWidgetEffect.h"

// Scales a widget's width and height over time, each on its own
class WidgetScaleEffect : public WidgetEffect {
public:
    WidgetScaleEffect(Widget* a_widget) : WidgetEffect(a_widget)
    {
        const Widget* widget = m_widget;
        m_scale.x = widget->m_scaleX;
        m_scale.y = widget->m_scaleY;
        m_progressX = m_progressY = 1.0f;
        m_rateX = m_rateY = 0.0f;
    }
    // 0x8026FD10
    virtual int GetKind() {
        return EFFECT_KIND_SCALE;
    }
    // 0x8026FD18
    virtual int GetType() {
        return EFFECT_SCALE;
    }
    // 0x8026FD20
    virtual bool CanRestart() {
        return true;
    }
    virtual void Update(float a_dt);

    // Both, then each on its own
    void Start(float a_x, float a_y, float a_time, int a_ease);
    void StartX(float a_x, float a_time, int a_ease);
    void StartY(float a_y, float a_time, int a_ease);

    /* 0x10 */ Vector2 m_scale;  // the scale now
    /* 0x18 */ float m_fromX;
    /* 0x1C */ float m_fromY;
    /* 0x20 */ float m_toX;
    /* 0x24 */ float m_toY;
    /* 0x28 */ float m_progressX;  // 0 to 1
    /* 0x2C */ float m_progressY;
    /* 0x30 */ float m_rateX;  // one over the time each takes
    /* 0x34 */ float m_rateY;
    /* 0x38 */ int m_easeX;  // WidgetEase
    /* 0x3C */ int m_easeY;
};

// Throbs a widget's scale between two sizes, the width and height together
class WidgetThrobEffect : public WidgetEffect {
public:
    WidgetThrobEffect(Widget* a_widget) : WidgetEffect(a_widget)
    {
        const Widget* widget = m_widget;
        m_scale.x = widget->m_scaleX;
        m_scale.y = widget->m_scaleY;
        m_phase = 0.0f;
        m_toMin = m_toMax = 1.0f;
        m_toFrequency = 0.0f;
        m_progress = 1.0f;
        m_rate = 0.0f;
    }
    // 0x8026FC2C
    virtual int GetKind() {
        return EFFECT_KIND_SCALE;
    }
    // 0x8026FC34
    virtual int GetType() {
        return EFFECT_THROB;
    }
    // 0x8026FC3C
    virtual bool CanRestart() {
        return true;
    }
    virtual void Update(float a_dt);
    // 0x8026FC44
    // Puts the widget's scale back
    virtual ~WidgetThrobEffect() {
        m_widget->ScaleTo(m_scale);
    }

    // Changes to a throb between the scales a_min and a_max over a_time; a_period is the time from
    // one to the other
    void SetThrob(float a_min, float a_max, float a_period, float a_time);
    void Stop(float a_time);

    // Makes the values it has reached the ones it changes from
    void Settle()
    {
        if (m_progress < 1.0f) {
            float fraction = m_progress;
            m_fromMin = m_fromMin + fraction * (m_toMin - m_fromMin);
            m_fromMax = m_fromMax + fraction * (m_toMax - m_fromMax);
            m_fromFrequency = m_fromFrequency + m_progress * (m_toFrequency - m_fromFrequency);
        } else {
            m_fromMin = m_toMin;
            m_fromMax = m_toMax;
            m_fromFrequency = m_toFrequency;
        }
    }
    // Whether it's going to no throb at all (a scale of 1)
    bool IsAtRest() const
    {
        if (fabsf(1.0f - m_toMin) > 0.00001f) {
            return false;
        }
        if (fabsf(1.0f - m_toMax) > 0.00001f) {
            return false;
        }
        return true;
    }

    /* 0x10 */ Vector2 m_scale;  // the widget's scale without the effect
    /* 0x18 */ float m_phase;
    /* 0x1C */ float m_fromMin;
    /* 0x20 */ float m_fromMax;
    /* 0x24 */ float m_toMin;
    /* 0x28 */ float m_toMax;
    /* 0x2C */ float m_fromFrequency;
    /* 0x30 */ float m_toFrequency;
    /* 0x34 */ float m_progress;  // of the change from the "from" values to the "to" ones (0 to 1)
    /* 0x38 */ float m_rate;      // one over the time the change takes
};

// Like the throb, but the height shrinks as the width grows
class WidgetWobbleEffect : public WidgetEffect {
public:
    WidgetWobbleEffect(Widget* a_widget) : WidgetEffect(a_widget)
    {
        const Widget* widget = m_widget;
        m_scale.x = widget->m_scaleX;
        m_scale.y = widget->m_scaleY;
        m_phase = 0.0f;
        m_toMin = m_toMax = 1.0f;
        m_toFrequency = 0.0f;
        m_progress = 1.0f;
        m_rate = 0.0f;
    }
    // 0x8026FBA4
    virtual int GetKind() {
        return EFFECT_KIND_SCALE;
    }
    // 0x8026FBAC
    virtual int GetType() {
        return EFFECT_WOBBLE;
    }
    // 0x8026FBB4
    virtual bool CanRestart() {
        return true;
    }
    virtual void Update(float a_dt);
    // 0x8026FBBC
    // Puts the widget's scale back
    virtual ~WidgetWobbleEffect() {
        m_widget->ScaleTo(m_scale);
    }

    // As WidgetThrobEffect::SetThrob
    void SetWobble(float a_min, float a_max, float a_period, float a_time);
    void Stop(float a_time);

    // Makes the values it has reached the ones it changes from
    void Settle()
    {
        if (m_progress < 1.0f) {
            float fraction = m_progress;
            m_fromMin = m_fromMin + fraction * (m_toMin - m_fromMin);
            m_fromMax = m_fromMax + fraction * (m_toMax - m_fromMax);
            m_fromFrequency = m_fromFrequency + m_progress * (m_toFrequency - m_fromFrequency);
        } else {
            m_fromMin = m_toMin;
            m_fromMax = m_toMax;
            m_fromFrequency = m_toFrequency;
        }
    }
    // Whether it's going to no throb at all (a scale of 1)
    bool IsAtRest() const
    {
        if (fabsf(1.0f - m_toMin) > 0.00001f) {
            return false;
        }
        if (fabsf(1.0f - m_toMax) > 0.00001f) {
            return false;
        }
        return true;
    }

    /* 0x10 */ Vector2 m_scale;  // the widget's scale without the effect
    /* 0x18 */ float m_phase;
    /* 0x1C */ float m_fromMin;
    /* 0x20 */ float m_fromMax;
    /* 0x24 */ float m_toMin;
    /* 0x28 */ float m_toMax;
    /* 0x2C */ float m_fromFrequency;
    /* 0x30 */ float m_toFrequency;
    /* 0x34 */ float m_progress;  // of the change from the "from" values to the "to" ones (0 to 1)
    /* 0x38 */ float m_rate;      // one over the time the change takes
};

#endif
