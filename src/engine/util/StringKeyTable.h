#ifndef ENGINE_STRINGKEYTABLE_H
#define ENGINE_STRINGKEYTABLE_H

// The file name is made up (the original's isn't known).
// A hash table of values by name, and a way to step through it. The names are made up. The
// functions' code is in StringKeyTableCode.h; FSM.cpp and SBDisplayModule.cpp have their own copy
// at their end instead, as their objects need the code there.

#include "engine/util/SharedString.h"

// Values by name: a chained hash table, each chain sorted by name
template <class Value>
class StringKeyTable {
public:
    struct Node {
        /* 0x00 */ String m_key;
        /* 0x04 */ Value m_value;
        /* 0x08 */ Node* m_next;
    };

    // a_bucketCount is a power of two
    StringKeyTable(unsigned int a_bucketCount);
    ~StringKeyTable();

    // Frees every node
    void Clear();
    // The value of a_key (NULL if none)
    Value* Find(const String& a_key);
    // Adds it (false if the key is there already)
    bool Add(const String& a_key, const Value& a_value);
    // Frees a_key's node (false if there is none)
    bool Remove(const String& a_key);

    /* 0x00 */ Node** m_buckets;
    /* 0x04 */ unsigned int m_count;
    /* 0x08 */ unsigned int m_bucketCount;
};

// Steps through every value of a table
template <class T>
struct StringKeyTableIter {
    typedef typename StringKeyTable<T>::Node Node;

    StringKeyTableIter(const StringKeyTable<T>& a_table) : m_table(a_table) {
        unsigned int bucket = 0;
        Node* node = 0;
        while (node == 0 && bucket < a_table.m_bucketCount) {
            node = a_table.m_buckets[bucket++];
        }
        m_node = node;
        m_nextBucket = bucket;
    }
    // Goes on to the next bucket that isn't empty
    void SkipEmpty() {
        while (m_node == 0 && m_nextBucket < m_table.m_bucketCount) {
            m_node = m_table.m_buckets[m_nextBucket++];
        }
    }
    void Next() {
        if (m_node != 0) {
            m_node = m_node->m_next;
        }
        SkipEmpty();
    }

    /* 0x00 */ const StringKeyTable<T>& m_table;
    /* 0x04 */ unsigned int m_nextBucket;
    /* 0x08 */ Node* m_node;  // NULL at the end
};

#endif
