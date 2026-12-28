#ifndef ENGINE_STRINGKEYTABLECODE_H
#define ENGINE_STRINGKEYTABLECODE_H

// The file name is made up (the original's isn't known).
// The code of StringKeyTable's functions (StringKeyTable.h) for the tables that are inlined where
// they're used, without Remove, which only the files with their own copy of the code call. The names
// are made up.

#include "engine/util/StringKeyTable.h"
#include "engine/memory/EngineHeap.h"
#include <new>
#include <string.h>

// 0x8004CA68, 0x8020D7B0
template <class Value>
StringKeyTable<Value>::StringKeyTable(unsigned int a_bucketCount) {
    m_bucketCount = a_bucketCount;
    m_buckets = new Node*[a_bucketCount];
    int index = m_bucketCount;
    while (index-- != 0) {
        m_buckets[index] = 0;
    }
    m_count = 0;
}

// 0x8004CAD8, 0x8020D820
template <class Value>
StringKeyTable<Value>::~StringKeyTable() {
    Clear();
    delete[] m_buckets;
}

// 0x8004CB30, 0x8020D878
template <class Value>
Value* StringKeyTable<Value>::Find(const String& a_key) {
    unsigned int hash = Hash(a_key.m_chars);
    for (Node** link = &m_buckets[(m_bucketCount - 1) & hash]; *link != 0;
         link = &(*link)->m_next) {
        int order = strcmp((*link)->m_key.m_chars, a_key.m_chars);
        if (order == 0) {
            return &(*link)->m_value;
        }
        if (order > 0) {
            return 0;
        }
    }
    return 0;
}

// 0x8004CBE8, 0x8020D930
template <class Value>
bool StringKeyTable<Value>::Add(const String& a_key, const Value& a_value) {
    unsigned int hash = Hash(a_key.m_chars);
    Node** link;
    for (link = &m_buckets[(m_bucketCount - 1) & hash]; *link != 0; link = &(*link)->m_next) {
        int order = strcmp(a_key.m_chars, (*link)->m_key.m_chars);
        if (order == 0) {
            return false;
        }
        if (order < 0) {
            break;
        }
    }
    Node* node = new (MemAlloc(sizeof(Node), 0)) Node;
    node->m_key = a_key;
    node->m_value = a_value;
    node->m_next = *link;
    *link = node;
    m_count++;
    return true;
}

// 0x8004CCF4, 0x8020DA34
template <class Value>
void StringKeyTable<Value>::Clear() {
    for (int i = m_bucketCount; i-- != 0;) {
        Node* node = m_buckets[i];
        while (node != 0) {
            Node* next = node->m_next;
            node->~Node();
            MemFree(node);
            node = next;
        }
        m_buckets[i] = 0;
    }
    m_count = 0;
}

#endif
