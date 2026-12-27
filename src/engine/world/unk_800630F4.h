#ifndef ENGINE_UNK_800630F4_H
#define ENGINE_UNK_800630F4_H

// A name -> number hash table (unk_800630F4.cpp): the bucket count is a power of two, and each
// chain is kept sorted. The world's waypoints are found by name with it. Placeholder names
// throughout.
class Struct_800630F4 {
public:
    struct Entry {
        /* 0x00 */ const char* key;
        /* 0x04 */ int value;
        /* 0x08 */ Entry* next;
    };

    Struct_800630F4(unsigned int size);
    ~Struct_800630F4();
    // The value for key (0 if none)
    int* fn_800631BC(const char* const& key);
    // Adds key (false if it's there already)
    bool fn_80063274(const char* const& key, const int& value);
    // Frees every entry
    void fn_8006336C();

    // The chain key goes in
    Entry** fn_bucket(const char* key) {
        unsigned int h = 0;
        for (const char* p = key; *p != '\0'; p++) {
            h += (h << 5) + *p;
        }
        return &unk0[(unk8 - 1) & h];
    }

    /* 0x00 */ Entry** unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
};

#endif
