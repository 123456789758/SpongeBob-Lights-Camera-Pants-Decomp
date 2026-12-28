#ifndef ENGINE_ADDRESSTABLE_H
#define ENGINE_ADDRESSTABLE_H

// The file name is made up (the original's isn't known).
// A hash table keyed by address. The names are made up; unknown things keep their address names.

#include "engine/memory/EngineHeap.h"
#include <stdint.h>

class IThink;

// Values by address: a chained hash table, each chain sorted by address
template <class Key, class Value>
class AddressTable {
public:
    struct Entry {
        /* 0x00 */ Key m_key;
        /* 0x04 */ Value m_value;
        /* 0x08 */ Entry* m_next;
    };

    // a_bucketCount is a power of two
    AddressTable(unsigned int a_bucketCount);
    ~AddressTable();
    // The value for a_key (NULL if none)
    Value* Find(const Key& a_key);
    // Adds it (false if the key is there already)
    bool Add(const Key& a_key, const Value& a_value);
    // Frees every entry
    void Clear();

    /* 0x00 */ Entry** m_buckets;
    /* 0x04 */ unsigned int m_count;
    /* 0x08 */ unsigned int m_bucketCount;
};

inline unsigned int Hash(IThink* a_think) {
    return (uintptr_t)a_think >> 3;
}

// 0x80061688
template <class Key, class Value>
AddressTable<Key, Value>::AddressTable(unsigned int a_bucketCount) {
    m_bucketCount = a_bucketCount;
    m_buckets = new Entry*[a_bucketCount];
    for (int i = m_bucketCount; i-- != 0;) {
        m_buckets[i] = 0;
    }
    m_count = 0;
}

// 0x800616F8
template <class Key, class Value>
AddressTable<Key, Value>::~AddressTable() {
    Clear();
    delete[] m_buckets;
}

// 0x80061750
template <class Key, class Value>
Value* AddressTable<Key, Value>::Find(const Key& a_key) {
    Entry** link = &m_buckets[(m_bucketCount - 1) & Hash(a_key)];
    while (*link != 0) {
        Entry* entry = *link;
        int difference = (uintptr_t)entry->m_key - (uintptr_t)a_key;
        if (difference == 0) {
            return &entry->m_value;
        }
        if (difference > 0) {
            return 0;
        }
        link = &entry->m_next;
    }
    return 0;
}

// 0x800617B0
template <class Key, class Value>
bool AddressTable<Key, Value>::Add(const Key& a_key, const Value& a_value) {
    Entry** link = &m_buckets[(m_bucketCount - 1) & Hash(a_key)];
    while (*link != 0) {
        Entry* entry = *link;
        int difference = (uintptr_t)a_key - (uintptr_t)entry->m_key;
        if (difference == 0) {
            return false;
        }
        if (difference < 0) {
            break;
        }
        link = &entry->m_next;
    }
    void* memory = MemAlloc(sizeof(Entry), 0);
    Entry* entry = (Entry*)memory;
    entry->m_key = a_key;
    entry->m_value = a_value;
    entry->m_next = *link;
    *link = entry;
    m_count++;
    return true;
}

// 0x80061884
template <class Key, class Value>
void AddressTable<Key, Value>::Clear() {
    for (int i = m_bucketCount; i-- != 0;) {
        Entry* entry = m_buckets[i];
        while (entry != 0) {
            Entry* next = entry->m_next;
            MemFree(entry);
            entry = next;
        }
        m_buckets[i] = 0;
    }
    m_count = 0;
}

#endif
