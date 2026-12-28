#ifndef ENGINE_NAMETABLE_H
#define ENGINE_NAMETABLE_H

// The file name is made up (the original's isn't known).
// A hash table from names to numbers, used to find the world's waypoints. The bucket count is a
// power of two and each chain is kept sorted. The names are made up.
class NameTable {
public:
    struct Entry {
        /* 0x00 */ const char* m_key;
        /* 0x04 */ int m_value;
        /* 0x08 */ Entry* m_next;
    };

    NameTable(unsigned int a_size);
    ~NameTable();
    int* Find(const char* const& a_key);  // the value (NULL if none)
    // Adds a key (false if it's there already)
    bool Add(const char* const& a_key, const int& a_value);
    void Clear();

    // The chain a key goes in
    Entry** Bucket(const char* a_key) {
        unsigned int hash = 0;
        for (const char* cursor = a_key; *cursor != '\0'; cursor++) {
            hash += (hash << 5) + *cursor;
        }
        return &m_buckets[(m_size - 1) & hash];
    }

    /* 0x00 */ Entry** m_buckets;
    /* 0x04 */ unsigned int m_count;
    /* 0x08 */ unsigned int m_size;
};

#endif
