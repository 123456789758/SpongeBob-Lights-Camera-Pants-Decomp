#ifndef ENGINE_HEAPLIST_H
#define ENGINE_HEAPLIST_H

// The file name is made up (the original's isn't known).
// A doubly linked list of values, its nodes on the engine heap. All of it is inlined where it's
// used, so the names are made up.

#include "engine/memory/EngineHeap.h"
#include <new>

template <class T>
struct HeapList {
    struct Node {
        /* 0x00 */ T value;
        Node* prev;
        Node* next;
    };

    HeapList() {
        m_tail = 0;
        m_head = 0;
    }
    ~HeapList() { Clear(); }

    // Frees every node
    void Clear() {
        Node* node = m_head;
        while (node != 0) {
            Node* next = node->next;
            node->~Node();
            MemFree(node);
            node = next;
        }
        m_tail = 0;
        m_head = 0;
    }
    unsigned int Count() const {
        unsigned int count = 0;
        for (Node* node = m_head; node != 0; node = node->next) {
            count++;
        }
        return count;
    }
    // Adds a node at the end for the caller to fill in
    Node* Add() {
        Node* node = (Node*)MemAlloc(sizeof(Node), 0);
        new (node) Node;
        if (m_tail == 0) {
            m_tail = node;
            m_head = node;
            node->next = 0;
            node->prev = 0;
        } else {
            m_tail->next = node;
            node->prev = m_tail;
            node->next = 0;
            m_tail = node;
        }
        return node;
    }
    // Unlinks and frees a node
    void Remove(Node* a_node) {
        if (a_node->prev != 0) {
            a_node->prev->next = a_node->next;
        }
        if (a_node->next != 0) {
            a_node->next->prev = a_node->prev;
        }
        if (m_head == a_node) {
            m_head = a_node->next;
        }
        if (m_tail == a_node) {
            m_tail = a_node->prev;
        }
        a_node->~Node();
        MemFree(a_node);
    }
    void PushBack(const T& a_value) {
        Node* node = (Node*)MemAlloc(sizeof(Node), 0);
        new (node) Node;
        node->value = a_value;
        if (m_tail == 0) {
            m_tail = node;
            m_head = node;
            node->next = 0;
            node->prev = 0;
        } else {
            m_tail->next = node;
            node->prev = m_tail;
            node->next = 0;
            m_tail = node;
        }
    }
    void PopFront() {
        if (m_tail != 0) {
            if (m_tail == m_head) {
                m_tail->~Node();
                MemFree(m_tail);
                m_head = 0;
                m_tail = 0;
            } else {
                Node* node = m_head;
                m_head = node->next;
                m_head->prev = 0;
                node->~Node();
                MemFree(node);
            }
        }
    }

    void PopBack() {
        if (m_tail != 0) {
            if (m_tail == m_head) {
                m_tail->~Node();
                MemFree(m_tail);
                m_head = 0;
                m_tail = 0;
            } else {
                Node* node = m_tail;
                m_tail = node->prev;
                m_tail->next = 0;
                node->~Node();
                MemFree(node);
            }
        }
    }

    /* 0x00 */ Node* m_head;  // the first
    /* 0x04 */ Node* m_tail;  // the last
};

#endif
