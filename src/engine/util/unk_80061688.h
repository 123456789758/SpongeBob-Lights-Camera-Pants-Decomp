#ifndef ENGINE_UNK_80061688_H
#define ENGINE_UNK_80061688_H

#include "engine/memory/unk_8009597C.h"

class Struct_8002CE84;

// Values by address (a chained hash table, each chain kept sorted by address). Placeholder names
// throughout.
template <class K, class V>
class Struct_80061688 {
public:
    struct Entry {
        /* 0x00 */ K unk0;
        /* 0x04 */ V unk4;
        /* 0x08 */ Entry* unk8;
    };

    Struct_80061688(unsigned int size);
    ~Struct_80061688();
    // The value for key (0 if none)
    V* fn_80061750(const K& key);
    // Adds key (false if it's there already)
    bool fn_800617B0(const K& key, const V& value);
    // Frees every entry
    void fn_80061884();

    /* 0x00 */ Entry** unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
};

inline unsigned int fn_hash(Struct_8002CE84* k) {
    return (unsigned int)k >> 3;
}

// 0x80061688
template <class K, class V>
Struct_80061688<K, V>::Struct_80061688(unsigned int size) {
    unk8 = size;
    unk0 = new Entry*[size];
    for (int i = unk8; i-- != 0;) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

// 0x800616F8
template <class K, class V>
Struct_80061688<K, V>::~Struct_80061688() {
    fn_80061884();
    delete[] unk0;
}

// 0x80061750
template <class K, class V>
V* Struct_80061688<K, V>::fn_80061750(const K& key) {
    Entry** p = &unk0[(unk8 - 1) & fn_hash(key)];
    while (*p != 0) {
        Entry* e = *p;
        int diff = (unsigned int)e->unk0 - (unsigned int)key;
        if (diff == 0) {
            return &e->unk4;
        }
        if (diff > 0) {
            return 0;
        }
        p = &e->unk8;
    }
    return 0;
}

// 0x800617B0
template <class K, class V>
bool Struct_80061688<K, V>::fn_800617B0(const K& key, const V& value) {
    Entry** p = &unk0[(unk8 - 1) & fn_hash(key)];
    while (*p != 0) {
        Entry* e = *p;
        int diff = (unsigned int)key - (unsigned int)e->unk0;
        if (diff == 0) {
            return false;
        }
        if (diff < 0) {
            break;
        }
        p = &e->unk8;
    }
    void* mem = fn_800959F4(sizeof(Entry), 0);
    Entry* e = (Entry*)mem;
    e->unk0 = key;
    e->unk4 = value;
    e->unk8 = *p;
    *p = e;
    unk4++;
    return true;
}

// 0x80061884
template <class K, class V>
void Struct_80061688<K, V>::fn_80061884() {
    for (int i = unk8; i-- != 0;) {
        Entry* e = unk0[i];
        while (e != 0) {
            Entry* next = e->unk8;
            fn_80095A24(e);
            e = next;
        }
        unk0[i] = 0;
    }
    unk4 = 0;
}

#endif
