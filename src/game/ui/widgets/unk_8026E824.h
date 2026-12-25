#ifndef GAME_UNK_8026E824_H
#define GAME_UNK_8026E824_H

#include <math.h>
#include "game/ui/widgets/unk_801EB138.h"

// The widgets' effects: stopping one (unk_8026E824.cpp) and the easing they share. The
// names are made up.

// Takes an effect off its widget's list and deletes it
extern "C" void fn_8026E824(Struct_801EB0E0* effect);

// The easing curves: sets k from the time t (0 to 1) by a smooth, ease in, ease out or linear curve
inline void fn_ease(float& k, int mode, float t)
{
    switch (mode) {
    case 0:
        k = -0.5f * cosf(3.1415927f * t) + 0.5f;
        break;
    case 1:
        k = 1.0f - cosf(1.5707964f * t);
        break;
    case 2:
        k = sinf(1.5707964f * t);
        break;
    default:
        k = t;
        break;
    }
}

#endif
