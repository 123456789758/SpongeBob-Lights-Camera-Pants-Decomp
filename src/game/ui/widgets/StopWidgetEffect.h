#ifndef GAME_STOPWIDGETEFFECT_H
#define GAME_STOPWIDGETEFFECT_H

// The file name is made up (the original's isn't known).
// What the widgets' effects share: adding and stopping one, and the easing. The names are made up,
// and unknown things keep their address names.

#include <math.h>
#include "game/ui/widgets/Widget.h"

// Takes an effect off its widget's list and deletes it
extern "C" void StopWidgetEffect(WidgetEffect* a_effect);

// Puts an effect on the end of a widget's list
static inline void AddWidgetEffect(ListLink* a_head, ListLink* a_effect)
{
    a_effect->m_prev = a_head->m_prev;
    a_effect->m_next = a_head;
    a_head->m_prev->m_next = a_effect;
    a_head->m_prev = a_effect;
}

// Sets a_fraction from the progress a_progress (0 to 1) by a WidgetEase curve
inline void Ease(float& a_fraction, int a_ease, float a_progress)
{
    switch (a_ease) {
    case EASE_SMOOTH:
        a_fraction = -0.5f * cosf(3.1415927f * a_progress) + 0.5f;
        break;
    case EASE_IN:
        a_fraction = 1.0f - cosf(1.5707964f * a_progress);
        break;
    case EASE_OUT:
        a_fraction = sinf(1.5707964f * a_progress);
        break;
    default:
        a_fraction = a_progress;
        break;
    }
}

#endif
