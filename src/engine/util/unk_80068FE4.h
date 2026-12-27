#ifndef ENGINE_UNK_80068FE4_H
#define ENGINE_UNK_80068FE4_H

#include "engine/unk_types.h"

// A list of links (the head is a link too, pointing at itself when empty)
struct Struct_80068FE4 : public Struct_80008A8C {
    Struct_80068FE4() {
        unk0 = this;
        unk4 = this;
    }
    // Nothing to do (the links aren't the list's)
    ~Struct_80068FE4() {}
    // 0x80069018
    // Whether it's empty
    bool fn_80069018() const { return unk0 == this; }
    // The last link
    Struct_80008A8C* fn_back() const { return unk4; }
    // How many links it has
    int fn_count() const {
        int n = 0;
        for (Struct_80008A8C* p = unk0; p != this; p = p->unk0) {
            n++;
        }
        return n;
    }
    // Takes the last link off (0 if there isn't one)
    Struct_80008A8C* fn_80068FE4();
    // Takes the first link off (0 if there isn't one)
    Struct_80008A8C* fn_popFront();
    // Puts n at the front, and at the back
    void fn_pushFront(Struct_80008A8C* n) {
        n->unk4 = this;
        n->unk0 = unk0;
        unk0->unk4 = n;
        unk0 = n;
    }
    void fn_pushBack(Struct_80008A8C* n) {
        n->unk4 = unk4;
        n->unk0 = this;
        unk4->unk0 = n;
        unk4 = n;
    }
};

// 0x80068FC8
// Takes n off its list
inline void fn_80068FC8(Struct_80008A8C* n) {
    n->unk0->unk4 = n->unk4;
    n->unk4->unk0 = n->unk0;
}

// 0x80068FE4
inline Struct_80008A8C* Struct_80068FE4::fn_80068FE4() {
    if (unk4 == this) {
        return 0;
    }
    Struct_80008A8C* n = unk4;
    n->unk0->unk4 = n->unk4;
    n->unk4->unk0 = n->unk0;
    return n;
}

inline Struct_80008A8C* Struct_80068FE4::fn_popFront() {
    Struct_80008A8C* n = unk0;
    if (n == this) {
        return 0;
    }
    fn_80068FC8(n);
    n->unk4 = 0;
    n->unk0 = 0;
    return n;
}

#endif
