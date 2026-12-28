#ifndef GAME_WIDGETFLASHEFFECT_H
#define GAME_WIDGETFLASHEFFECT_H

#include "engine/animation/AnimBlender.h"
#include "engine/objects/GameObject.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "game/ui/widgets/StopWidgetEffect.h"

// The file name is made up (the original's isn't known).
// A widget effect that blinks a widget (WidgetFlashEffect.cpp). The names are made up.

// Shows and hides a widget in turn
class WidgetFlashEffect : public WidgetEffect {
public:
    WidgetFlashEffect(Widget* a_widget) : WidgetEffect(a_widget) {}
    virtual ~WidgetFlashEffect();
    virtual int GetKind();
    virtual int GetType();
    virtual bool CanRestart();
    virtual void Update(float a_dt);

    // Starts it, showing or hiding the widget every period
    void Start(float a_period);
    // Leaves the widget shown or hidden and ends the effect
    void Stop(bool a_isShown);

    /* 0x10 */ float m_time;  // since the last switch
    /* 0x14 */ float m_period;
    /* 0x18 */ bool m_isShown;
};

#endif
