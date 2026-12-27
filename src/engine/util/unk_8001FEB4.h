#ifndef ENGINE_UNK_8001FEB4_H
#define ENGINE_UNK_8001FEB4_H

#include <new>

// The larger of a and b (unk_types.h)
template <class T>
T fn_larger(const T& a, const T& b);

// A growable array of objects: unlike Struct_80009A94, its entries are constructed, copied and
// destroyed
template <class T>
struct Struct_8001FEB4 {
    Struct_8001FEB4() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
    }
    Struct_8001FEB4(const Struct_8001FEB4& a) {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
        *this = a;
    }
    // 0x8002716C
    ~Struct_8001FEB4() { fn_8001FE08(); }

    T& operator[](unsigned int i) { return unk0[i]; }
    // Makes room for one more
    void fn_reserveOne() {
        if (unk4 >= unk8) {
            fn_8001FEB4(unk4 + 1, false);
        }
    }
    // Makes a new entry at p (value-initialized)
    static void fn_construct(T* p) { new (p) T(); }
    // Adds v at the end
    void fn_push(const T& v) {
        fn_reserveOne();
        new (&unk0[unk4]) T(v);
        unk4++;
    }
    // 0x8001FC14
    // Puts v in at i (the ones after it move up)
    void fn_8001FC14(unsigned int i, const T& v) {
        if (i >= unk4) {
            fn_push(v);
        } else {
            fn_reserveOne();
            fn_construct(&unk0[unk4]);
            for (unsigned int j = unk4; j > i; j--) {
                unk0[j] = unk0[j - 1];
            }
            unk0[i] = v;
            unk4++;
        }
    }
    // The index of the last entry equal to v (-1 if none)
    template <class U>
    unsigned int fn_find(const U& v) const {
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
    // Takes the entry at i out, putting the last one in its place
    void fn_removeAt(unsigned int i) {
        if (i < unk4) {
            if (--unk4 != i) {
                unk0[i] = unk0[unk4];
            }
        }
    }
    // Destroys the entries and frees them
    void fn_8001FE08();
    // Copies a's entries
    Struct_8001FEB4& operator=(const Struct_8001FEB4& a);
    // Makes it n long (the new entries value-initialized)
    void fn_800218DC(unsigned int n);
    // Grows the capacity to at least n (by unkC at a time, else to a power of two)
    void fn_8001FEB4(unsigned int n, bool);

    /* 0x00 */ T* unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
};

// 0x800218DC, 0x80026F0C, 0x80256E00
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
            fn_construct(&unk0[i]);
        }
    }
    unk4 = n;
}

// 0x8001FE08, 0x800219C4, 0x80026E74, 0x800C4864, 0x80256D54, 0x80292D20, 0x80292DBC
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

// 0x80292E54
template <class T>
Struct_8001FEB4<T>& Struct_8001FEB4<T>::operator=(const Struct_8001FEB4& a) {
    for (unsigned int i = 0; i < unk4; i++) {
        (&unk0[i])->~T();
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
    unk4 = a.unk4;
    unk8 = a.unk4;
    if (unk8 != 0) {
        unk0 = (T*)operator new[](unk8 * sizeof(T));
        for (unsigned int i = 0; i < unk4; i++) {
            new (&unk0[i]) T(a.unk0[i]);
        }
    }
    return *this;
}

// 0x8001FEB4, 0x80021A58, 0x80026FE8, 0x800C48F8, 0x80256F34, 0x80292FB8, 0x802930CC
template <class T>
void Struct_8001FEB4<T>::fn_8001FEB4(unsigned int n, bool) {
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

#endif
