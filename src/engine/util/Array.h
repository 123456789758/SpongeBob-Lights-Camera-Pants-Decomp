#ifndef ENGINE_ARRAY_H
#define ENGINE_ARRAY_H

// The file name is made up (the original's isn't known).
// A growable array. The names are made up; unknown things keep their address names.

#include <cstdlib>
#include <cstring>
#include <new>

// A growable array of raw memory: entries are copied with memcpy and never constructed or
// destroyed. Its first copies of code are in CollisionIndex.cpp; CollisionMeshData.cpp has more.
template <class T>
struct Array {
    // 0x80198C64, 0x801D276C, 0x8020F9C8, 0x80237CA8, 0x80237D1C, 0x80256D18
    Array() {
        m_data = 0;
        m_size = 0;
        m_capacity = 0;
        m_growStep = 0;
    }
    // Copies the entries, not the grow step
    Array(const Array& a_other) {
        m_data = 0;
        m_size = 0;
        m_capacity = 0;
        m_growStep = 0;
        Resize(a_other.m_size);
#if AVOID_UB
        // memcpy takes no null pointer, even to copy nothing
        if (m_size != 0) {
            memcpy(m_data, a_other.m_data, m_size * sizeof(T));
        }
#else
        memcpy(m_data, a_other.m_data, m_size * sizeof(T));
#endif
    }
#if AVOID_UB
    // the default assignment would share the entries, which both arrays would then free
    Array& operator=(const Array& a_other) {
        if (this != &a_other) {
            Resize(a_other.m_size);
            if (m_size != 0) {
                memcpy(m_data, a_other.m_data, m_size * sizeof(T));
            }
        }
        return *this;
    }
#endif
    // 0x80011798 (the first of 16 instances)
    ~Array() {
        if (m_data != 0) {
            operator delete[](m_data);
        }
    }

    T& operator[](unsigned int a_index) { return m_data[a_index]; }
    const T& operator[](unsigned int a_index) const { return m_data[a_index]; }
    unsigned int Size() const { return m_size; }

    // 0x80009A94, 0x800614BC
    void Add(const T& a_value) {
        if (m_size >= m_capacity) {
            Reserve(m_size + 1, false);
        }
        m_data[m_size++] = a_value;
    }
    // 0x80061528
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
    // 0x800613EC
    // Adds it unless it's there already (false if it is)
    bool AddUnique(const T& a_value) {
        if (Find(a_value) == -1) {
            Add(a_value);
            return true;
        }
        return false;
    }
    // The last entry takes its place
    void Erase(unsigned int a_index) {
        if (--m_size != a_index) {
            m_data[a_index] = m_data[m_size];
        }
    }
    // Takes out the last match, if any
    void Remove(const T& a_value) {
        unsigned int index = Find(a_value);
        if (index == -1) {
            return;
        }
        if (index < m_size) {
            Erase(index);
        }
    }
    void Clear() {
        if (m_data != 0) {
            operator delete[](m_data);
            m_data = 0;
        }
        m_capacity = 0;
        m_size = 0;
    }
    // Erase that checks the index
    void RemoveAt(unsigned int a_index) {
        if (a_index < m_size) {
            Erase(a_index);
        }
    }
    // Takes out an entry, keeping the rest in order
    void EraseOrdered(unsigned int a_index) {
        if (a_index < m_size) {
            memmove(&m_data[a_index], &m_data[a_index + 1], (m_size - (a_index + 1)) * sizeof(T));
            m_size--;
        }
    }
    void Resize(unsigned int a_size) {
        if (a_size > m_capacity) {
            Reserve(a_size, false);
        }
        m_size = a_size;
    }
    // Adds an entry for the caller to fill in
    T& AddNew() {
        if (m_size >= m_capacity) {
            Reserve(m_size + 1, false);
        }
        T* data = m_data;
        unsigned int index = m_size++;
        return data[index];
    }
    // Inserts before a_index (at the end if it's past it)
    void Insert(unsigned int a_index, const T& a_value) {
        if (a_index >= m_size) {
            Add(a_value);
            return;
        }
        if (m_size >= m_capacity) {
            Reserve(m_size + 1, false);
        }
        memmove(&m_data[a_index + 1], &m_data[a_index], (m_size - a_index) * sizeof(T));
        m_data[a_index] = a_value;
        m_size++;
    }

    // Grows the capacity to at least a_capacity
    void Reserve(unsigned int a_capacity, bool);

    /* 0x00 */ T* m_data;
    /* 0x04 */ unsigned int m_size;
    /* 0x08 */ unsigned int m_capacity;
    /* 0x0C */ unsigned int m_growStep;  // 0: grow to a power of two
};

template <class T>
inline T Max(const T& a_first, const T& a_second) {
    return a_first > a_second ? a_first : a_second;
}

// 0x80052070
// Adds a_value at the end
template <class T>
inline void ArrayAdd(Array<T>& a_array, const T& a_value) {
    a_array.Add(a_value);
}

// 0x80051F7C
// Takes out of a_array the entries that are in a_remove
template <class T>
inline Array<T>& ArraySubtract(Array<T>& a_array, const Array<T>& a_remove) {
    for (unsigned int i = 0; i < a_remove.m_size; i++) {
        unsigned int index = a_array.Find(a_remove.m_data[i]);
        if (index != -1) {
            a_array.EraseOrdered(index);
        }
    }
    return a_array;
}

// 0x80009B00 (the first of 102 instances)
template <class T>
void Array<T>::Reserve(unsigned int a_capacity, bool) {
    if (m_capacity < a_capacity) {
        unsigned int capacity;
        if (m_growStep != 0) {
            capacity = m_growStep * (a_capacity / m_growStep + 1);
        } else {
            // The next power of two above a_capacity, at least 4
            unsigned int bits = Max<unsigned int>(4, a_capacity + 1) - 1;
            bits |= bits >> 16;
            bits |= bits >> 8;
            bits |= bits >> 4;
            bits |= bits >> 2;
            bits |= bits >> 1;
            capacity = bits + 1;
        }
        T* data = (T*)operator new[](capacity * sizeof(T));
        if (m_data != 0) {
            memcpy(data, m_data, m_size * sizeof(T));
            operator delete[](m_data);
        }
        m_data = data;
        m_capacity = capacity;
    }
}

// Removes the first a_value, keeping the order of the others; whether there was one
template <class T>
inline bool TakeOut(Array<T>& a_list, const T& a_value) {
    unsigned int index = a_list.Find(a_value);
    if (index != -1) {
        a_list.EraseOrdered(index);
        return true;
    }
    return false;
}

// The element at a_index, straight from m_data
template <class T>
inline const T& ElementAt(const Array<T>& a_list, unsigned int a_index) {
    return a_list.m_data[a_index];
}

// Adds a value at the end: Add written out, for the files that need it
template <class T, class Value>
inline void Append(Array<T>& a_list, Value a_value) {
    if (a_list.m_size >= a_list.m_capacity) {
        a_list.Reserve(a_list.m_size + 1, false);
    }
    a_list.m_data[a_list.m_size++] = a_value;
}

#endif
