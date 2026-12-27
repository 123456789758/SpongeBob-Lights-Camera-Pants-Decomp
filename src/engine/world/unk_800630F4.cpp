// The file name is made up (the original's isn't known).
// A hash table from names to numbers (the world's waypoints are found by name with it): the
// bucket count is a power of two, and each chain is kept sorted. The names are made up.
#include "engine/world/unk_800630F4.h"
#include "engine/memory/unk_8009597C.h"
#include <string.h>

// 0x800630F4
Struct_800630F4::Struct_800630F4(unsigned int size) {
    unk8 = size;
    unk0 = new Entry*[size];
    for (int i = unk8; i-- != 0;) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

// 0x80063164
Struct_800630F4::~Struct_800630F4() {
    fn_8006336C();
    delete[] unk0;
}

// 0x800631BC
int* Struct_800630F4::fn_800631BC(const char* const& key) {
    Entry** p = fn_bucket(key);
    while (*p != 0) {
        int c = strcmp((*p)->key, key);
        if (c == 0) {
            return &(*p)->value;
        }
        if (c > 0) {
            return 0;
        }
        p = &(*p)->next;
    }
    return 0;
}

// 0x80063274
bool Struct_800630F4::fn_80063274(const char* const& key, const int& value) {
    Entry** p = fn_bucket(key);
    for (; *p != 0; p = &(*p)->next) {
        int c = strcmp(key, (*p)->key);
        if (c == 0) {
            return false;
        }
        if (c < 0) {
            break;
        }
    }
    Entry* e = (Entry*)fn_800959F4(sizeof(Entry), 0);
    e->key = key;
    e->value = value;
    e->next = *p;
    *p = e;
    unk4++;
    return true;
}

// 0x8006336C
void Struct_800630F4::fn_8006336C() {
    for (int i = unk8; i-- != 0;) {
        Entry* e = unk0[i];
        while (e != 0) {
            Entry* next = e->next;
            fn_80095A24(e);
            e = next;
        }
        unk0[i] = 0;
    }
    unk4 = 0;
}
