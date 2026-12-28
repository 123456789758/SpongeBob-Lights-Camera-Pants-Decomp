#ifndef ENGINE_RESOURCETABLE_H
#define ENGINE_RESOURCETABLE_H

// The file name is made up (the original's isn't known).
// A hash table of resources by name, each chain in name order. The names are made up.

#include "engine/util/SharedString.h"
#include <string.h>

// T has an m_name and an m_hashNext
template <class T>
struct ResourceTable {
    ResourceTable(int a_size);
    ~ResourceTable();
    // Returns the one already there with that name, else adds it and returns NULL
    T* Add(T* a_resource);
    // Returns it, or NULL if it wasn't there
    T* Remove(T* a_resource);
    T* Find(const String& a_name);

    /* 0x00 */ T** m_buckets;
    /* 0x04 */ int m_count;
    /* 0x08 */ unsigned int m_bucketCount;  // a power of two
};

// 0x8006907C
template <class T>
ResourceTable<T>::ResourceTable(int a_size) {
    m_bucketCount = a_size;
    m_buckets = new T*[a_size];
    for (int i = m_bucketCount; i-- != 0;) {
        m_buckets[i] = 0;
    }
    m_count = 0;
}

// 0x800690EC
template <class T>
ResourceTable<T>::~ResourceTable() {
    delete[] m_buckets;
}

// 0x80069140
template <class T>
T* ResourceTable<T>::Add(T* a_resource) {
    T** link;
    for (link = &m_buckets[Hash(a_resource->m_name.m_chars) & (m_bucketCount - 1)]; *link != 0;
         link = &(*link)->m_hashNext) {
        int order = strcmp(a_resource->m_name.m_chars, (*link)->m_name.m_chars);
        if (order == 0) {
            return *link;
        }
        if (order < 0) {
            break;
        }
    }
    a_resource->m_hashNext = *link;
    *link = a_resource;
    m_count++;
    return 0;
}

// 0x80069210
template <class T>
T* ResourceTable<T>::Remove(T* a_resource) {
    T** link = &m_buckets[Hash(a_resource->m_name.m_chars) & (m_bucketCount - 1)];
    while (*link != 0) {
        if (a_resource == *link) {
            *link = a_resource->m_hashNext;
            m_count--;
            return a_resource;
        }
        link = &(*link)->m_hashNext;
    }
    return 0;
}

// 0x80069290
template <class T>
T* ResourceTable<T>::Find(const String& a_name) {
    for (T* resource = m_buckets[Hash(a_name.m_chars) & (m_bucketCount - 1)]; resource != 0;
         resource = resource->m_hashNext) {
        int order = strcmp(resource->m_name.m_chars, a_name.m_chars);
        if (order == 0) {
            return resource;
        }
        if (order > 0) {
            return 0;
        }
    }
    return 0;
}

#endif
