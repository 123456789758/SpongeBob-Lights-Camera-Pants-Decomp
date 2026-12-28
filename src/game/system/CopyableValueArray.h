#ifndef GAME_COPYABLEVALUEARRAY_H
#define GAME_COPYABLEVALUEARRAY_H

#include <new>

// The file name is made up (the original's isn't known).
// A growable array that copies its objects. The names are made up.

// Defined in engine/util/Array.h
template <class T>
T Max(const T& a_first, const T& a_second);

// The engine's ValueArray, with the copying it lacks
template <class T>
struct CopyableValueArray {
    CopyableValueArray() {
        m_data = 0;
        m_size = 0;
        m_capacity = 0;
        m_growStep = 0;
    }
    CopyableValueArray(const CopyableValueArray& a_other) {
        m_data = 0;
        m_size = 0;
        m_capacity = 0;
        m_growStep = 0;
        *this = a_other;
    }
    ~CopyableValueArray() { Clear(); }
    unsigned int GetSize() const { return m_size; }
    CopyableValueArray& operator=(const CopyableValueArray& a_other);

    // Adds an object at the end
    T* AddNew() {
        if (m_size >= m_capacity) {
            Reserve(m_size + 1, false);
        }
        return new (&m_data[m_size++]) T;
    }
    void Clear();
    // Grows by m_growStep at a time, or to a power of two if it's 0
    void Reserve(unsigned int a_count, bool);

    /* 0x00 */ T* m_data;
    /* 0x04 */ unsigned int m_size;
    /* 0x08 */ unsigned int m_capacity;
    /* 0x0C */ unsigned int m_growStep;
};

// 0x800CAB04, 0x800CABD0
template <class T>
void CopyableValueArray<T>::Clear() {
    if (m_data != 0) {
        for (unsigned int i = 0; i < m_size; i++) {
            m_data[i].~T();
        }
        operator delete[](m_data);
        m_data = 0;
    }
    m_capacity = 0;
    m_size = 0;
}

// 0x8010428C, 0x801044B8
template <class T>
void CopyableValueArray<T>::Reserve(unsigned int a_count, bool) {
    if (m_capacity < a_count) {
        unsigned int capacity;
        if (m_growStep != 0) {
            capacity = m_growStep * (a_count / m_growStep + 1);
        } else {
            unsigned int bits = Max<unsigned int>(2, a_count + 1) - 1;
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
                m_data[i].~T();
            }
            operator delete[](m_data);
        }
        m_data = data;
        m_capacity = capacity;
    }
}

// 0x8010471C
template <class T>
CopyableValueArray<T>& CopyableValueArray<T>::operator=(const CopyableValueArray& a_other) {
#if AVOID_UB
    // assigning an array to itself would copy from the objects it has just destroyed
    if (&a_other == this) {
        return *this;
    }
#endif
    for (unsigned int i = 0; i < m_size; i++) {
        m_data[i].~T();
    }
    if (m_capacity >= a_other.m_size) {
        m_size = a_other.m_size;
        for (unsigned int i = 0; i < m_size; i++) {
            new (&m_data[i]) T(a_other.m_data[i]);
        }
        return *this;
    }
    if (m_data != 0) {
        operator delete[](m_data);
        m_data = 0;
    }
    m_size = a_other.m_size;
    m_capacity = a_other.m_size;
    if (m_capacity != 0) {
        m_data = (T*)operator new[](m_capacity * sizeof(T));
        for (unsigned int i = 0; i < m_size; i++) {
            new (&m_data[i]) T(a_other.m_data[i]);
        }
    }
    return *this;
}

#endif
