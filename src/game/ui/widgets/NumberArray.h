#ifndef GAME_NUMBERARRAY_H
#define GAME_NUMBERARRAY_H

// The file name is made up (the original's isn't known).
// The growable array a widget's lists of numbers are read into (its functions that aren't inlined
// come out in Widget.cpp). The names are made up.

#include <new>

template <class T>
struct NumberArray {
    static unsigned int s_minCapacity;

    NumberArray() {
        m_data = 0;
        m_size = 0;
        m_capacity = 0;
        m_growStep = 0;
    }
    ~NumberArray() { Clear(); }

    void Add(T a_value) {
        if (m_size >= m_capacity) {
            Reserve(m_size + 1, false);
        }
        new (m_data + m_size) T(a_value);
        m_size++;
    }

    // Frees the entries
    void Clear();
    // Grows the capacity to at least a_capacity
    void Reserve(unsigned int a_capacity, bool);

    /* 0x00 */ T* m_data;
    /* 0x04 */ unsigned int m_size;
    /* 0x08 */ unsigned int m_capacity;
    /* 0x0C */ unsigned int m_growStep;  // 0: grow to a power of two
};

template <class T>
unsigned int NumberArray<T>::s_minCapacity = 2;

// 0x801EAF40
template <class T>
void NumberArray<T>::Clear()
{
    if (m_data != 0) {
        for (unsigned int i = 0; i < m_size; i++) {
        }
        operator delete[](m_data);
        m_data = 0;
    }
    m_capacity = 0;
    m_size = 0;
}

// 0x801EAFD8
template <class T>
void NumberArray<T>::Reserve(unsigned int a_capacity, bool)
{
    if (m_capacity < a_capacity) {
        unsigned int capacity;
        if (m_growStep != 0) {
            capacity = m_growStep * (a_capacity / m_growStep + 1);
        } else {
            // The next power of two above a_capacity, at least s_minCapacity
            unsigned int bits = a_capacity + 1;
            if (s_minCapacity > bits) {
                bits = s_minCapacity;
            }
            bits--;
            bits |= bits >> 16;
            bits |= bits >> 8;
            bits |= bits >> 4;
            bits |= bits >> 2;
            bits |= bits >> 1;
            capacity = bits + 1;
        }
        T* data = (T*)operator new[](capacity * sizeof(T));
        if (m_data != 0) {
            for (unsigned int i = 0; i < m_size; i++) {
                new (&data[i]) T(m_data[i]);
            }
            operator delete[](m_data);
        }
        m_data = data;
        m_capacity = capacity;
    }
}

#endif
