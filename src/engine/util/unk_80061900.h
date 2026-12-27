#ifndef ENGINE_UNK_80061900_H
#define ENGINE_UNK_80061900_H

#include "engine/util/unk_8009A140.h"
#include <string.h>

// Objects (T) by name: a chained hash table, each chain (through their unk8) kept sorted.
// Placeholder names throughout.
template <class T>
class Struct_80061900 {
public:
    Struct_80061900(unsigned int size);
    ~Struct_80061900();
    // Adds o (returns the one with its name if there's one already)
    T* fn_800619C4(T* o);
    // Takes o out
    T* fn_80061A94(T* o);
    // The object with the given name (0 if none)
    T* fn_80061B14(const char* const& name);

    /* 0x00 */ T** unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
};

// 0x80061900
template <class T>
Struct_80061900<T>::Struct_80061900(unsigned int size) {
    unk8 = size;
    unk0 = new T*[size];
    for (int i = unk8; i-- != 0;) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

// 0x80061970
template <class T>
Struct_80061900<T>::~Struct_80061900() {
    delete[] unk0;
}

// 0x800619C4
template <class T>
T* Struct_80061900<T>::fn_800619C4(T* o) {
    T** p = &unk0[(unk8 - 1) & fn_hash(o->unk48.unk0)];
    for (; *p != 0; p = &(*p)->unk8) {
        int c = strcmp(o->unk48.unk0, (*p)->unk48.unk0);
        if (c == 0) {
            return *p;
        }
        if (c < 0) {
            break;
        }
    }
    o->unk8 = *p;
    *p = o;
    unk4++;
    return 0;
}

// 0x80061A94
template <class T>
T* Struct_80061900<T>::fn_80061A94(T* o) {
    T** p = &unk0[(unk8 - 1) & fn_hash(o->unk48.unk0)];
    for (; *p != 0; p = &(*p)->unk8) {
        if (o == *p) {
            *p = o->unk8;
            unk4--;
            return o;
        }
    }
    return 0;
}

// 0x80061B14
template <class T>
T* Struct_80061900<T>::fn_80061B14(const char* const& name) {
    for (T* o = unk0[(unk8 - 1) & fn_hash(name)]; o != 0; o = o->unk8) {
        int c = strcmp(o->unk48.unk0, name);
        if (c == 0) {
            return o;
        }
        if (c > 0) {
            return 0;
        }
    }
    return 0;
}

#endif
