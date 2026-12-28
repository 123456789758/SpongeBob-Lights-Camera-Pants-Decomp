// The file name is made up (the original's isn't known).
// Pushing and popping the masks that say who may read the pads. The names are made up.
#include "engine/input/Input.h"
#include "engine/macros.h"

// 0x80041FE8
void Input::PushMask(unsigned int a_mask) {
#if AVOID_UB
    // the stack is full
    if (m_maskCount >= ARRAY_SIZE(m_masks)) {
        return;
    }
#endif
    m_masks[m_maskCount++] = a_mask;
}

// 0x80042004
void Input::PopMask(unsigned int a_mask) {
#if AVOID_UB
    // the first mask stays: the pads are read through the top one
    if (m_maskCount <= 1) {
        return;
    }
#endif
    m_maskCount--;
}
