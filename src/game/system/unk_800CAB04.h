#ifndef GAME_UNK_800CAB04_H
#define GAME_UNK_800CAB04_H

#include <new>

// The larger of a and b (unk_types.h)
template <class T>
T fn_larger(const T& a, const T& b);

// A growable array of objects: they're copied when it grows (and with it), and destroyed when it's
// emptied. The engine's Struct_8001FEB4, with the copying it lacks.
template <class T>
struct Struct_800CAB04 {
    Struct_800CAB04() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
    }
    Struct_800CAB04(const Struct_800CAB04& v) {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
        *this = v;
    }
    ~Struct_800CAB04() { fn_800CAB04(); }
    unsigned int fn_count() const { return unk4; }
    // Makes it a copy of v
    Struct_800CAB04& operator=(const Struct_800CAB04& v);

    // Adds an object at the end
    T* fn_add() {
        if (unk4 >= unk8) {
            fn_8010428C(unk4 + 1, false);
        }
        return new (&unk0[unk4++]) T;
    }
    // Destroys the objects and frees the array
    void fn_800CAB04();
    // Grows the capacity to at least n (by unkC at a time, else to a power of two)
    void fn_8010428C(unsigned int n, bool);

    /* 0x00 */ T* unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
};

// 0x800CAB04, 0x800CABD0
template <class T>
void Struct_800CAB04<T>::fn_800CAB04() {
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

// 0x8010428C, 0x801044B8
template <class T>
void Struct_800CAB04<T>::fn_8010428C(unsigned int n, bool) {
    if (unk8 < n) {
        unsigned int cap;
        if (unkC != 0) {
            cap = unkC * (n / unkC + 1);
        } else {
            unsigned int v = fn_larger<unsigned int>(2, n + 1) - 1;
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
                unk0[i].~T();
            }
            operator delete[](unk0);
        }
        unk0 = p;
        unk8 = cap;
    }
}

// 0x8010471C
template <class T>
Struct_800CAB04<T>& Struct_800CAB04<T>::operator=(const Struct_800CAB04& v) {
    for (unsigned int i = 0; i < unk4; i++) {
        unk0[i].~T();
    }
    if (unk8 >= v.unk4) {
        unk4 = v.unk4;
        for (unsigned int i = 0; i < unk4; i++) {
            new (&unk0[i]) T(v.unk0[i]);
        }
        return *this;
    }
    if (unk0 != 0) {
        operator delete[](unk0);
        unk0 = 0;
    }
    unk4 = v.unk4;
    unk8 = v.unk4;
    if (unk8 != 0) {
        unk0 = (T*)operator new[](unk8 * sizeof(T));
        for (unsigned int i = 0; i < unk4; i++) {
            new (&unk0[i]) T(v.unk0[i]);
        }
    }
    return *this;
}

#endif
