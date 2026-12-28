#ifndef GAME_WIDGETEFFECT_H
#define GAME_WIDGETEFFECT_H

// The file name is made up (the original's isn't known).
// The base class of the effects that run on a widget. The names are made up, and unknown things
// keep their address names.

#include "engine/util/SharedString.h"

class Widget;

// What an effect changes; a widget runs one effect of a kind at a time
enum WidgetEffectKind {
    EFFECT_KIND_ALPHA,
    EFFECT_KIND_COLOR,
    EFFECT_KIND_SCALE,
    EFFECT_KIND_ROTATION,
    EFFECT_KIND_POSITION,
    EFFECT_KIND_VISIBILITY,
    EFFECT_KIND_TEXTURE_UV
};

// Which effect it is
enum WidgetEffectType {
    EFFECT_MOVE = 1,
    EFFECT_TURN,
    EFFECT_SPIN,
    EFFECT_ROCK,
    EFFECT_SCALE,
    EFFECT_THROB,
    EFFECT_WOBBLE,
    EFFECT_COLOR,
    EFFECT_FADE,
    EFFECT_FLASH,
    EFFECT_TEXTURE_UV
};

class WidgetEffect : public ListLink {
public:
    WidgetEffect() {}
    WidgetEffect(Widget* a_widget) : m_widget(a_widget) {}
    virtual int GetKind() = 0;  // its kind
    virtual int GetType() = 0;  // its type
    // 0x801EB128
    // Whether starting the same effect again reuses this one
    virtual bool CanRestart() {
        return false;
    }
    virtual void Update(float a_dt) = 0;  // steps it on
    // 0x801EB0E0
    virtual ~WidgetEffect() {}

    /* 0x0C */ Widget* m_widget;  // the widget it runs on
};

#endif
