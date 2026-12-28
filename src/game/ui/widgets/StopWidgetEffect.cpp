// The file name is made up (the original's isn't known).
// Stopping one of the widgets' effects. The names are made up, and unknown things keep their
// address names.
#include "game/ui/widgets/StopWidgetEffect.h"

// 0x8026E824
extern "C" void StopWidgetEffect(WidgetEffect* a_effect)
{
    if (a_effect->m_next != 0) {
        a_effect->m_next->m_prev = a_effect->m_prev;
        a_effect->m_prev->m_next = a_effect->m_next;
    }
    delete a_effect;
}
