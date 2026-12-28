#ifndef ENGINE_ENTRYITERATOR_H
#define ENGINE_ENTRYITERATOR_H

// The file name is made up (the original's isn't known).
// The iterator over a k-d node's entries. The names are made up.

#include "engine/EngineTypes.h"

// An iterator over the entries (T) in a list
template <class T>
struct EntryIterator {
    // 0x80009A84
    EntryIterator() {
        m_entry = 0;
        m_head = 0;
    }
    // 0x80009A68
    EntryIterator(ListLink* a_head) {
        m_entry = static_cast<T*>(a_head->m_next);
        m_head = a_head;
    }
    // 0x80009A54
    // Through a copy of this: the original takes the iterator's address somewhere here, which keeps
    // the queries' iterators on the stack
    EntryIterator& operator=(const EntryIterator& a_other) {
        EntryIterator* self = this;
        self->m_entry = a_other.m_entry;
        self->m_head = a_other.m_head;
        return *self;
    }
    // 0x800099FC
    bool IsValid() { return m_head != 0 && static_cast<ListLink*>(m_entry) != m_head; }
    // 0x80009A30
    void operator++() { m_entry = static_cast<T*>(m_entry->ListLink::m_next); }
    // 0x80009A4C
    T* operator*() { return m_entry; }

    /* 0x00 */ T* m_entry;
    /* 0x04 */ ListLink* m_head;
};

#endif
