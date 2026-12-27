#ifndef GAME_UNK_802B05DC_H
#define GAME_UNK_802B05DC_H

#include "engine/memory/unk_8009597C.h"
#include <new>

// A hash table of the game's: a power-of-two number of buckets, each a chain of nodes from the
// engine heap kept in key order (the engine's Struct_8001B084, but its nodes are constructed)
template <class K, class V>
struct Struct_802B05DC {
    struct Node {
        Node() : unk0(0) {}

        /* 0x00 */ K unk0;
        /* 0x10 */ V unk10;
        /* 0x40 */ Node* unk40;
    };

    // Goes through every node
    struct Iterator {
        // Starts at the first node
        Iterator(Struct_802B05DC* t) {
            unsigned int i = 0;
            Node* n = 0;
            while (n == 0 && i < t->unk8) {
                n = t->unk0[i++];
            }
            unk0 = t;
            unk4 = n;
            unk8 = i;
        }
        // Moves on to the next bucket with a node, if at the end of one
        void fn_skip() {
            while (unk4 == 0 && unk8 < unk0->unk8) {
                unk4 = unk0->unk0[unk8++];
            }
        }
        // Moves on to the next node
        void fn_next() {
            if (unk4 != 0) {
                unk4 = unk4->unk40;
            }
            fn_skip();
        }

        /* 0x00 */ Struct_802B05DC* unk0;
        /* 0x04 */ Node* unk4;
        /* 0x08 */ unsigned int unk8;
    };

    Struct_802B05DC(unsigned int size);
    ~Struct_802B05DC();
    // The value stored under key (0 if none)
    V* fn_802B06A4(const K& key);
    // Frees every node
    void fn_802B0860();
    // Adds a node for key (false if there is one already)
    bool fn_802B0700(const K& key, const V& value);

    /* 0x00 */ Node** unk0;
    /* 0x04 */ unsigned int unk4;  // how many nodes there are
    /* 0x08 */ unsigned int unk8;  // how many buckets
};

// 0x802B05DC
template <class K, class V>
Struct_802B05DC<K, V>::Struct_802B05DC(unsigned int size)
{
    unk8 = size;
    unk0 = new Node*[size];
    int i = unk8;
    while (i-- != 0) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

// 0x802B064C
template <class K, class V>
Struct_802B05DC<K, V>::~Struct_802B05DC()
{
    fn_802B0860();
    delete[] unk0;
}

// 0x802B06A4
template <class K, class V>
V* Struct_802B05DC<K, V>::fn_802B06A4(const K& key)
{
    Node** p = &unk0[(unk8 - 1) & key];
    Node* cur;
    while ((cur = *p) != 0) {
        int d = cur->unk0 - key;
        if (d == 0) {
            return &cur->unk10;
        }
        if (d > 0) {
            return 0;
        }
        p = &cur->unk40;
    }
    return 0;
}

// 0x802B0700
template <class K, class V>
bool Struct_802B05DC<K, V>::fn_802B0700(const K& key, const V& value)
{
    Node** p = &unk0[(unk8 - 1) & key];
    Node* cur;
    while ((cur = *p) != 0) {
        int d = key - cur->unk0;
        if (d == 0) {
            return false;
        }
        if (d < 0) {
            break;
        }
        p = &cur->unk40;
    }
    Node* memory = (Node*)fn_800959F4(sizeof(Node), 0);
    Node* n = new (memory) Node;
    n->unk0 = key;
    n->unk10 = value;
    n->unk40 = *p;
    *p = n;
    unk4++;
    return true;
}

// 0x802B0860
template <class K, class V>
void Struct_802B05DC<K, V>::fn_802B0860()
{
    int i = unk8;
    while (i-- != 0) {
        Node* n = unk0[i];
        while (n != 0) {
            Node* next = n->unk40;
            n->~Node();
            fn_80095A24(n);
            n = next;
        }
        unk0[i] = 0;
    }
    unk4 = 0;
}

#endif
