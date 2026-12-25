#ifndef ENGINE_UNK_8005CC4C_H
#define ENGINE_UNK_8005CC4C_H

#include <new>

// An array whose entries are constructed and destroyed (unlike Struct_80009A94, it runs their
// constructors and destructors). Placeholder names throughout.
template <class T>
struct Struct_8005CC4C {
    // The capacity a first grow starts from
    static unsigned int lbl_804E55CC;

    Struct_8005CC4C() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
    }
    ~Struct_8005CC4C() { fn_clear(); }

    // Destroys every entry and frees them
    void fn_clear();
    // Grows the capacity to at least n
    void fn_grow(unsigned int n, bool);
    // Sets the size to n (constructing the new entries)
    void fn_resize(unsigned int n);
    // Adds an entry at the end
    T* fn_add() {
        // NON-MATCHING: in the text drawing's out-of-line copy, the original calls the
        // placement-construct helper (fn_800A61E8) where ours constructs in place
        if (unk4 >= unk8) {
            fn_grow(unk4 + 1, false);
        }
        return new (&unk0[unk4++]) T;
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

    T* unk0;
    unsigned int unk4;
    unsigned int unk8;
    unsigned int unkC;
};

template <class T>
unsigned int Struct_8005CC4C<T>::lbl_804E55CC = 2;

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

template <class T>
void Struct_8005CC4C<T>::fn_grow(unsigned int n, bool) {
    if (unk8 < n) {
        unsigned int cap;
        if (unkC != 0) {
            cap = unkC * (n / unkC + 1);
        } else {
            unsigned int v = n + 1;
            if (lbl_804E55CC > v) {
                v = lbl_804E55CC;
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
                unk0[i].~T();
            }
            operator delete[](unk0);
        }
        unk0 = p;
        unk8 = cap;
    }
}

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
            new (&unk0[i]) T;
        }
    }
    unk4 = n;
}

#endif
