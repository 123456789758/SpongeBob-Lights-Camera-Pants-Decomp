#ifndef GAME_OBJECTHASHTABLE_H
#define GAME_OBJECTHASHTABLE_H

#include "engine/memory/EngineHeap.h"
#include <new>

// The file name is made up (the original's isn't known).
// A hash table: a power-of-two number of buckets, each a chain of nodes in key order (the engine's
// SortedHashTable, but its nodes are constructed). The names are made up.
template <class K, class V>
struct ObjectHashTable {
    struct Node {
        Node() : m_key(0) {}

        /* 0x00 */ K m_key;
        /* 0x10 */ V m_value;  // the value
        /* 0x40 */ Node* m_next;
    };

    // Goes through every node
    struct Iterator {
        // Starts at the first node
        Iterator(ObjectHashTable* a_table) {
            unsigned int bucket = 0;
            Node* node = 0;
            while (node == 0 && bucket < a_table->m_bucketCount) {
                node = a_table->m_buckets[bucket++];
            }
            m_table = a_table;
            m_node = node;
            m_bucket = bucket;
        }
        // At the end of a chain, goes on to the next one with a node
        void SkipEmptyBuckets() {
            while (m_node == 0 && m_bucket < m_table->m_bucketCount) {
                m_node = m_table->m_buckets[m_bucket++];
            }
        }
        // Moves on to the next node
        void Next() {
            if (m_node != 0) {
                m_node = m_node->m_next;
            }
            SkipEmptyBuckets();
        }

        /* 0x00 */ ObjectHashTable* m_table;
        /* 0x04 */ Node* m_node;  // the node
        /* 0x08 */ unsigned int m_bucket;
    };

    ObjectHashTable(unsigned int a_bucketCount);
    ~ObjectHashTable();
    // The value stored under a_key (NULL if none)
    V* Find(const K& a_key);
    void FreeNodes();
    // Adds a node for a_key (false if there is one already)
    bool Insert(const K& a_key, const V& a_value);

    /* 0x00 */ Node** m_buckets;
    /* 0x04 */ unsigned int m_count;
    /* 0x08 */ unsigned int m_bucketCount;
};

// 0x802B05DC
template <class K, class V>
ObjectHashTable<K, V>::ObjectHashTable(unsigned int a_bucketCount)
{
    m_bucketCount = a_bucketCount;
    m_buckets = new Node*[a_bucketCount];
    int i = m_bucketCount;
    while (i-- != 0) {
        m_buckets[i] = 0;
    }
    m_count = 0;
}

// 0x802B064C
template <class K, class V>
ObjectHashTable<K, V>::~ObjectHashTable()
{
    FreeNodes();
    delete[] m_buckets;
}

// 0x802B06A4
template <class K, class V>
V* ObjectHashTable<K, V>::Find(const K& a_key)
{
    Node** link = &m_buckets[(m_bucketCount - 1) & a_key];
    Node* node;
    while ((node = *link) != 0) {
        int difference = node->m_key - a_key;
        if (difference == 0) {
            return &node->m_value;
        }
        if (difference > 0) {
            return 0;
        }
        link = &node->m_next;
    }
    return 0;
}

// 0x802B0700
template <class K, class V>
bool ObjectHashTable<K, V>::Insert(const K& a_key, const V& a_value)
{
    Node** link = &m_buckets[(m_bucketCount - 1) & a_key];
    Node* current;
    while ((current = *link) != 0) {
        int difference = a_key - current->m_key;
        if (difference == 0) {
            return false;
        }
        if (difference < 0) {
            break;
        }
        link = &current->m_next;
    }
    Node* memory = (Node*)MemAlloc(sizeof(Node), 0);
    Node* node = new (memory) Node;
    node->m_key = a_key;
    node->m_value = a_value;
    node->m_next = *link;
    *link = node;
    m_count++;
    return true;
}

// 0x802B0860
template <class K, class V>
void ObjectHashTable<K, V>::FreeNodes()
{
    int i = m_bucketCount;
    while (i-- != 0) {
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
