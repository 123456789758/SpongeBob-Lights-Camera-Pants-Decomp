#ifndef GAME_WIDGETMOVEEFFECT_H
#define GAME_WIDGETMOVEEFFECT_H

// The file name is made up (the original's isn't known).
// WidgetMoveEffect, the widgets' movement (WidgetMoveEffect.cpp). The names are
// made up, and unknown things keep their address names.

#include "game/ui/widgets/StopWidgetEffect.h"

// Moves a widget to a position over time
class WidgetMoveEffect : public WidgetEffect {
public:
    WidgetMoveEffect(Widget* a_widget) : WidgetEffect(a_widget) {}
    virtual int GetKind();
    virtual int GetType();
    virtual void Update(float a_dt);
    virtual ~WidgetMoveEffect();

    void Start(float a_x, float a_y, float a_time, int a_ease);

    /* 0x10 */ Vector2 m_from;
    /* 0x18 */ Vector2 m_to;
    /* 0x20 */ float m_progress;  // 0 to 1
    /* 0x24 */ float m_rate;      // one over the time it takes
    /* 0x28 */ int m_ease;        // WidgetEase
};

#endif
