#ifndef GAME_UNK_8020CB64_H
#define GAME_UNK_8020CB64_H

#include "engine/unk_types.h"
#include <new>

// Beats Me: A growable array that constructs and destroys its entries. The names are made up.

template <class T>
struct Struct_8020CB64 {
    // The capacity a first grow starts from
    static unsigned int lbl_804E5EC4;

    // 0x8020CB64
    Struct_8020CB64() : unk0(0), unk4(0), unk8(0), unkC(0) {}
    // 0x8020CB14
    ~Struct_8020CB64() { fn_8020CB7C(); }

    void fn_8020CB7C();
    void fn_8020CC14(unsigned int n, bool exact);
    void fn_8020CD1C(unsigned int n);
    // Adds an entry at the end
    void fn_add(const T& v) {
        if (unk4 >= unk8) {
            fn_8020CC14(unk4 + 1, false);
        }
        new (&unk0[unk4]) T(v);
        unk4++;
    }

    /* 0x00 */ T* unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
};

// 0x8020CB7C
// Destroys and frees the entries
template <class T>
void Struct_8020CB64<T>::fn_8020CB7C() {
    if (unk0 != 0) {
        for (unsigned int i = 0; i < unk4; i++) {
            unk0[i].~T();
        }
        operator delete[](unk0);
        unk0 = 0;
    }
    unk8 = 0;
    unk4 = 0;
}

// 0x8020CC14
// Grows the capacity to at least n (by unkC at a time, else to a power of two; exact isn't used)
template <class T>
void Struct_8020CB64<T>::fn_8020CC14(unsigned int n, bool exact) {
    if (unk8 < n) {
        unsigned int cap;
        if (unkC != 0) {
            cap = unkC * (n / unkC + 1);
        } else {
            unsigned int v = n + 1;
            if (lbl_804E5EC4 > v) {
                v = lbl_804E5EC4;
            }
            v--;
            v |= v >> 16;
            v |= v >> 8;
            v |= v >> 4;
            v |= v >> 2;
            v |= v >> 1;
            cap = v + 1;
        }
        T* p = (T*)operator new[](cap * sizeof(T));
        if (unk0 != 0) {
            for (unsigned int i = 0; i < unk4; i++) {
                new (&p[i]) T(unk0[i]);
            }
            operator delete[](unk0);
        }
        unk0 = p;
        unk8 = cap;
    }
}

// 0x8020CD1C
template <class T>
void Struct_8020CB64<T>::fn_8020CD1C(unsigned int n) {
    if (n < unk4) {
        for (unsigned int i = n; i < unk4; i++) {
            unk0[i].~T();
        }
    } else if (n > unk4) {
        if (n > unk8) {
            fn_8020CC14(n, false);
        }
        for (unsigned int i = unk4; i < n; i++) {
            new (&unk0[i]) T;
        }
    }
    unk4 = n;
}

#endif
