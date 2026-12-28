#ifndef ENGINE_LINKLIST_H
#define ENGINE_LINKLIST_H

// The file name is made up (the original's isn't known).
// A list of ListLinks. The names are made up; unknown things keep their address names.

#include "engine/EngineTypes.h"

// The list's head: a link too, pointing at itself when empty
struct LinkList : public ListLink {
    LinkList() {
        m_next = this;
        m_prev = this;
    }
    // The links aren't the list's to free
    ~LinkList() {}
    // 0x80069018
    // Whether it's empty
    bool IsEmpty() const { return m_next == this; }
    // The last link (the head itself if empty)
    ListLink* Back() const { return m_prev; }
    int Count() const {
        int count = 0;
        for (ListLink* link = m_next; link != this; link = link->m_next) {
            count++;
        }
        return count;
    }
    // Takes off the last link (NULL if none); its pointers are left as they were
    ListLink* PopBack();
    // Takes off the first link (NULL if none) and clears its pointers
    ListLink* PopFront();
    void PushFront(ListLink* a_link) {
        a_link->m_prev = this;
        a_link->m_next = m_next;
        m_next->m_prev = a_link;
        m_next = a_link;
    }
    void PushBack(ListLink* a_link) {
        a_link->m_prev = m_prev;
        a_link->m_next = this;
        m_prev->m_next = a_link;
        m_prev = a_link;
    }
};

// 0x80068FC8
// Takes a link off its list
inline void Unlink(ListLink* a_link) {
    a_link->m_next->m_prev = a_link->m_prev;
    a_link->m_prev->m_next = a_link->m_next;
}

// 0x80068FE4
inline ListLink* LinkList::PopBack() {
    if (m_prev == this) {
        return 0;
    }
    ListLink* link = m_prev;
    link->m_next->m_prev = link->m_prev;
    link->m_prev->m_next = link->m_next;
    return link;
}

inline ListLink* LinkList::PopFront() {
    ListLink* link = m_next;
    if (link == this) {
        return 0;
    }
    Unlink(link);
    link->m_prev = 0;
    link->m_next = 0;
    return link;
}

// Moves a_node on to the next one, unless it's at the end already
template <class Node>
inline void StepNode(Node*& a_node) {
    if (a_node != 0) {
        a_node = a_node->m_next;
    }
}

// Whether the list with this head has no links
inline bool IsEmpty(const ListLink* a_head) {
    return a_head->m_next == a_head;
}

// The number of links in the list with this head
inline int CountLinks(ListLink* a_head) {
    int count = 0;
    for (ListLink* link = a_head->m_next; link != a_head; link = link->m_next) {
        count++;
    }
    return count;
}

#endif
