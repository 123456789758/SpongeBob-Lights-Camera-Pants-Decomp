// The file name is made up (the original's isn't known).
// A pool of fixed-size blocks, handed out from a list of 32-byte aligned chunks that it adds to
// when it runs out. The names are made up; unknown things keep their address names.
#include "engine/memory/EngineHeap.h"

// 0x80095A70
BlockPool::BlockPool(int a_blockSize, int a_blocksPerChunk) {
    m_chunkSize = a_blocksPerChunk * a_blockSize;
    m_blockSize = a_blockSize;
    m_firstChunk = 0;
    m_currentChunk = 0;
}

// 0x80095A98
BlockPool::~BlockPool() {
    FreeChunks();
}

// 0x80095AF4
void BlockPool::FreeChunks() {
    if (m_firstChunk != 0) {
        Chunk* chunk = m_firstChunk;
        while (chunk != 0) {
            Chunk* current = chunk;
            chunk = chunk->m_next;
            delete[] current->m_memory;
            delete current;
        }
    }
}

// 0x80095B54
void BlockPool::Clear() {
    FreeChunks();
    m_firstChunk = 0;
    m_currentChunk = 0;
}

// 0x80095BC8
void* BlockPool::Alloc() {
    if (m_firstChunk == 0) {
        NextChunk();
    }
    if (m_currentChunk->m_free + m_blockSize > m_currentChunk->m_end) {
        NextChunk();
    }
    void* block = m_currentChunk->m_free;
    m_currentChunk->m_free += m_blockSize;
    return block;
}

// 0x80095D78
void* BlockPool::AllocArray(int a_count) {
    if (m_firstChunk == 0) {
        NextChunk();
    }
    int size = a_count * m_blockSize;
#if AVOID_UB
    // more than a chunk holds would run past its end
    if (size > m_chunkSize) {
        return 0;
    }
#endif
    if (m_currentChunk->m_free + size > m_currentChunk->m_end) {
        NextChunk();
    }
    void* blocks = m_currentChunk->m_free;
    m_currentChunk->m_free += size;
    return blocks;
}

// 0x80095F34
void BlockPool::Reset() {
    m_currentChunk = m_firstChunk;
    if (m_currentChunk != 0) {
        m_currentChunk->m_free = m_currentChunk->m_begin;
    }
}
