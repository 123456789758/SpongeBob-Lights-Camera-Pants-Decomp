#ifndef ENGINE_OBJECTNAMETABLE_H
#define ENGINE_OBJECTNAMETABLE_H

// The file name is made up (the original's isn't known).
// A hash table of named objects. The names are made up; unknown things keep their address names.

#include "engine/util/SharedString.h"
#include <string.h>

// Objects (T) by their m_name: a chained hash table, each chain (through their m_nameNext) sorted by
// name
template <class T>
class ObjectNameTable {
public:
    // a_bucketCount is a power of two
    ObjectNameTable(unsigned int a_bucketCount);
    ~ObjectNameTable();
    // Adds it (if one has its name already, returns that one instead)
    T* Add(T* a_object);
    // Takes it out; returns it (NULL if it isn't in)
    T* Remove(T* a_object);
    // The object with that name (NULL if none)
    T* Find(const char* const& a_name);

    /* 0x00 */ T** m_buckets;
    /* 0x04 */ unsigned int m_count;
    /* 0x08 */ unsigned int m_bucketCount;
};

// 0x80061900
template <class T>
ObjectNameTable<T>::ObjectNameTable(unsigned int a_bucketCount) {
    m_bucketCount = a_bucketCount;
    m_buckets = new T*[a_bucketCount];
    for (int i = m_bucketCount; i-- != 0;) {
        m_buckets[i] = 0;
    }
    m_count = 0;
}

// 0x80061970
template <class T>
ObjectNameTable<T>::~ObjectNameTable() {
    delete[] m_buckets;
}

// 0x800619C4
template <class T>
T* ObjectNameTable<T>::Add(T* a_object) {
    T** link = &m_buckets[(m_bucketCount - 1) & Hash(a_object->m_name.m_chars)];
    for (; *link != 0; link = &(*link)->m_nameNext) {
        int order = strcmp(a_object->m_name.m_chars, (*link)->m_name.m_chars);
        if (order == 0) {
            return *link;
        }
        if (order < 0) {
            break;
        }
    }
    a_object->m_nameNext = *link;
    *link = a_object;
    m_count++;
    return 0;
}

// 0x80061A94
template <class T>
T* ObjectNameTable<T>::Remove(T* a_object) {
    T** link = &m_buckets[(m_bucketCount - 1) & Hash(a_object->m_name.m_chars)];
    for (; *link != 0; link = &(*link)->m_nameNext) {
        if (a_object == *link) {
            *link = a_object->m_nameNext;
            m_count--;
            return a_object;
        }
    }
    return 0;
}

// 0x80061B14
template <class T>
T* ObjectNameTable<T>::Find(const char* const& a_name) {
    for (T* object = m_buckets[(m_bucketCount - 1) & Hash(a_name)]; object != 0;
         object = object->m_nameNext) {
        int order = strcmp(object->m_name.m_chars, a_name);
        if (order == 0) {
            return object;
        }
        if (order > 0) {
            return 0;
        }
    }
    return 0;
}

#endif
