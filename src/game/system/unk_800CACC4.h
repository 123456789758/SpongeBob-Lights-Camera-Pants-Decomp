#ifndef GAME_UNK_800CACC4_H
#define GAME_UNK_800CACC4_H

#include "engine/memory/unk_8009597C.h"
#include "engine/util/unk_8009A140.h"
#include <new>
#include <string.h>

// A count of how many times each name was added (unk_800CACC4.cpp), and the table by name that it
// and the level keep their entries in. Placeholder names throughout.

// Room for a T from the engine heap
template <class T>
inline T* fn_alloc() {
    return (T*)fn_800959F4(sizeof(T), 0);
}

// A table by name, as the engine's others (a chained hash table, each chain kept sorted): the
// entries' values are V
template <class V>
class Struct_800CAF40 {
public:
    struct Entry {
        /* 0x00 */ Struct_8009A2A8 unk0;
        /* 0x04 */ V unk4;
        Entry* unkC;
    };

    // Makes an empty table with size chains
    Struct_800CAF40(int size);
    ~Struct_800CAF40();
    // Empties the table
    void fn_clear();
    // The value for a name (0 if there's none)
    V* fn_find(const Struct_8009A2A8& name);
    // Adds a value for a name (false if it has one already)
    bool fn_insert(const Struct_8009A2A8& name, const V& v);

    /* 0x00 */ Entry** unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
};

// Goes through a table's entries, chain by chain
template <class V>
class Struct_800CAF40_Iter {
public:
    typedef typename Struct_800CAF40<V>::Entry Entry;

    Struct_800CAF40_Iter(const Struct_800CAF40<V>& table) : unk0(table), unk8(0) { fn_first(); }
    // Goes to the table's first entry
    void fn_first() {
        unk4 = 0;
        unk8 = 0;
        fn_nextChain();
    }
    bool fn_valid() const { return unk8 != 0; }
    Entry* operator->() const { return unk8; }
    void operator++() {
        if (unk8 != 0) {
            unk8 = unk8->unkC;
        }
        fn_nextChain();
    }
    // Goes on to the next chain that isn't empty, if it's at the end of one
    void fn_nextChain() {
        while (unk8 == 0 && unk4 < unk0.unk8) {
            unk8 = unk0.unk0[unk4++];
        }
    }

    /* 0x00 */ const Struct_800CAF40<V>& unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ Entry* unk8;
};

// The table's functions

// 0x800C274C, 0x800CAF40, 0x800D1738
template <class V>
Struct_800CAF40<V>::Struct_800CAF40(int size) {
    unk8 = size;
    unk0 = new Entry*[size];
    for (int i = unk8; i-- != 0;) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

// 0x800C27BC, 0x800CAFB0, 0x800D17A8
template <class V>
Struct_800CAF40<V>::~Struct_800CAF40() {
    fn_clear();
    delete[] unk0;
}

// 0x800C2814, 0x800CB008, 0x800D1800
template <class V>
V* Struct_800CAF40<V>::fn_find(const Struct_8009A2A8& name) {
    Entry** p = &unk0[(unk8 - 1) & fn_hash(name.unk0)];
    for (; *p != 0; p = &(*p)->unkC) {
        int c = strcmp((*p)->unk0.unk0, name.unk0);
        if (c == 0) {
            return &(*p)->unk4;
        }
        if (c > 0) {
            return 0;
        }
    }
    return 0;
}

// 0x800C28CC, 0x800CB0C0, 0x800D18B8
template <class V>
bool Struct_800CAF40<V>::fn_insert(const Struct_8009A2A8& name, const V& v) {
    Entry** p = &unk0[(unk8 - 1) & fn_hash(name.unk0)];
    for (; *p != 0; p = &(*p)->unkC) {
        int c = strcmp(name.unk0, (*p)->unk0.unk0);
        if (c == 0) {
            return false;
        }
        if (c < 0) {
            break;
        }
    }
    Entry* e = new (fn_alloc<Entry>()) Entry;
    e->unk0 = name;
    e->unk4 = v;
    e->unkC = *p;
    *p = e;
    unk4++;
    return true;
}

// 0x800C2B18, 0x800CB1F8, 0x800D19E0
template <class V>
void Struct_800CAF40<V>::fn_clear() {
    for (int i = unk8; i-- != 0;) {
        Entry* e = unk0[i];
        while (e != 0) {
            Entry* next = e->unkC;
            e->~Entry();
            fn_80095A24(e);
            e = next;
        }
        unk0[i] = 0;
    }
    unk4 = 0;
}

// How many times something was added by name, and whether it...
struct Struct_800CACC4_Value {
    /* 0x00 */ Struct_8009A2A8 unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ bool unk8;
    /* 0x09 */ bool unk9;
};

// A count of how many times each name was added
class Struct_800CACC4 {
public:
    Struct_800CACC4();
    virtual ~Struct_800CACC4();
    // Forgets every name
    void fn_800CAD74();
    // Adds a name (counting it again if it's there)
    bool fn_800CADB0(const Struct_8009A2A8& name);
    // Takes one count off a name (false if it has none)
    bool fn_800CAE7C(const char* name);
    // The count for a name (0 if there's none)
    Struct_800CACC4_Value* fn_800CAEDC(const char* name);

    // How many times it's changed
    /* 0x04 */ int unk4;
    /* 0x08 */ Struct_800CAF40<Struct_800CACC4_Value> unk8;
};

#endif
