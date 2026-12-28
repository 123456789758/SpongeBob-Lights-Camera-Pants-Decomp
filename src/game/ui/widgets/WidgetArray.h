#ifndef GAME_WIDGETARRAY_H
#define GAME_WIDGETARRAY_H

// The file name is made up (the original's isn't known).
// The growable array a widget keeps its children in (it grows in DisplayLayout.cpp). The names are
// made up, and unknown things keep their address names.

#include <string.h>

class Widget;

struct WidgetArray {
    WidgetArray() {
        m_data = 0;
        m_size = 0;
        m_capacity = 0;
        m_growStep = 0;
    }

    ~WidgetArray() {
        if (m_data != 0) {
            operator delete[](m_data);
        }
    }

    unsigned int GetCount() const { return m_size; }
    Widget* operator[](unsigned int a_index) const { return m_data[a_index]; }
    void Add(Widget* a_widget) {
        if (m_size >= m_capacity) {
            Reserve(m_size + 1, false);
        }
        m_data[m_size++] = a_widget;
    }
    // The index of the last a_widget (-1 if none)
    unsigned int Find(Widget* a_widget) const {
        if (m_size == 0) {
            return -1;
        }
        unsigned int index = m_size - 1;
        do {
            if (m_data[index] == a_widget) {
                return index;
            }
        } while (index-- != 0);
        return -1;
    }
    // Takes out an entry, keeping the rest in order
    void EraseOrdered(unsigned int a_index) {
        if (a_index < m_size) {
            memmove(&m_data[a_index], &m_data[a_index + 1], (m_size - (a_index + 1)) * sizeof(Widget*));
            m_size--;
        }
    }
    // Takes out the last a_widget (false if there is none)
    bool Remove(Widget* a_widget) {
        unsigned int index = Find(a_widget);
        if (index != -1) {
            EraseOrdered(index);
            return true;
        }
        return false;
    }
    void Clear() {
        if (m_data != 0) {
            operator delete[](m_data);
            m_data = 0;
        }
        m_capacity = 0;
        m_size = 0;
    }

    // 0x801EAE78
    void Resize(unsigned int a_count) {
        if (a_count > m_capacity) {
            Reserve(a_count, false);
        }
        m_size = a_count;
    }
    // 0x801EAEC4
    void Empty() {
        Resize(0);
    }
    // 0x801EAF0C
    unsigned int Size() const {
        return m_size;
    }
    // 0x801EAF14
    Widget** At(int a_index) {
        return &m_data[a_index];
    }
    // Grows the capacity to at least a_capacity (DisplayLayout.cpp)
    void Reserve(unsigned int a_capacity, bool);

    /* 0x00 */ Widget** m_data;      // the widgets
    /* 0x04 */ unsigned int m_size;  // how many
    /* 0x08 */ unsigned int m_capacity;  // capacity
    /* 0x0C */ unsigned int m_growStep;  // grow step; 0: to a power of two
};

#endif
