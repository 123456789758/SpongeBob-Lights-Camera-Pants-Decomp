#ifndef GAME_MATERIALTABLES_H
#define GAME_MATERIALTABLES_H

// The file name is made up (the original's isn't known).
// The hash tables of the material manager: its entries by material pointer and by name
// (MaterialTables.cpp). The names are made up.

#include "engine/util/SharedString.h"

struct MaterialEntry;

struct MaterialPointerNode {
    /* 0x00 */ unsigned int m_key; // the material's address
    /* 0x04 */ MaterialEntry* m_entry;
    /* 0x08 */ MaterialPointerNode* m_next;
};

// Hash table by material address, each chain in order
class MaterialPointerTable {
public:
    MaterialPointerTable(int a_bucketCount); // a power of two
    ~MaterialPointerTable();
    MaterialEntry** Find(const unsigned int* a_key);
    bool Remove(const unsigned int* a_key);
    // False if the key is already there
    bool Insert(const unsigned int* a_key, MaterialEntry* const* a_entry);
    void Clear();

    /* 0x00 */ MaterialPointerNode** m_buckets;
    /* 0x04 */ unsigned int m_count;
    /* 0x08 */ unsigned int m_bucketCount;
};

struct MaterialNameNode {
    /* 0x00 */ String m_name;
    /* 0x04 */ MaterialEntry* m_entry;
    /* 0x08 */ MaterialNameNode* m_next;
};

// The same by texture name
class MaterialNameTable {
public:
    MaterialNameTable(int a_bucketCount); // a power of two
    ~MaterialNameTable();
    MaterialEntry** Find(const String* a_key);
    bool Remove(const String* a_key);
    bool Insert(const String* a_key, MaterialEntry* const* a_entry);
    void Clear();

    /* 0x00 */ MaterialNameNode** m_buckets;
    /* 0x04 */ unsigned int m_count;
    /* 0x08 */ unsigned int m_bucketCount;
};

#endif
