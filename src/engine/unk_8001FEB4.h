#ifndef ENGINE_UNK_8001FEB4_H
#define ENGINE_UNK_8001FEB4_H

#include <new>

// A growable array of objects: unlike Struct_80009A94, its entries are constructed, copied and
// destroyed
template <class T>
struct Struct_8001FEB4 {
    // The capacity a first grow starts from
    static unsigned int lbl_804E5450;

    Struct_8001FEB4() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
    }
    ~Struct_8001FEB4() { fn_8001FE08(); }

    // Makes room for one more
    void fn_reserveOne() {
        if (unk4 >= unk8) {
            fn_8001FEB4(unk4 + 1, false);
        }
    }
    // Adds v at the end
    void fn_push(const T& v) {
        fn_reserveOne();
        new (&unk0[unk4]) T(v);
        unk4++;
    }
    // Puts v in at i (the ones after it move up)
    void fn_8001FC14(unsigned int i, const T& v);
    // Makes it n long (the new entries value-initialized)
    void fn_800218DC(unsigned int n);
    // Destroys the entries and frees them
    void fn_8001FE08();
    // Grows the capacity to at least n (by unkC at a time, else to a power of two)
    void fn_8001FEB4(unsigned int n, bool);

    T* unk0;
    unsigned int unk4;
    unsigned int unk8;
    unsigned int unkC;
};

template <class T>
unsigned int Struct_8001FEB4<T>::lbl_804E5450 = 2;

template <class T>
void Struct_8001FEB4<T>::fn_8001FC14(unsigned int i, const T& v) {
    // NON-MATCHING: the grow is inlined here (twice); the original calls it
    if (i >= unk4) {
        fn_push(v);
    } else {
        fn_reserveOne();
        new (&unk0[unk4]) T;
        for (unsigned int j = unk4; j > i; j--) {
            unk0[j] = unk0[j - 1];
        }
        unk0[i] = v;
        unk4++;
    }
}

template <class T>
void Struct_8001FEB4<T>::fn_800218DC(unsigned int n) {
    if (n < unk4) {
        for (unsigned int i = n; i < unk4; i++) {
            unk0[i].~T();
        }
    } else if (n > unk4) {
        if (n > unk8) {
            fn_8001FEB4(n, false);
        }
        for (unsigned int i = unk4; i < n; i++) {
            new (&unk0[i]) T();
        }
    }
    unk4 = n;
}

template <class T>
void Struct_8001FEB4<T>::fn_8001FE08() {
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
void Struct_8001FEB4<T>::fn_8001FEB4(unsigned int n, bool) {
    if (unk8 < n) {
        unsigned int cap;
        if (unkC != 0) {
            cap = unkC * (n / unkC + 1);
        } else {
            unsigned int v = n + 1;
            if (lbl_804E5450 > v) {
                v = lbl_804E5450;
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

#endif
