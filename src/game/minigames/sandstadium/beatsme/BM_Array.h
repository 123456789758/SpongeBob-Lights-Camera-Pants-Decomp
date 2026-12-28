#ifndef GAME_BM_ARRAY_H
#define GAME_BM_ARRAY_H

#include "engine/EngineTypes.h"
#include <new>

// Beats Me: A growable array that constructs and destroys its entries.
// The file name is made up (the original's isn't known), and so are the names.

template <class T>
struct BM_Array {
    // The capacity a first grow starts from
    static unsigned int s_minCapacity;

    // 0x8020CB64
    BM_Array() : m_data(0), m_size(0), m_capacity(0), m_growStep(0) {}
    // 0x8020CB14
    ~BM_Array() { Clear(); }

    void Clear();
    void Reserve(unsigned int a_count, bool a_exact);
    void Resize(unsigned int a_size);
    // Adds an entry at the end
    void Add(const T& a_value) {
        if (m_size >= m_capacity) {
            Reserve(m_size + 1, false);
        }
        new (&m_data[m_size]) T(a_value);
        m_size++;
    }

    /* 0x00 */ T* m_data;
    /* 0x04 */ unsigned int m_size;
    /* 0x08 */ unsigned int m_capacity;
    /* 0x0C */ unsigned int m_growStep;  // 0 grows to a power of two
};

// 0x8020CB7C
// Destroys and frees the entries
template <class T>
void BM_Array<T>::Clear() {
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

// 0x8020CC14
// Grows the capacity to at least a_count (a_exact isn't used)
template <class T>
void BM_Array<T>::Reserve(unsigned int a_count, bool a_exact) {
    if (m_capacity < a_count) {
        unsigned int capacity;
        if (m_growStep != 0) {
            capacity = m_growStep * (a_count / m_growStep + 1);
        } else {
            // the next power of two above a_count
            unsigned int bits = a_count + 1;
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

// 0x8020CD1C
template <class T>
void BM_Array<T>::Resize(unsigned int a_size) {
    if (a_size < m_size) {
        for (unsigned int i = a_size; i < m_size; i++) {
            m_data[i].~T();
        }
    } else if (a_size > m_size) {
        if (a_size > m_capacity) {
            Reserve(a_size, false);
        }
        for (unsigned int i = m_size; i < a_size; i++) {
            new (&m_data[i]) T;
        }
    }
    m_size = a_size;
}

#endif
