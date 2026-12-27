#ifndef ENGINE_UNK_8006907C_H
#define ENGINE_UNK_8006907C_H

#include "engine/util/unk_8009A140.h"
#include <string.h>

// The resources (T) by name: a hash table whose chains go through their unk8, in name order
template <class T>
struct Struct_8006907C {
    Struct_8006907C(int size);
    ~Struct_8006907C();
    // Adds r (returning the one already there, if there is one)
    T* fn_80069140(T* r);
    // Takes r out
    T* fn_80069210(T* r);
    // The one with the given name (0 if none)
    T* fn_80069290(const Struct_8009A2A8& name);

    /* 0x00 */ T** unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ unsigned int unk8;
};

// 0x8006907C
template <class T>
Struct_8006907C<T>::Struct_8006907C(int size) {
    unk8 = size;
    unk0 = new T*[size];
    for (int i = unk8; i-- != 0;) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

// 0x800690EC
template <class T>
Struct_8006907C<T>::~Struct_8006907C() {
    delete[] unk0;
}

// 0x80069140
template <class T>
T* Struct_8006907C<T>::fn_80069140(T* r) {
    T** p;
    for (p = &unk0[fn_hash(r->unk1C.unk0) & (unk8 - 1)]; *p != 0; p = &(*p)->unk8) {
        int c = strcmp(r->unk1C.unk0, (*p)->unk1C.unk0);
        if (c == 0) {
            return *p;
        }
        if (c < 0) {
            break;
        }
    }
    r->unk8 = *p;
    *p = r;
    unk4++;
    return 0;
}

// 0x80069210
template <class T>
T* Struct_8006907C<T>::fn_80069210(T* r) {
    T** p = &unk0[fn_hash(r->unk1C.unk0) & (unk8 - 1)];
    while (*p != 0) {
        if (r == *p) {
            *p = r->unk8;
            unk4--;
            return r;
        }
        p = &(*p)->unk8;
    }
    return 0;
}

// 0x80069290
template <class T>
T* Struct_8006907C<T>::fn_80069290(const Struct_8009A2A8& name) {
    for (T* r = unk0[fn_hash(name.unk0) & (unk8 - 1)]; r != 0; r = r->unk8) {
        int c = strcmp(r->unk1C.unk0, name.unk0);
        if (c == 0) {
            return r;
        }
        if (c > 0) {
            return 0;
        }
    }
    return 0;
}

#endif
