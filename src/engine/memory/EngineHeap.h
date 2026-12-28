#ifndef ENGINE_ENGINEHEAP_H
#define ENGINE_ENGINEHEAP_H

// The file name is made up (the original's isn't known).
// The memory manager's functions, two allocators and an archive's table of contents. The names are
// made up; unknown things keep their address names.

#include "engine/util/SharedString.h"
#include <stdint.h>

// Make and free the memory manager (EngineHeap.cpp)
void InitMemory();
void ShutdownMemory();

// MemAlloc's a_flags: blocks of up to 0x1800 bytes come from a pool (without it, only up to 0x200)
enum { MEM_LARGE_POOLS = 1 };

// Allocate from it (a_flags goes on to the manager) and free
void* MemAlloc(int a_size, int a_flags);
void MemFree(void* a_memory);
// Checks the heap
void MemCheck();

// A pool of fixed-size blocks, taken from chunks that it adds as it needs them
class BlockPool {
public:
    struct Chunk {
        /* 0x00 */ Chunk* m_next;
        /* 0x04 */ Chunk* m_prev;
        /* 0x08 */ char* m_memory;
        /* 0x0C */ char* m_free;   // the next free block
        /* 0x10 */ char* m_begin;  // the blocks (32-byte aligned)
        /* 0x14 */ char* m_end;
    };

    BlockPool(int a_blockSize, int a_blocksPerChunk);
    virtual ~BlockPool();
    void FreeChunks();
    // Frees every chunk and starts over
    void Clear();
    // A block
    void* Alloc();
    // a_count blocks in a row (they must fit in one chunk)
    void* AllocArray(int a_count);
    // Starts handing out blocks from the first chunk again
    void Reset();
    // Moves on to the next chunk (adding one if there's none)
    void NextChunk() {
        if (m_currentChunk != 0 && m_currentChunk->m_next != 0) {
            Chunk* chunk = m_currentChunk->m_next;
            chunk->m_free = chunk->m_begin;
            m_currentChunk = chunk;
            return;
        }
        Chunk* chunk = new Chunk;
        chunk->m_memory = new char[m_chunkSize + 35];
        chunk->m_begin = (char*)((uintptr_t)(chunk->m_memory + 35) & ~31);
        chunk->m_end = chunk->m_begin + m_chunkSize;
        chunk->m_free = chunk->m_begin;
        chunk->m_prev = m_currentChunk;
        chunk->m_next = 0;
        if (m_currentChunk != 0) {
            m_currentChunk->m_next = chunk;
        }
        m_currentChunk = chunk;
        if (m_firstChunk == 0) {
            m_firstChunk = m_currentChunk;
        }
    }

    /* 0x04 */ int m_chunkSize;  // in bytes
    /* 0x08 */ int m_blockSize;
    /* 0x0C */ Chunk* m_firstChunk;
    /* 0x10 */ Chunk* m_currentChunk;  // the one blocks come from
};

// An allocator with a pool for each of 28 block sizes (32 bytes, doubling)
class PoolAllocator {
public:
    // One size's pool and its freed blocks
    struct Bucket {
        Bucket(int a_blockSize, int a_blocksPerChunk) : m_pool(a_blockSize, a_blocksPerChunk) {
            m_freeList = 0;
        }
        ~Bucket() {
            m_freeList = 0;
            m_pool.Clear();
        }
        // Puts a block on the freed blocks
        void Free(void* a_block) {
            if (a_block != 0) {
                *(void**)a_block = m_freeList;
                m_freeList = a_block;
            }
        }

        /* 0x00 */ void* m_freeList;
        /* 0x04 */ BlockPool m_pool;
    };

    PoolAllocator();
    ~PoolAllocator();
    void* Alloc(int a_size);
    void Free(void* a_block);
    // Frees every size's pool
    void Clear();

    /* 0x00 */ Bucket* m_buckets[28];
    /* 0x70 */ int m_bytesUsed;
};

// Where a file is in an archive
struct ArchiveEntry {
    /* 0x00 */ int m_offset;  // offset
    /* 0x04 */ int m_size;  // size
};

// A hash table from file names to where they are
class ArchiveDirectory {
public:
    struct Node {
        /* 0x00 */ String m_name;  // the name
        /* 0x04 */ ArchiveEntry m_entry;
        /* 0x0C */ Node* m_next;  // the next in the bucket
    };

    ArchiveDirectory(int a_bucketCount);
    ~ArchiveDirectory();
    // False if the name is there already
    bool Add(const String& a_name, const ArchiveEntry& a_entry);
    // Empties it
    void Clear();
    // Where the file is, NULL if it isn't there (ArchiveFile.cpp)
    ArchiveEntry* Find(const String& a_name);

    /* 0x00 */ Node** m_buckets;  // the buckets
    /* 0x04 */ int m_count;     // the number of files
    /* 0x08 */ int m_bucketCount;     // the number of buckets
};

// An archive
class Archive {
public:
    Archive();
    ~Archive();
    // Reads the archive's table of contents
    bool Load(const char* a_name);

    /* 0x00 */ String m_name;  // the name
    /* 0x04 */ ArchiveDirectory m_directory;
    /* 0x10 */ int m_totalSize;  // the files' total size
};

#endif
