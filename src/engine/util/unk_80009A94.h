#ifndef ENGINE_UNK_80009A94_H
#define ENGINE_UNK_80009A94_H

#include <cstdlib>
#include <cstring>
#include <new>

// A growable array. Named after its first copies of code (unk_80008514.cpp); unk_8000C478.cpp has
// the copies for several other element types. It holds raw memory: entries are copied in and out
// with memcpy and never constructed or destroyed.
template <class T>
struct Struct_80009A94 {
    // 0x80198C64, 0x801D276C, 0x8020F9C8, 0x80237CA8, 0x80237D1C, 0x80256D18
    Struct_80009A94() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
    }
    // A copy of a's entries (its grow step isn't copied)
    Struct_80009A94(const Struct_80009A94& a) {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
        fn_resize(a.unk4);
        memcpy(unk0, a.unk0, unk4 * sizeof(T));
    }
    // 0x80011798 (the first of 16 instances)
    ~Struct_80009A94() {
        if (unk0 != 0) {
            operator delete[](unk0);
        }
    }

    T& operator[](unsigned int i) { return unk0[i]; }
    const T& operator[](unsigned int i) const { return unk0[i]; }
    unsigned int fn_count() const { return unk4; }

    // 0x80009A94, 0x800614BC
    void fn_80009A94(const T& v) {
        if (unk4 >= unk8) {
            fn_80009B00(unk4 + 1, false);
        }
        unk0[unk4++] = v;
    }
    // 0x80061528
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
    // 0x800613EC
    // Adds v at the end (false if it's there already)
    bool fn_800613EC(const T& v) {
        if (fn_find(v) == -1) {
            fn_80009A94(v);
            return true;
        }
        return false;
    }
    // Takes out the i'th entry (the last one takes its place)
    void fn_erase(unsigned int i) {
        if (--unk4 != i) {
            unk0[i] = unk0[unk4];
        }
    }
    // Takes out the last v (if there is one)
    void fn_remove(const T& v) {
        unsigned int i = fn_find(v);
        if (i == -1) {
            return;
        }
        if (i < unk4) {
            fn_erase(i);
        }
    }
    // Frees the entries
    void fn_clear() {
        if (unk0 != 0) {
            operator delete[](unk0);
            unk0 = 0;
        }
        unk8 = 0;
        unk4 = 0;
    }
    // Takes out the i'th entry (if there is one)
    void fn_removeAt(unsigned int i) {
        if (i < unk4) {
            fn_erase(i);
        }
    }
    // Takes out the i'th entry, keeping the rest in order (if there is one)
    void fn_eraseOrdered(unsigned int i) {
        if (i < unk4) {
            memmove(&unk0[i], &unk0[i + 1], (unk4 - (i + 1)) * sizeof(T));
            unk4--;
        }
    }
    void fn_resize(unsigned int n) {
        if (n > unk8) {
            fn_80009B00(n, false);
        }
        unk4 = n;
    }
    // Adds an entry at the end (for the caller to fill in)
    T& fn_add() {
        if (unk4 >= unk8) {
            fn_80009B00(unk4 + 1, false);
        }
        T* first = unk0;
        unsigned int i = unk4++;
        return first[i];
    }
    // Puts v in at i (at the end if i is past it)
    void fn_insert(unsigned int i, const T& v) {
        if (i >= unk4) {
            fn_80009A94(v);
            return;
        }
        if (unk4 >= unk8) {
            fn_80009B00(unk4 + 1, false);
        }
        memmove(&unk0[i + 1], &unk0[i], (unk4 - i) * sizeof(T));
        unk0[i] = v;
        unk4++;
    }

    // Grows the capacity to at least n (by unkC at a time, else to a power of two)
    void fn_80009B00(unsigned int n, bool);

    /* 0x00 */ T* unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
};

// The larger of a and b
template <class T>
inline T fn_larger(const T& a, const T& b) {
    return a > b ? a : b;
}

// 0x80052070
// Adds p at the end of a
template <class T>
inline void fn_80052070(Struct_80009A94<T>& a, const T& p) {
    a.fn_80009A94(p);
}

// 0x80051F7C
// Takes out of a the entries that are in b
template <class T>
inline Struct_80009A94<T>& fn_80051F7C(Struct_80009A94<T>& a, const Struct_80009A94<T>& b) {
    for (unsigned int i = 0; i < b.unk4; i++) {
        unsigned int j = a.fn_find(b.unk0[i]);
        if (j != -1) {
            a.fn_eraseOrdered(j);
        }
    }
    return a;
}

// 0x80009B00 (the first of 102 instances)
template <class T>
void Struct_80009A94<T>::fn_80009B00(unsigned int n, bool) {
    if (unk8 < n) {
        unsigned int cap;
        if (unkC != 0) {
            cap = unkC * (n / unkC + 1);
        } else {
            unsigned int v = fn_larger<unsigned int>(4, n + 1) - 1;
            v |= v >> 16;
            v |= v >> 8;
            v |= v >> 4;
            v |= v >> 2;
            v |= v >> 1;
            cap = v + 1;
        }
        T* p = (T*)operator new[](cap * sizeof(T));
        if (unk0 != 0) {
            memcpy(p, unk0, unk4 * sizeof(T));
            operator delete[](unk0);
        }
        unk0 = p;
        unk8 = cap;
    }
}

#endif
