#ifndef ENGINE_LISTHEAD_H
#define ENGINE_LISTHEAD_H

// The file name is made up (the original's isn't known).
// Another list head (the XML elements' lists). The names are made up; unknown things keep their
// address names.

#include "engine/EngineTypes.h"

// The head of a list of links, pointing at itself when empty
struct ListHead : public ListLink {
    ListHead() {
        m_next = this;
        m_prev = this;
    }
    // 0x800A01D0
    // The first link (the head itself if empty)
    ListLink* GetFirst() {
        return m_next;
    }
    // 0x800A01D8
    // Whether it's empty
    bool IsEmpty() {
        return m_next == this;
    }
    // 0x800A01EC
    // Takes off the first link (NULL if none)
    ListLink* PopFront() {
        if (IsEmpty()) {
            return 0;
        }
        ListLink* first = m_next;
        first->m_next->m_prev = first->m_prev;
        first->m_prev->m_next = first->m_next;
        return first;
    }
};

#endif
