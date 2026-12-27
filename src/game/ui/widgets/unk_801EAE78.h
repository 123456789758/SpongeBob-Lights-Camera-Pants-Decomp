#ifndef GAME_UNK_801EAE78_H
#define GAME_UNK_801EAE78_H

#include <string.h>

class Struct_801E8300;

// The growable array a widget keeps its children in (unk_801E8300.cpp has the functions that aren't
// inlined; it grows in unk_801E1008.cpp). The names are made up.

// A widget's growable array of its children
struct Struct_801EAE78 {
    Struct_801EAE78() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
    }

    ~Struct_801EAE78() {
        if (unk0 != 0) {
            operator delete[](unk0);
        }
    }

    // How many there are
    unsigned int fn_count() const { return unk4; }
    Struct_801E8300* operator[](unsigned int i) const { return unk0[i]; }
    void fn_add(Struct_801E8300* w) {
        if (unk4 >= unk8) {
            fn_801E2CA8(unk4 + 1, false);
        }
        unk0[unk4++] = w;
    }
    // The index of the last w (-1 if none)
    unsigned int fn_find(Struct_801E8300* w) const {
        if (unk4 == 0) {
            return -1;
        }
        unsigned int i = unk4 - 1;
        do {
            if (unk0[i] == w) {
                return i;
            }
        } while (i-- != 0);
        return -1;
    }
    // Takes out the i'th entry, keeping the rest in order (if there is one)
    void fn_eraseOrdered(unsigned int i) {
        if (i < unk4) {
            memmove(&unk0[i], &unk0[i + 1], (unk4 - (i + 1)) * sizeof(Struct_801E8300*));
            unk4--;
        }
    }
    // Takes out the last w (false if there is none)
    bool fn_remove(Struct_801E8300* w) {
        unsigned int i = fn_find(w);
        if (i != -1) {
            fn_eraseOrdered(i);
            return true;
        }
        return false;
    }
    void fn_free() {
        if (unk0 != 0) {
            operator delete[](unk0);
            unk0 = 0;
        }
        unk8 = 0;
        unk4 = 0;
    }

    // 0x801EAE78
    // Sets the count
    void fn_801EAE78(unsigned int n) {
        if (n > unk8) {
            fn_801E2CA8(n, false);
        }
        unk4 = n;
    }
    // 0x801EAEC4
    // Empties it
    void fn_801EAEC4() {
        fn_801EAE78(0);
    }
    // 0x801EAF0C
    // The count
    unsigned int fn_801EAF0C() const {
        return unk4;
    }
    // 0x801EAF14
    // The i'th entry
    Struct_801E8300** fn_801EAF14(int i) {
        return &unk0[i];
    }
    // Grows the capacity to at least n (defined in unk_801E1008.cpp)
    void fn_801E2CA8(unsigned int n, bool);

    /* 0x00 */ Struct_801E8300** unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
};

#endif
