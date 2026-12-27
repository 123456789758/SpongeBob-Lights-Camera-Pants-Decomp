#ifndef ENGINE_UNK_8020D7B0_H
#define ENGINE_UNK_8020D7B0_H

#include "engine/memory/unk_8009597C.h"
#include "engine/util/unk_8009A140.h"
#include <new>
#include <string.h>

// A table of values by name, its buckets' chains in name order
template <class V>
class Struct_8020D7B0 {
public:
    struct Node {
        /* 0x00 */ Struct_8009A2A8 unk0;
        /* 0x04 */ V unk4;
        /* 0x08 */ Node* unk8;
    };

    Struct_8020D7B0(int size);
    ~Struct_8020D7B0();

    // Takes them all out
    void fn_8020DA34();
    // The value of key (0 if there isn't one)
    V* fn_8020D878(const Struct_8009A2A8& key);
    // Adds a value under key (false if there is one already)
    bool fn_8020D930(const Struct_8009A2A8& key, const V& value);

    /* 0x00 */ Node** unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
};

// 0x8004CA68, 0x8020D7B0
template <class V>
Struct_8020D7B0<V>::Struct_8020D7B0(int size) {
    unk8 = size;
    unk0 = new Node*[size];
    int i = unk8;
    while (i-- != 0) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

// 0x8004CAD8, 0x8020D820
template <class V>
Struct_8020D7B0<V>::~Struct_8020D7B0() {
    fn_8020DA34();
    delete[] unk0;
}

// 0x8004CB30, 0x8020D878
template <class V>
V* Struct_8020D7B0<V>::fn_8020D878(const Struct_8009A2A8& key) {
    unsigned int h = fn_hash(key.unk0);
    for (Node** p = &unk0[(unk8 - 1) & h]; *p != 0; p = &(*p)->unk8) {
        int c = strcmp((*p)->unk0.unk0, key.unk0);
        if (c == 0) {
            return &(*p)->unk4;
        }
        if (c > 0) {
            return 0;
        }
    }
    return 0;
}

// 0x8004CBE8, 0x8020D930
template <class V>
bool Struct_8020D7B0<V>::fn_8020D930(const Struct_8009A2A8& key, const V& value) {
    unsigned int h = fn_hash(key.unk0);
    Node** p;
    for (p = &unk0[(unk8 - 1) & h]; *p != 0; p = &(*p)->unk8) {
        int c = strcmp(key.unk0, (*p)->unk0.unk0);
        if (c == 0) {
            return false;
        }
        if (c < 0) {
            break;
        }
    }
    Node* n = new (fn_800959F4(sizeof(Node), 0)) Node;
    n->unk0 = key;
    n->unk4 = value;
    n->unk8 = *p;
    *p = n;
    unk4++;
    return true;
}

// 0x8004CCF4, 0x8020DA34
template <class V>
void Struct_8020D7B0<V>::fn_8020DA34() {
    for (int i = unk8; i-- != 0;) {
        Node* n = unk0[i];
        while (n != 0) {
            Node* next = n->unk8;
            n->~Node();
            fn_80095A24(n);
            n = next;
        }
        unk0[i] = 0;
    }
    unk4 = 0;
}

#endif
