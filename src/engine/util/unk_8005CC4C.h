#ifndef ENGINE_UNK_8005CC4C_H
#define ENGINE_UNK_8005CC4C_H

#include "engine/util/unk_800A61E8.h"
#include <new>

// The larger of a and b (unk_types.h)
template <class T>
T fn_larger(const T& a, const T& b);

// An array whose entries are constructed and destroyed (unlike Struct_80009A94, it runs their
// constructors and destructors). Placeholder names throughout.
template <class T>
struct Struct_8005CC4C {
    Struct_8005CC4C() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
    }
    ~Struct_8005CC4C() { fn_clear(); }

    // Destroys every entry and frees them
    void fn_clear();
    // Sets the size to n (constructing the new entries)
    void fn_resize(unsigned int n);
    // Grows the capacity to at least n
    void fn_grow(unsigned int n, bool);
    // Makes it a copy of a: the entries it had are destroyed, and new ones constructed from a's
    Struct_8005CC4C& operator=(const Struct_8005CC4C& a);
    T& operator[](unsigned int i) { return unk0[i]; }
    // 0x800A5834
    // Adds an entry at the end
    T* fn_add() {
        if (unk4 >= unk8) {
            fn_grow(unk4 + 1, false);
        }
        return fn_construct(&unk0[unk4++]);
    }
    // Adds an entry made from v at the end
    template <class U>
    void fn_add(const U& v) {
        if (unk4 >= unk8) {
            fn_grow(unk4 + 1, false);
        }
        new (&unk0[unk4]) T(v);
        unk4++;
    }
    // The index of the last v (-1 if none)
    unsigned int fn_find(const T& v) const {
        if (unk4 == 0) {
            return -1;
        }
        unsigned int i = unk4 - 1;
        do {
            if (unk0[i] == v) {
                return i;
            }
        } while (i-- != 0);
        return -1;
    }
    // Takes out the i'th entry, keeping the rest in order (if there is one)
    void fn_eraseOrdered(unsigned int i) {
        if (i < unk4) {
            for (unsigned int j = i + 1; j < unk4; j++) {
                unk0[j - 1] = unk0[j];
            }
            unk4--;
        }
    }

    /* 0x00 */ T* unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
};

// 0x8005CC4C (the first of 7 instances)
template <class T>
void Struct_8005CC4C<T>::fn_clear() {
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

// 0x800A8A54
template <class T>
Struct_8005CC4C<T>& Struct_8005CC4C<T>::operator=(const Struct_8005CC4C<T>& a) {
    for (unsigned int i = 0; i < unk4; i++) {
        unk0[i].~T();
    }
    if (unk8 >= a.unk4) {
        unk4 = a.unk4;
        for (unsigned int i = 0; i < unk4; i++) {
            new (&unk0[i]) T(a.unk0[i]);
        }
        return *this;
    }
    if (unk0 != 0) {
        operator delete[](unk0);
        unk0 = 0;
    }
    unk8 = unk4 = a.unk4;
    if (unk8 != 0) {
        unk0 = (T*)operator new[](unk8 * sizeof(T));
        for (unsigned int i = 0; i < unk4; i++) {
            new (&unk0[i]) T(a.unk0[i]);
        }
    }
    return *this;
}

// 0x8005CDD0 (the first of 7 instances)
template <class T>
void Struct_8005CC4C<T>::fn_grow(unsigned int n, bool) {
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

// 0x8005CCE4, 0x800A8D30, 0x80198944
template <class T>
void Struct_8005CC4C<T>::fn_resize(unsigned int n) {
    if (n < unk4) {
        for (unsigned int i = n; i < unk4; i++) {
            unk0[i].~T();
        }
    } else if (n > unk4) {
        if (n > unk8) {
            fn_grow(n, false);
        }
        for (unsigned int i = unk4; i < n; i++) {
            fn_construct(&unk0[i]);
        }
    }
    unk4 = n;
}

#endif
