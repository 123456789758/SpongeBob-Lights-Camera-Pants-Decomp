#ifndef ENGINE_ENTRYTABLE_H
#define ENGINE_ENTRYTABLE_H

// The file name is made up (the original's isn't known).
// The hash table from object to entry of the spatial index. The names are made up.

#include "engine/physics/IndexEntry.h"
#include <stdint.h>

// A hash table of entries, keyed (and kept in order within each chain) by their object's address
template <class T>
struct EntryTable {
    EntryTable(int a_bucketCount);
    ~EntryTable();
    T* Add(T* a_entry);
    T* Remove(T* a_entry);
    T* Find(CollisionObject* const& a_key);

    /* 0x00 */ T** m_buckets;
    /* 0x04 */ int m_count;
    /* 0x08 */ unsigned int m_bucketCount;
};

// 0x80009818
template <class T>
EntryTable<T>::EntryTable(int a_bucketCount) {
    m_bucketCount = a_bucketCount;
    m_buckets = new T*[a_bucketCount];
    int bucket = m_bucketCount;
    while (bucket-- != 0) {
        m_buckets[bucket] = 0;
    }
    m_count = 0;
}

// 0x80009888
template <class T>
EntryTable<T>::~EntryTable() {
    delete[] m_buckets;
}

// 0x800098DC
// Adds the entry; if its object is already in, returns that object's entry instead
template <class T>
T* EntryTable<T>::Add(T* a_entry) {
    unsigned int key = (uintptr_t)a_entry->m_object;
    T* cur;
    T** link = &m_buckets[(m_bucketCount - 1) & (key >> 2)];
    while ((cur = *link) != 0) {
        int difference = key - (uintptr_t)cur->m_object;
        if (difference == 0) {
            return cur;
        }
        if (difference < 0) {
            break;
        }
        link = &cur->HashLink::m_nextInChain;
    }
    a_entry->HashLink::m_nextInChain = cur;
    *link = a_entry;
    m_count++;
    return 0;
}

// 0x80009948
// Takes the entry out; returns it, or NULL if it isn't in
template <class T>
T* EntryTable<T>::Remove(T* a_entry) {
    T** link = &m_buckets[(m_bucketCount - 1) & ((uintptr_t)a_entry->m_object >> 2)];
    T* cur;
    while ((cur = *link) != 0) {
        if (a_entry == cur) {
            *link = a_entry->HashLink::m_nextInChain;
            m_count--;
            return a_entry;
        }
        link = &cur->HashLink::m_nextInChain;
    }
    return 0;
}

// An object's hash: its address without the two low bits
inline unsigned int HashObject(const CollisionObject* a_object) {
    return (uintptr_t)a_object >> 2;
}

// 0x800099A8
// The entry for the object, or NULL
template <class T>
T* EntryTable<T>::Find(CollisionObject* const& a_key) {
    T* cur = m_buckets[(m_bucketCount - 1) & HashObject(a_key)];
    while (cur != 0) {
        int difference = (uintptr_t)cur->m_object - (uintptr_t)a_key;
        if (difference == 0) {
            return cur;
        }
        if (difference > 0) {
            return 0;
        }
        cur = cur->HashLink::m_nextInChain;
    }
    return 0;
}

#endif
