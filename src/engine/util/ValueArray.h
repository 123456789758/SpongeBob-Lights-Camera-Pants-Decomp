#ifndef ENGINE_VALUEARRAY_H
#define ENGINE_VALUEARRAY_H

// The file name is made up (the original's isn't known).
// A growable array that constructs and destroys its entries (new ones value-initialized). The
// names are made up; unknown things keep their address names.

#include <new>

// The larger of the two (Array.h)
template <class T>
T Max(const T& a_first, const T& a_second);

// A growable array of objects: unlike Array, it constructs, copies and destroys its entries
template <class T>
struct ValueArray {
    ValueArray() {
        m_data = 0;
        m_size = 0;
        m_capacity = 0;
        m_growStep = 0;
    }
    ValueArray(const ValueArray& a_other) {
        m_data = 0;
        m_size = 0;
        m_capacity = 0;
        m_growStep = 0;
        *this = a_other;
    }
    // 0x8002716C
    ~ValueArray() { Clear(); }

    T& operator[](unsigned int a_index) { return m_data[a_index]; }
    // Makes room for one more
    void ReserveOne() {
        if (m_size >= m_capacity) {
            Reserve(m_size + 1, false);
        }
    }
    static void Construct(T* a_entry) { new (a_entry) T(); }
    // Adds at the end
    void Add(const T& a_value) {
        ReserveOne();
        new (&m_data[m_size]) T(a_value);
        m_size++;
    }
    // 0x8001FC14
    // Inserts before a_index (at the end if it's past it)
    void Insert(unsigned int a_index, const T& a_value) {
        if (a_index >= m_size) {
            Add(a_value);
        } else {
            ReserveOne();
            Construct(&m_data[m_size]);
            for (unsigned int i = m_size; i > a_index; i--) {
                m_data[i] = m_data[i - 1];
            }
            m_data[a_index] = a_value;
            m_size++;
        }
    }
    // The index of the last match (-1 if none)
    template <class Other>
    unsigned int Find(const Other& a_value) const {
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
    // The last entry takes its place
    void RemoveAt(unsigned int a_index) {
        if (a_index < m_size) {
            if (--m_size != a_index) {
                m_data[a_index] = m_data[m_size];
            }
        }
    }
    // Destroys and frees all
    void Clear();
    ValueArray& operator=(const ValueArray& a_other);
    // Resizes
    void Resize(unsigned int a_size);
    // Grows the capacity to at least a_capacity
    void Reserve(unsigned int a_capacity, bool);

    /* 0x00 */ T* m_data;                // the entries
    /* 0x04 */ unsigned int m_size;      // how many
    /* 0x08 */ unsigned int m_capacity;
    /* 0x0C */ unsigned int m_growStep;      // capacity step; 0: grow to a power of two
};

// 0x800218DC, 0x80026F0C, 0x80256E00
template <class T>
void ValueArray<T>::Resize(unsigned int a_size) {
    if (a_size < m_size) {
        for (unsigned int i = a_size; i < m_size; i++) {
            m_data[i].~T();
        }
    } else if (a_size > m_size) {
        if (a_size > m_capacity) {
            Reserve(a_size, false);
        }
        for (unsigned int i = m_size; i < a_size; i++) {
            Construct(&m_data[i]);
        }
    }
    m_size = a_size;
}

// 0x8001FE08, 0x800219C4, 0x80026E74, 0x800C4864, 0x80256D54, 0x80292D20, 0x80292DBC
template <class T>
void ValueArray<T>::Clear() {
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

// 0x80292E54
template <class T>
ValueArray<T>& ValueArray<T>::operator=(const ValueArray& a_other) {
#if AVOID_UB
    // it would copy from the entries it just destroyed
    if (this == &a_other) {
        return *this;
    }
#endif
    for (unsigned int i = 0; i < m_size; i++) {
        (&m_data[i])->~T();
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

// 0x8001FEB4, 0x80021A58, 0x80026FE8, 0x800C48F8, 0x80256F34, 0x80292FB8, 0x802930CC
template <class T>
void ValueArray<T>::Reserve(unsigned int a_capacity, bool) {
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

#endif
