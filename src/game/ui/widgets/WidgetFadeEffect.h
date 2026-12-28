#ifndef GAME_WIDGETFADEEFFECT_H
#define GAME_WIDGETFADEEFFECT_H

// The file name is made up (the original's isn't known).
// WidgetFadeEffect, the widgets' fade (WidgetFadeEffect.cpp). The names are
// made up, and unknown things keep their address names.

#include "game/ui/widgets/StopWidgetEffect.h"

// Fades to an alpha over time
class WidgetFadeEffect : public WidgetEffect {
public:
    WidgetFadeEffect(Widget* a_widget) : WidgetEffect(a_widget) {}
    virtual int GetKind();
    virtual int GetType();
    virtual void Update(float a_dt);
    virtual ~WidgetFadeEffect();

    void Start(float a_alpha, float a_time);

    /* 0x10 */ float m_from;
    /* 0x14 */ float m_to;
    /* 0x18 */ float m_time;  // the time so far
    /* 0x1C */ float m_rate;  // one over the time it takes
};

#endif
