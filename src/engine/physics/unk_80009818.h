#ifndef ENGINE_UNK_80009818_H
#define ENGINE_UNK_80009818_H

#include "engine/physics/unk_80009BD8.h"

// A hash table of entries, keyed (and kept in order within each chain) by their object's address
template <class T>
struct Struct_80009818 {
    Struct_80009818(int size);
    ~Struct_80009818();
    T* fn_800098DC(T* e);
    T* fn_80009948(T* e);
    T* fn_800099A8(Struct_80009DAC* const& key);

    /* 0x00 */ T** unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ unsigned int unk8;
};

// 0x80009818
template <class T>
Struct_80009818<T>::Struct_80009818(int size) {
    unk8 = size;
    unk0 = new T*[size];
    int i = unk8;
    while (i-- != 0) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

// 0x80009888
template <class T>
Struct_80009818<T>::~Struct_80009818() {
    delete[] unk0;
}

// 0x800098DC
// Adds e; if its object is already in, returns that entry instead
template <class T>
T* Struct_80009818<T>::fn_800098DC(T* e) {
    unsigned int key = (unsigned int)e->unkC;
    T* cur;
    T** p = &unk0[(unk8 - 1) & (key >> 2)];
    while ((cur = *p) != 0) {
        int d = key - (unsigned int)cur->unkC;
        if (d == 0) {
            return cur;
        }
        if (d < 0) {
            break;
        }
        p = &cur->Struct_800098DC::unk0;
    }
    e->Struct_800098DC::unk0 = cur;
    *p = e;
    unk4++;
    return 0;
}

// 0x80009948
// Takes e out; returns it, or 0 if it isn't in
template <class T>
T* Struct_80009818<T>::fn_80009948(T* e) {
    T** p = &unk0[(unk8 - 1) & ((unsigned int)e->unkC >> 2)];
    T* cur;
    while ((cur = *p) != 0) {
        if (e == cur) {
            *p = e->Struct_800098DC::unk0;
            unk4--;
            return e;
        }
        p = &cur->Struct_800098DC::unk0;
    }
    return 0;
}

// An object's hash: its address without the two low bits
inline unsigned int fn_hash(const Struct_80009DAC* p) {
    return (unsigned int)p >> 2;
}

// 0x800099A8
// The entry for object key, or 0
template <class T>
T* Struct_80009818<T>::fn_800099A8(Struct_80009DAC* const& key) {
    T* cur = unk0[(unk8 - 1) & fn_hash(key)];
    while (cur != 0) {
        int d = (unsigned int)cur->unkC - (unsigned int)key;
        if (d == 0) {
            return cur;
        }
        if (d > 0) {
            return 0;
        }
        cur = cur->Struct_800098DC::unk0;
    }
    return 0;
}

#endif
