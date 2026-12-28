#ifndef GAME_WIDGETCOLOREFFECT_H
#define GAME_WIDGETCOLOREFFECT_H

// The file name is made up (the original's isn't known).
// WidgetColorEffect, the widgets' colour change (WidgetColorEffect.cpp). The names are
// made up, and unknown things keep their address names.

#include "game/ui/widgets/StopWidgetEffect.h"
#include "engine/physics/CollisionMeshData.h"

// Changes a widget's colour over time
class WidgetColorEffect : public WidgetEffect {
public:
    WidgetColorEffect(Widget* a_widget) : WidgetEffect(a_widget) {}
    virtual int GetKind();
    virtual int GetType();
    virtual void Update(float a_dt);
    virtual ~WidgetColorEffect();

    void Start(const WidgetColor* a_color, float a_time);

    /* 0x10 */ WidgetColor m_from;
    /* 0x14 */ WidgetColor m_to;
    /* 0x18 */ float m_time;            // the time so far
    /* 0x1C */ float m_rate;            // one over the time it takes
};

#endif
