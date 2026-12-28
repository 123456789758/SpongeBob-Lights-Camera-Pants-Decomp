#ifndef GAME_INVENTORY_H
#define GAME_INVENTORY_H

#include "engine/memory/EngineHeap.h"
#include "engine/util/SharedString.h"
#include <new>
#include <string.h>

// The file name is made up (the original's isn't known).
// The players' inventory (Inventory.cpp) and the hash table by name it keeps its items in, which
// the level and IThinkPlayer use too. The names are made up; unknown things keep their address
// names.

// Memory for a T from the engine heap
template <class T>
inline T* AllocObject() {
    return (T*)MemAlloc(sizeof(T), 0);
}

// A chained hash table by name, each chain kept sorted
template <class V>
class NameHashTable {
public:
    struct Entry {
        /* 0x00 */ String m_name;
        /* 0x04 */ V m_value;
        Entry* m_next;
    };

    // a_size is the number of chains, a power of two
    NameHashTable(int a_size);
    ~NameHashTable();
    void Clear();
    // The value for a name (NULL if there's none)
    V* Find(const String& a_name);
    // Adds a value for a name (false if it has one already)
    bool Insert(const String& a_name, const V& a_value);

    /* 0x00 */ Entry** m_chains;
    /* 0x04 */ unsigned int m_count;
    /* 0x08 */ unsigned int m_chainCount;
};

// Goes through a table's entries, chain by chain
template <class V>
class NameTableIterator {
public:
    typedef typename NameHashTable<V>::Entry Entry;

    NameTableIterator(const NameHashTable<V>& a_table) : m_table(a_table), m_entry(0) { GoToFirst(); }
    void GoToFirst() {
        m_chain = 0;
        m_entry = 0;
        SkipEmptyChains();
    }
    bool IsValid() const { return m_entry != 0; }
    Entry* operator->() const { return m_entry; }
    void operator++() {
        if (m_entry != 0) {
            m_entry = m_entry->m_next;
        }
        SkipEmptyChains();
    }
    // At a chain's end, goes on to the next chain with entries
    void SkipEmptyChains() {
        while (m_entry == 0 && m_chain < m_table.m_chainCount) {
            m_entry = m_table.m_chains[m_chain++];
        }
    }

    /* 0x00 */ const NameHashTable<V>& m_table;
    /* 0x04 */ unsigned int m_chain;
    /* 0x08 */ Entry* m_entry;
};

// 0x800C274C, 0x800CAF40, 0x800D1738
template <class V>
NameHashTable<V>::NameHashTable(int a_size) {
    m_chainCount = a_size;
    m_chains = new Entry*[a_size];
    for (int i = m_chainCount; i-- != 0;) {
        m_chains[i] = 0;
    }
    m_count = 0;
}

// 0x800C27BC, 0x800CAFB0, 0x800D17A8
template <class V>
NameHashTable<V>::~NameHashTable() {
    Clear();
    delete[] m_chains;
}

// 0x800C2814, 0x800CB008, 0x800D1800
template <class V>
V* NameHashTable<V>::Find(const String& a_name) {
    Entry** link = &m_chains[(m_chainCount - 1) & Hash(a_name.m_chars)];
    for (; *link != 0; link = &(*link)->m_next) {
        int order = strcmp((*link)->m_name.m_chars, a_name.m_chars);
        if (order == 0) {
            return &(*link)->m_value;
        }
        if (order > 0) {
            return 0;
        }
    }
    return 0;
}

// 0x800C28CC, 0x800CB0C0, 0x800D18B8
template <class V>
bool NameHashTable<V>::Insert(const String& a_name, const V& a_value) {
    Entry** link = &m_chains[(m_chainCount - 1) & Hash(a_name.m_chars)];
    for (; *link != 0; link = &(*link)->m_next) {
        int order = strcmp(a_name.m_chars, (*link)->m_name.m_chars);
        if (order == 0) {
            return false;
        }
        if (order < 0) {
            break;
        }
    }
    Entry* entry = new (AllocObject<Entry>()) Entry;
    entry->m_name = a_name;
    entry->m_value = a_value;
    entry->m_next = *link;
    *link = entry;
    m_count++;
    return true;
}

// 0x800C2B18, 0x800CB1F8, 0x800D19E0
template <class V>
void NameHashTable<V>::Clear() {
    for (int i = m_chainCount; i-- != 0;) {
        Entry* entry = m_chains[i];
        while (entry != 0) {
            Entry* next = entry->m_next;
            entry->~Entry();
            MemFree(entry);
            entry = next;
        }
        m_chains[i] = 0;
    }
    m_count = 0;
}

// An inventory item
struct InventoryItem {
    /* 0x00 */ String m_name;  // its name
    /* 0x04 */ int m_count;     // how many
    /* 0x08 */ bool m_isUsed;    // used
    /* 0x09 */ bool m_isDisabled;    // disabled
};

// A player's inventory
class Inventory {
public:
    Inventory();
    virtual ~Inventory();
    void InventoryRemoveAll();
    // Adds one of the item
    bool InventoryAdd(const String& a_name);
    // Takes one of the item off (false if there are none)
    bool InventoryRemove(const char* a_name);
    // The item by name (NULL if it was never added)
    InventoryItem* InventoryFind(const char* a_name);

private:
    /* 0x04 */ int m_changeCount;
    /* 0x08 */ NameHashTable<InventoryItem> m_items;
};

#endif
