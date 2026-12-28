#ifndef ENGINE_OBJECTARRAY_H
#define ENGINE_OBJECTARRAY_H

// The file name is made up (the original's isn't known).
// A second growable array that constructs and destroys its entries (new ones default-constructed).
// The names are made up; unknown things keep their address names.

#include "engine/util/Construct.h"
#include <new>

// The larger of the two (Array.h)
template <class T>
T Max(const T& a_first, const T& a_second);

// A growable array of objects: unlike Array, it constructs and destroys its entries
template <class T>
struct ObjectArray {
    ObjectArray() {
        m_data = 0;
        m_size = 0;
        m_capacity = 0;
        m_growStep = 0;
    }
#if AVOID_UB
    // the default copy would share the entries, which both arrays would then free
    ObjectArray(const ObjectArray& a_other) {
        m_data = 0;
        m_size = 0;
        m_capacity = 0;
        m_growStep = 0;
        *this = a_other;
    }
#endif
    ~ObjectArray() { Clear(); }

    // Destroys and frees all
    void Clear();
    void Resize(unsigned int a_size);
    // Grows the capacity to at least a_capacity
    void Reserve(unsigned int a_capacity, bool);
    ObjectArray& operator=(const ObjectArray& a_other);
    T& operator[](unsigned int a_index) { return m_data[a_index]; }
    // 0x800A5834
    // Adds a new entry at the end
    T* Add() {
        if (m_size >= m_capacity) {
            Reserve(m_size + 1, false);
        }
        return ConstructAt(&m_data[m_size++]);
    }
    // Adds an entry made from a_value
    template <class Other>
    void Add(const Other& a_value) {
        if (m_size >= m_capacity) {
            Reserve(m_size + 1, false);
        }
        new (&m_data[m_size]) T(a_value);
        m_size++;
    }
    // The index of the last match (-1 if none)
    unsigned int Find(const T& a_value) const {
        if (m_size == 0) {
            return -1;
        }
        unsigned int index = m_size - 1;
        do {
            if (m_data[index] == a_value) {
                return index;
            }
        } while (index-- != 0);
        return -1;
    }
    // Takes out an entry, keeping the rest in order
    void EraseOrdered(unsigned int a_index) {
        if (a_index < m_size) {
            for (unsigned int i = a_index + 1; i < m_size; i++) {
                m_data[i - 1] = m_data[i];
            }
            m_size--;
        }
    }

    /* 0x00 */ T* m_data;                  // the entries
    /* 0x04 */ unsigned int m_size;        // how many
    /* 0x08 */ unsigned int m_capacity;        // capacity
    /* 0x0C */ unsigned int m_growStep;  // 0: grow to a power of two
};

// 0x8005CC4C (the first of 7 instances)
template <class T>
void ObjectArray<T>::Clear() {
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

// 0x800A8A54
template <class T>
ObjectArray<T>& ObjectArray<T>::operator=(const ObjectArray<T>& a_other) {
#if AVOID_UB
    // it would copy from the entries it just destroyed
    if (this == &a_other) {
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
    m_capacity = m_size = a_other.m_size;
    if (m_capacity != 0) {
        m_data = (T*)operator new[](m_capacity * sizeof(T));
        for (unsigned int i = 0; i < m_size; i++) {
            new (&m_data[i]) T(a_other.m_data[i]);
        }
    }
    return *this;
}

// 0x8005CDD0 (the first of 7 instances)
template <class T>
void ObjectArray<T>::Reserve(unsigned int a_capacity, bool) {
    if (m_capacity < a_capacity) {
        unsigned int capacity;
        if (m_growStep != 0) {
            capacity = m_growStep * (a_capacity / m_growStep + 1);
        } else {
            // The next power of two above a_capacity, at least 2
            unsigned int bits = Max<unsigned int>(2, a_capacity + 1) - 1;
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

// 0x8005CCE4, 0x800A8D30, 0x80198944
template <class T>
void ObjectArray<T>::Resize(unsigned int a_size) {
    if (a_size < m_size) {
        for (unsigned int i = a_size; i < m_size; i++) {
            m_data[i].~T();
        }
    } else if (a_size > m_size) {
        if (a_size > m_capacity) {
            Reserve(a_size, false);
        }
        for (unsigned int i = m_size; i < a_size; i++) {
            ConstructAt(&m_data[i]);
        }
    }
    m_size = a_size;
}

#endif
