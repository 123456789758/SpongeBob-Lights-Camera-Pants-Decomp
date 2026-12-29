// The file name is made up (the original's isn't known).
// An allocator with a pool for each of 28 block sizes (32 bytes, doubling) and a list of each
// size's freed blocks. The word before a block points to its size's slot. The names are made up;
// unknown things keep their address names.
#include "engine/memory/EngineHeap.h"
#include "engine/macros.h"

// 0x80095F54
PoolAllocator::PoolAllocator() {
    for (int i = 0; i < ARRAY_SIZE(m_buckets); i++) {
        m_buckets[i] = 0;
    }
    m_bytesUsed = 0;
}

// 0x80095FD0
PoolAllocator::~PoolAllocator() {
    Clear();
}

// 0x80096020
void* PoolAllocator::Alloc(int a_size) {
    Bucket** slot;
    unsigned int needed = a_size + 4;  // with the word before the next block
    int sizeClass;
    unsigned int blockSize = 32;
    for (sizeClass = 0; sizeClass < ARRAY_SIZE(m_buckets); sizeClass++) {
        if (needed <= blockSize) {
            break;
        }
        blockSize <<= 1;
    }
#if AVOID_UB
    // a size that no class holds would go past the last bucket
    if (sizeClass == ARRAY_SIZE(m_buckets)) {
        return 0;
    }
#endif
    m_bytesUsed += blockSize;
    slot = &m_buckets[sizeClass];
    if (*slot == 0) {
        unsigned int count = 256 >> (sizeClass >> 1);
        if (count < 4) {
            count = 4;
        }
        *slot = new Bucket(blockSize, count);
    }
    Bucket* bucket = *slot;
    void** block = (void**)bucket->m_freeList;
    if (block != 0) {
        bucket->m_freeList = *block;
    } else {
        block = (void**)bucket->m_pool.Alloc();
    }
    block[-1] = slot;
    return block;
}

// 0x80096170
void PoolAllocator::Free(void* a_block) {
    if (a_block != 0) {
        Bucket** slot = ((Bucket***)a_block)[-1];
        (*slot)->Free(a_block);
        //! @bug: allocating adds 32 << size, so this leaves half of it counted. Nothing reads the count
#if FIX_BUGS
        m_bytesUsed -= 32 << (slot - m_buckets);
#else
        m_bytesUsed -= 16 << (slot - m_buckets);
#endif
    }
}

// 0x800961B4
void PoolAllocator::Clear() {
    Bucket* bucket;
    int i;
    for (i = 0; i < ARRAY_SIZE(m_buckets); i++) {
        bucket = m_buckets[i];
        if (bucket != 0) {
            delete bucket;
            m_buckets[i] = 0;
        }
    }
    m_bytesUsed = 0;
}
