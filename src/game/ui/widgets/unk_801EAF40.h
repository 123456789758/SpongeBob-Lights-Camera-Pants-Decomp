#ifndef GAME_UNK_801EAF40_H
#define GAME_UNK_801EAF40_H

#include <new>

// The growable array a widget's lists of numbers are read into. Its functions that aren't inlined
// are generated in unk_801E8300.cpp. The names are made up.

// A growable array (a widget's parameters as read from its file)
template <class T>
struct Struct_801EAF40 {
    // The least capacity
    static unsigned int lbl_804E5E18;

    Struct_801EAF40() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
    }
    ~Struct_801EAF40() { fn_801EAF40(); }

    void fn_add(T v) {
        if (unk4 >= unk8) {
            fn_801EAFD8(unk4 + 1, false);
        }
        new (unk0 + unk4) T(v);
        unk4++;
    }

    // Frees the entries
    void fn_801EAF40();
    // Grows the capacity to at least n
    void fn_801EAFD8(unsigned int n, bool);

    /* 0x00 */ T* unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
};

template <class T>
unsigned int Struct_801EAF40<T>::lbl_804E5E18 = 2;

// 0x801EAF40
// Frees the entries
template <class T>
void Struct_801EAF40<T>::fn_801EAF40()
{
    if (unk0 != 0) {
        for (unsigned int i = 0; i < unk4; i++) {
        }
        operator delete[](unk0);
        unk0 = 0;
    }
    unk8 = 0;
    unk4 = 0;
}

// 0x801EAFD8
// Grows the capacity to at least n
template <class T>
void Struct_801EAF40<T>::fn_801EAFD8(unsigned int n, bool)
{
    if (unk8 < n) {
        unsigned int capacity;
        if (unkC != 0) {
            capacity = unkC * (n / unkC + 1);
        } else {
            unsigned int v = n + 1;
            if (lbl_804E5E18 > v) {
                v = lbl_804E5E18;
            }
            v--;
            v |= v >> 16;
            v |= v >> 8;
            v |= v >> 4;
            v |= v >> 2;
            v |= v >> 1;
            capacity = v + 1;
        }
        T* p = (T*)operator new[](capacity * sizeof(T));
        if (unk0 != 0) {
            for (unsigned int i = 0; i < unk4; i++) {
                new (&p[i]) T(unk0[i]);
            }
            operator delete[](unk0);
        }
        unk0 = p;
        unk8 = capacity;
    }
}

#endif
