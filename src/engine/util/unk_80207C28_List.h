#ifndef ENGINE_UNK_80207C28_LIST_H
#define ENGINE_UNK_80207C28_LIST_H

#include "engine/memory/unk_8009597C.h"
#include <new>

// A doubly linked list of values, its nodes on the engine heap. All of it is inlined where it's
// used, so the names are made up.
template <class T>
struct Struct_80207C28_List {
    struct Node {
        /* 0x00 */ T value;
        Node* prev;
        Node* next;
    };

    Struct_80207C28_List() {
        unk4 = 0;
        unk0 = 0;
    }
    ~Struct_80207C28_List() { fn_clear(); }

    // Frees them all
    void fn_clear() {
        Node* n = unk0;
        while (n != 0) {
            Node* next = n->next;
            n->~Node();
            fn_80095A24(n);
            n = next;
        }
        unk4 = 0;
        unk0 = 0;
    }
    // How many there are
    unsigned int fn_count() const {
        unsigned int count = 0;
        for (Node* n = unk0; n != 0; n = n->next) {
            count++;
        }
        return count;
    }
    // Adds one at the end (for the caller to fill in)
    Node* fn_add() {
        Node* n = (Node*)fn_800959F4(sizeof(Node), 0);
        new (n) Node;
        if (unk4 == 0) {
            unk4 = n;
            unk0 = n;
            n->next = 0;
            n->prev = 0;
        } else {
            unk4->next = n;
            n->prev = unk4;
            n->next = 0;
            unk4 = n;
        }
        return n;
    }
    // Takes n out and frees it
    void fn_remove(Node* n) {
        if (n->prev != 0) {
            n->prev->next = n->next;
        }
        if (n->next != 0) {
            n->next->prev = n->prev;
        }
        if (unk0 == n) {
            unk0 = n->next;
        }
        if (unk4 == n) {
            unk4 = n->prev;
        }
        n->~Node();
        fn_80095A24(n);
    }
    // Adds a copy of v at the end
    void fn_pushBack(const T& v) {
        Node* n = (Node*)fn_800959F4(sizeof(Node), 0);
        new (n) Node;
        n->value = v;
        if (unk4 == 0) {
            unk4 = n;
            unk0 = n;
            n->next = 0;
            n->prev = 0;
        } else {
            unk4->next = n;
            n->prev = unk4;
            n->next = 0;
            unk4 = n;
        }
    }
    // Frees the first
    void fn_popFront() {
        if (unk4 != 0) {
            if (unk4 == unk0) {
                unk4->~Node();
                fn_80095A24(unk4);
                unk0 = 0;
                unk4 = 0;
            } else {
                Node* n = unk0;
                unk0 = n->next;
                unk0->prev = 0;
                n->~Node();
                fn_80095A24(n);
            }
        }
    }

    // Frees the last
    void fn_popBack() {
        if (unk4 != 0) {
            if (unk4 == unk0) {
                unk4->~Node();
                fn_80095A24(unk4);
                unk0 = 0;
                unk4 = 0;
            } else {
                Node* n = unk4;
                unk4 = n->prev;
                unk4->next = 0;
                n->~Node();
                fn_80095A24(n);
            }
        }
    }

    // The first and the last
    /* 0x00 */ Node* unk0;
    /* 0x04 */ Node* unk4;
};

#endif
