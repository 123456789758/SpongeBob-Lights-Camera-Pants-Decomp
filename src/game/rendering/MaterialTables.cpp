// The file name is made up (the original's isn't known).
// The hash tables of the material manager: its entries by material pointer and by name. The names
// are made up.
#include "game/rendering/MaterialManager.h"
#include "game/rendering/MaterialTables.h"
#include "engine/files/CodeModule.h"
#include <string.h>

static inline unsigned int HashAddress(const unsigned int& a_key) {
    return a_key >> 3;
}
static inline int CompareAddresses(const unsigned int& a_first, const unsigned int& a_second) {
    return a_first - a_second;
}

// 0x800ACFEC
MaterialNameTable::MaterialNameTable(int a_bucketCount) {
    m_bucketCount = a_bucketCount;
    m_buckets = new MaterialNameNode*[a_bucketCount];
    for (int i = m_bucketCount; i-- != 0;) {
        m_buckets[i] = 0;
    }
    m_count = 0;
}

// 0x800AD05C
MaterialNameTable::~MaterialNameTable() {
    Clear();
    delete[] m_buckets;
}

// 0x800AD0B4
MaterialEntry** MaterialNameTable::Find(const String* a_key) {
    MaterialNameNode** link = &m_buckets[(m_bucketCount - 1) & Hash(a_key->m_chars)];
    for (; *link != 0; link = &(*link)->m_next) {
        int order = strcmp((*link)->m_name.m_chars, a_key->m_chars);
        if (order == 0) {
            return &(*link)->m_entry;
        }
        if (order > 0) {
            return 0;
        }
    }
    return 0;
}

// 0x800AD16C
MaterialPointerTable::MaterialPointerTable(int a_bucketCount) {
    m_bucketCount = a_bucketCount;
    m_buckets = new MaterialPointerNode*[a_bucketCount];
    for (int i = m_bucketCount; i-- != 0;) {
        m_buckets[i] = 0;
    }
    m_count = 0;
}

// 0x800AD1DC
MaterialPointerTable::~MaterialPointerTable() {
    Clear();
    delete[] m_buckets;
}

// 0x800AD234
MaterialEntry** MaterialPointerTable::Find(const unsigned int* a_key) {
    unsigned int hash = HashAddress(*a_key);
    MaterialPointerNode** link = &m_buckets[(m_bucketCount - 1) & hash];
    for (; *link != 0; link = &(*link)->m_next) {
        int order = CompareAddresses((*link)->m_key, *a_key);
        if (order == 0) {
            return &(*link)->m_entry;
        }
        if (order > 0) {
            return 0;
        }
    }
    return 0;
}

// 0x800AD294
bool MaterialPointerTable::Remove(const unsigned int* a_key) {
    unsigned int hash = HashAddress(*a_key);
    MaterialPointerNode** link = &m_buckets[(m_bucketCount - 1) & hash];
    for (; *link != 0; link = &(*link)->m_next) {
        int order = CompareAddresses((*link)->m_key, *a_key);
        if (order == 0) {
            m_count--;
            MaterialPointerNode* node = *link;
            *link = node->m_next;
            MemFree(node);
            return true;
        }
        if (order > 0) {
            return false;
        }
    }
    return false;
}

// 0x800AD328
bool MaterialPointerTable::Insert(const unsigned int* a_key, MaterialEntry* const* a_entry) {
    unsigned int hash = HashAddress(*a_key);
    MaterialPointerNode** link = &m_buckets[(m_bucketCount - 1) & hash];
    for (; *link != 0; link = &(*link)->m_next) {
        int order = CompareAddresses(*a_key, (*link)->m_key);
        if (order == 0) {
            return false;
        }
        if (order < 0) {
            break;
        }
    }
    void* memory = MemAlloc(sizeof(MaterialPointerNode), 0);
    MaterialPointerNode* node = static_cast<MaterialPointerNode*>(memory);
    node->m_key = *a_key;
    node->m_entry = *a_entry;
    node->m_next = *link;
    *link = node;
    m_count++;
    return true;
}

// 0x800AD3FC
void MaterialPointerTable::Clear() {
    for (int i = m_bucketCount; i-- != 0;) {
        MaterialPointerNode* node = m_buckets[i];
        while (node != 0) {
            MaterialPointerNode* next = node->m_next;
            MemFree(node);
            node = next;
        }
        m_buckets[i] = 0;
    }
    m_count = 0;
}

// 0x800AD478
bool MaterialNameTable::Remove(const String* a_key) {
    unsigned int hash = Hash(a_key->m_chars);
    for (MaterialNameNode** link = &m_buckets[(m_bucketCount - 1) & hash]; *link != 0; link = &(*link)->m_next) {
        int order = strcmp((*link)->m_name.m_chars, a_key->m_chars);
        if (order == 0) {
            m_count--;
            MaterialNameNode* node = *link;
            *link = node->m_next;
            node->~MaterialNameNode();
            MemFree(node);
            return true;
        }
        if (order > 0) {
            return false;
        }
    }
    return false;
}

// 0x800AD56C
bool MaterialNameTable::Insert(const String* a_key, MaterialEntry* const* a_entry) {
    unsigned int hash = Hash(a_key->m_chars);
    MaterialNameNode** link;
    for (link = &m_buckets[(m_bucketCount - 1) & hash]; *link != 0; link = &(*link)->m_next) {
        int order = strcmp(a_key->m_chars, (*link)->m_name.m_chars);
        if (order == 0) {
            return false;
        }
        if (order < 0) {
            break;
        }
    }
    MaterialNameNode* node = new (MemAlloc(sizeof(MaterialNameNode), 0)) MaterialNameNode;
    node->m_name = *a_key;
    node->m_entry = *a_entry;
    node->m_next = *link;
    *link = node;
    m_count++;
    return true;
}

// 0x800AD670
void MaterialNameTable::Clear() {
    for (int i = m_bucketCount; i-- != 0;) {
        MaterialNameNode* node = m_buckets[i];
        while (node != 0) {
            MaterialNameNode* next = node->m_next;
            node->~MaterialNameNode();
            MemFree(node);
            node = next;
        }
        m_buckets[i] = 0;
    }
    m_count = 0;
}
