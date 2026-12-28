// The file name is made up (the original's isn't known).
// A hash table from names to numbers, used to find the world's waypoints. The names are made up.
#include "engine/world/NameTable.h"
#include "engine/memory/EngineHeap.h"
#include <string.h>

// 0x800630F4
NameTable::NameTable(unsigned int a_size) {
    m_size = a_size;
    m_buckets = new Entry*[a_size];
    for (int i = m_size; i-- != 0;) {
        m_buckets[i] = 0;
    }
    m_count = 0;
}

// 0x80063164
NameTable::~NameTable() {
    Clear();
    delete[] m_buckets;
}

// 0x800631BC
int* NameTable::Find(const char* const& a_key) {
    Entry** link = Bucket(a_key);
    while (*link != 0) {
        int order = strcmp((*link)->m_key, a_key);
        if (order == 0) {
            return &(*link)->m_value;
        }
        if (order > 0) {
            return 0;
        }
        link = &(*link)->m_next;
    }
    return 0;
}

// 0x80063274
bool NameTable::Add(const char* const& a_key, const int& a_value) {
    Entry** link = Bucket(a_key);
    for (; *link != 0; link = &(*link)->m_next) {
        int order = strcmp(a_key, (*link)->m_key);
        if (order == 0) {
            return false;
        }
        if (order < 0) {
            break;
        }
    }
    Entry* entry = (Entry*)MemAlloc(sizeof(Entry), 0);
    entry->m_key = a_key;
    entry->m_value = a_value;
    entry->m_next = *link;
    *link = entry;
    m_count++;
    return true;
}

// 0x8006336C
void NameTable::Clear() {
    for (int i = m_size; i-- != 0;) {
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
