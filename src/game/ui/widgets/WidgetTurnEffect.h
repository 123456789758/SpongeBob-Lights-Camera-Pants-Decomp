#ifndef GAME_WIDGETTURNEFFECT_H
#define GAME_WIDGETTURNEFFECT_H

// The file name is made up (the original's isn't known).
// The widgets' turning, spinning and rocking (WidgetTurnEffect.cpp). The names are
// made up, and unknown things keep their address names.

#include "game/ui/widgets/StopWidgetEffect.h"

// Turns a widget to an angle over time
class WidgetTurnEffect : public WidgetEffect {
public:
    WidgetTurnEffect(Widget* a_widget) : WidgetEffect(a_widget) {}
    // 0x8026F234
    virtual int GetKind() {
        return EFFECT_KIND_ROTATION;
    }
    // 0x8026F23C
    virtual int GetType() {
        return EFFECT_TURN;
    }
    virtual void Update(float a_dt);

    void Start(float a_angle, float a_time, int a_ease);

    /* 0x10 */ float m_from;
    /* 0x14 */ float m_to;
    /* 0x18 */ float m_progress;  // 0 to 1
    /* 0x1C */ float m_rate;      // one over the time it takes
    /* 0x20 */ int m_ease;        // WidgetEase
};

// Spins a widget, speeding up or slowing down over time
class WidgetSpinEffect : public WidgetEffect {
public:
    WidgetSpinEffect(Widget* a_widget) : WidgetEffect(a_widget)
    {
        m_angle = m_widget->m_rotation;
        m_toSpeed = 0.0f;
        m_progress = 1.0f;
    }
    // 0x8026F1C0
    virtual int GetKind() {
        return EFFECT_KIND_ROTATION;
    }
    // 0x8026F1C8
    virtual int GetType() {
        return EFFECT_SPIN;
    }
    // 0x8026F1D0
    virtual bool CanRestart() {
        return true;
    }
    virtual void Update(float a_dt);

    // In radians per second, changing over a_time
    void SetSpeed(float a_speed, float a_time);
    void Stop(float a_time);

    // The speed it's turning at
    float GetSpeed() const { return m_progress < 1.0f ? Lerp(m_fromSpeed, m_toSpeed, m_progress) : m_toSpeed; }

    /* 0x10 */ float m_angle;
    /* 0x14 */ float m_fromSpeed;
    /* 0x18 */ float m_toSpeed;
    /* 0x1C */ float m_progress;  // of the change of speed (0 to 1)
    /* 0x20 */ float m_rate;      // one over the time the change takes
};

// Rocks a widget to each side of its angle
class WidgetRockEffect : public WidgetEffect {
public:
    WidgetRockEffect(Widget* a_widget) : WidgetEffect(a_widget)
    {
        m_angle = m_widget->m_rotation;
        m_toSize = 0.0f;
        m_toFrequency = 0.0f;
        m_progress = 1.0f;
        m_phase = 0.0f;
    }
    // 0x8026F140
    virtual int GetKind() {
        return EFFECT_KIND_ROTATION;
    }
    // 0x8026F148
    virtual int GetType() {
        return EFFECT_ROCK;
    }
    // 0x8026F150
    virtual bool CanRestart() {
        return true;
    }
    virtual void Update(float a_dt);
    // 0x8026F158
    // Puts the widget's angle back
    virtual ~WidgetRockEffect() {
        m_widget->m_rotation = m_angle;
    }

    // a_angle to each side, once every a_period, changing over a_time
    void SetRock(float a_angle, float a_period, float a_time);
    void Stop(float a_time);

    // Makes the values it has reached the ones it changes from
    void Settle()
    {
        if (m_progress < 1.0f) {
            m_fromSize = Lerp(m_fromSize, m_toSize, m_progress);
            m_fromFrequency = Lerp(m_fromFrequency, m_toFrequency, m_progress);
        } else {
            m_fromSize = m_toSize;
            m_fromFrequency = m_toFrequency;
        }
    }

    /* 0x10 */ float m_angle;  // the angle it rocks about
    /* 0x14 */ float m_phase;
    /* 0x18 */ float m_fromSize;  // the angle to each side
    /* 0x1C */ float m_toSize;
    /* 0x20 */ float m_fromFrequency;
    /* 0x24 */ float m_toFrequency;
    /* 0x28 */ float m_progress;  // of the change from the "from" values to the "to" ones (0 to 1)
    /* 0x2C */ float m_rate;      // one over the time the change takes
};

#endif
