// Not in the original game: only linked with FASTER_LOADING.
// A read from the disc is first copied to the sound memory as it is. A thread then packs it in small
// pieces, and when it's read again, the pieces are copied back and unpacked in the copies' callback.
#include "engine/files/DiscCache.h"
#include "engine/macros.h"
#include <string.h>

DiscCache g_discCache;

enum {
    PIECE_SIZE = 0x2000,                             // a piece's size before packing
    MAX_PACKED_SIZE = PIECE_SIZE + PIECE_SIZE / 64,  // if nothing repeats
    COPY_ALIGNMENT = 32,                             // of copies to and from the sound memory
    READ_PRIORITY = 2                                // the game's for its files
};

// What the packing thread packs from and to, and its stack
static unsigned char s_packInput[PIECE_SIZE] ATTRIBUTE_ALIGN(32);
static unsigned char s_packOutput[MAX_PACKED_SIZE] ATTRIBUTE_ALIGN(32);
static unsigned char s_packStack[0x2000] ATTRIBUTE_ALIGN(32);
// The packed piece being read
static unsigned char s_readPiece[MAX_PACKED_SIZE] ATTRIBUTE_ALIGN(32);

// The packed data is made of sequences: a byte with two counts, new bytes, and how far back to repeat
// earlier ones from (2 bytes). The high count is of the new bytes, the low one of the repeated bytes less
// MIN_REPEAT. A count of MAX_COUNT goes on in the bytes after it, up to one below 255. The last sequence
// can end after its new bytes.
enum {
    MIN_REPEAT = 4,
    MAX_COUNT = 15,
    LAST_REPEAT = 12,  // no repeat starts in a piece's last bytes
    HASH_BITS = 11
};

// Where four bytes with the same hash were last seen
static unsigned short s_lastSeen[1 << HASH_BITS];

static inline unsigned int ReadFourBytes(const unsigned char* a_data) {
    return *(const unsigned int*)a_data;
}

// The rest of a count
static inline unsigned char* WriteCount(unsigned char* a_out, int a_count) {
    if (a_count >= MAX_COUNT) {
        a_count -= MAX_COUNT;
        while (a_count >= 255) {
            *a_out++ = 255;
            a_count -= 255;
        }
        *a_out++ = a_count;
    }
    return a_out;
}

static inline const unsigned char* ReadCount(const unsigned char* a_in, int* a_count) {
    if (*a_count == MAX_COUNT) {
        int more;
        do {
            more = *a_in++;
            *a_count += more;
        } while (more == 255);
    }
    return a_in;
}

static inline int Smaller(int a_first, int a_second) {
    return a_first < a_second ? a_first : a_second;
}

// Packs a_size bytes (PIECE_SIZE at most), and returns the packed size
static int Pack(const unsigned char* a_in, int a_size, unsigned char* a_out) {
    unsigned char* out = a_out;
    int newStart = 0;
    int position = 1;
    while (true) {
        // Look for a repeat, in bigger steps the longer there is none
        int from = 0;
        while (position < a_size - LAST_REPEAT) {
            unsigned int bytes = ReadFourBytes(a_in + position);
            unsigned short* seen = &s_lastSeen[bytes * 0x9E3779B1 >> (32 - HASH_BITS)];
            from = *seen;
            *seen = position;
            // It can also be from an earlier piece
            if (from < position && ReadFourBytes(a_in + from) == bytes) {
                break;
            }
            position += 1 + ((position - newStart) >> 6);
        }
        bool isLast = position >= a_size - LAST_REPEAT;
        if (isLast) {
            position = a_size;
        }
        int newCount = position - newStart;
        unsigned char* counts = out++;
        *counts = Smaller(newCount, MAX_COUNT) << 4;
        out = WriteCount(out, newCount);
        memcpy(out, a_in + newStart, newCount);
        out += newCount;
        if (isLast) {
            return out - a_out;
        }
        int distance = position - from;
        *out++ = distance >> 8;
        *out++ = distance;
        newStart = position;
        position += MIN_REPEAT;
        while (position < a_size && a_in[position] == a_in[position - distance]) {
            position++;
        }
        int repeatCount = position - newStart - MIN_REPEAT;
        *counts |= Smaller(repeatCount, MAX_COUNT);
        out = WriteCount(out, repeatCount);
        newStart = position;
    }
}

// Unpacks a_size bytes
static void Unpack(const unsigned char* a_in, unsigned char* a_out, int a_size) {
    unsigned char* end = a_out + a_size;
    while (true) {
        int counts = *a_in++;
        int count = counts >> 4;
        a_in = ReadCount(a_in, &count);
        for (; count > 0; count--) {
            *a_out++ = *a_in++;
        }
        if (a_out >= end) {
            return;
        }
        const unsigned char* from = a_out - (a_in[0] << 8 | a_in[1]);
        count = counts & MAX_COUNT;
        a_in = ReadCount(a_in + 2, &count);
        for (count += MIN_REPEAT; count > 0; count--) {
            *a_out++ = *from++;
        }
        if (a_out >= end) {
            return;
        }
    }
}

DiscCache::Area DiscCache::GetArea(const char* a_archive) {
    // mg_1000 is the menus' archive
    static const char* const s_sharedArchives[] = {"boot.pak", "common.pak", "mg_1000.pak"};
    const char* name = a_archive;
    for (const char* cursor = a_archive; *cursor != '\0'; cursor++) {
        if (*cursor == '\\' || *cursor == '/') {
            name = cursor + 1;
        }
    }
    for (int i = 0; i < ARRAY_SIZE(s_sharedArchives); i++) {
        if (stricmp(name, s_sharedArchives[i]) == 0) {
            return AREA_SHARED;
        }
    }
    return AREA_LEVEL;
}

void DiscCache::Start() {
    if (!m_isThreadCreated) {
        m_isThreadCreated = true;
        m_waitingNext = WAITING_START;
        m_sharedNext = SHARED_START;
        m_levelNext = LEVEL_START;
        OSInitThreadQueue(&m_threadQueue);
        // The main thread's priority: with a lower one it would never run during a load
        OSCreateThread(&m_thread, PackThread, 0, s_packStack + sizeof(s_packStack), sizeof(s_packStack),
                       OSGetThreadPriority(OSGetCurrentThread()), 1);
        OSResumeThread(&m_thread);
    }
    BOOL level = OSDisableInterrupts();
    m_isRunning = true;
    m_isKeepingReads = true;
    OSWakeupThread(&m_threadQueue);
    OSRestoreInterrupts(level);
}

void DiscCache::Stop() {
    BOOL level = OSDisableInterrupts();
    m_isRunning = false;
    while (m_file != 0 || m_isPackCopying) {
        OSSleepThread(&m_threadQueue);
    }
    OSRestoreInterrupts(level);
}

DiscCache::Entry* DiscCache::FindEntry(u32 a_discPos, int a_size) {
    for (int i = 0; i < m_sharedCount; i++) {
        Entry* entry = &m_sharedEntries[i];
        if (entry->m_discPos == a_discPos && entry->m_size == a_size) {
            return entry;
        }
    }
    for (int i = 0; i < ARRAY_SIZE(m_levelEntries); i++) {
        Entry* entry = &m_levelEntries[i];
        if (entry->m_discPos == a_discPos && entry->m_size == a_size) {
            return entry;
        }
    }
    return 0;
}

// Can be called with interrupts off (from the last read's callback)
bool DiscCache::Read(DiscFile* a_file, char* a_buffer, int a_size, int a_offset, DVDCallback a_callback) {
    BOOL level = OSDisableInterrupts();
    if (!m_isRunning || m_file != 0 || a_file->m_cacheArea == AREA_NONE || a_size <= 0 ||
        a_size % COPY_ALIGNMENT != 0 || (u32)a_buffer % COPY_ALIGNMENT != 0) {
        OSRestoreInterrupts(level);
        return DVDReadAsyncPrio(a_file, a_buffer, a_size, a_offset, a_callback, READ_PRIORITY) != FALSE;
    }
    m_file = a_file;
    m_buffer = a_buffer;
    m_size = a_size;
    m_discPos = a_file->startAddr + a_offset;
    m_callback = a_callback;
    bool isStarted = true;
    Entry* entry = FindEntry(m_discPos, m_size);
    if (entry != 0) {
        m_isUnpacking = true;
        m_unpackedSize = 0;
        m_piece = entry->m_firstPiece;
        ReadNextPiece();
    } else if (!DVDReadAsyncPrio(a_file, a_buffer, a_size, a_offset, OnDiscReadDone, READ_PRIORITY)) {
        m_file = 0;
        isStarted = false;
    }
    OSRestoreInterrupts(level);
    return isStarted;
}

void DiscCache::WaitForFile(DiscFile* a_file) {
    BOOL level = OSDisableInterrupts();
    while (m_file == a_file) {
        OSSleepThread(&m_threadQueue);
    }
    OSRestoreInterrupts(level);
}

// The callbacks run with interrupts off

void DiscCache::FinishRead(s32 a_result) {
    DiscFile* file = m_file;
    m_file = 0;
    m_isUnpacking = false;
    OSWakeupThread(&m_threadQueue);
    // This can start the next read
    m_callback(a_result, file);
}

void DiscCache::ReadNextPiece() {
    DCInvalidateRange(s_readPiece, m_piece.m_size);
    ARQPostRequest(&m_readRequest, 0, ARQ_TYPE_ARAM_TO_MRAM, ARQ_PRIORITY_HIGH, m_piece.m_address, (u32)s_readPiece,
                   m_piece.m_size, OnPieceReadDone);
}

void DiscCache::OnPieceReadDone(u32 a_request) {
    DiscCache& cache = g_discCache;
    char* dest = cache.m_buffer + cache.m_unpackedSize;
    int size = Smaller(cache.m_size - cache.m_unpackedSize, PIECE_SIZE);
    cache.m_piece = *(const Piece*)s_readPiece;
    Unpack(s_readPiece + sizeof(Piece), (unsigned char*)dest, size);
    // As after a read from the disc, the data is in memory
    DCStoreRange(dest, size);
    cache.m_unpackedSize += size;
    if (cache.m_unpackedSize < cache.m_size) {
        cache.ReadNextPiece();
    } else {
        cache.FinishRead(cache.m_size);
    }
}

// Keeps what was read, if it all was and there's room for it. The read is only over after the copy, as
// its buffer is then used again
void DiscCache::OnDiscReadDone(s32 a_result, DVDFileInfo* a_file) {
    DiscCache& cache = g_discCache;
    u32 address = cache.m_waitingNext;
    int takenSize = cache.m_size;
    if (address + cache.m_size > WAITING_END) {
        takenSize += WAITING_END - address;
        address = WAITING_START;
    }
    if (a_result != cache.m_size || !cache.m_isRunning || !cache.m_isKeepingReads || cache.m_jobCount == MAX_JOBS ||
        cache.m_waitingSize + takenSize > WAITING_END - WAITING_START) {
        cache.FinishRead(a_result);
        return;
    }
    Job* job = &cache.m_jobs[(cache.m_firstJob + cache.m_jobCount) % MAX_JOBS];
    job->m_discPos = cache.m_discPos;
    job->m_size = cache.m_size;
    job->m_address = address;
    job->m_takenSize = takenSize;
    job->m_area = (Area)cache.m_file->m_cacheArea;
    ARQPostRequest(&cache.m_readRequest, 0, ARQ_TYPE_MRAM_TO_ARAM, ARQ_PRIORITY_HIGH, (u32)cache.m_buffer, address,
                   cache.m_size, OnWaitingCopyDone);
}

void DiscCache::OnWaitingCopyDone(u32 a_request) {
    DiscCache& cache = g_discCache;
    const Job* job = &cache.m_jobs[(cache.m_firstJob + cache.m_jobCount) % MAX_JOBS];
    cache.m_waitingNext = job->m_address + job->m_size;
    cache.m_waitingSize += job->m_takenSize;
    cache.m_jobCount++;
    cache.FinishRead(cache.m_size);
}

void* DiscCache::PackThread(void* a_unused) {
    DiscCache& cache = g_discCache;
    while (true) {
        BOOL level = OSDisableInterrupts();
        while (cache.m_jobCount == 0) {
            OSSleepThread(&cache.m_threadQueue);
        }
        OSRestoreInterrupts(level);
        const Job* job = &cache.m_jobs[cache.m_firstJob];
        // It can have been read twice before it was packed
        if (cache.FindEntry(job->m_discPos, job->m_size) == 0) {
            if (job->m_area != AREA_SHARED || !cache.PackJob(job, AREA_SHARED)) {
                cache.PackJob(job, AREA_LEVEL);
            }
        }
        level = OSDisableInterrupts();
        cache.m_waitingSize -= job->m_takenSize;
        cache.m_firstJob = (cache.m_firstJob + 1) % MAX_JOBS;
        cache.m_jobCount--;
        OSRestoreInterrupts(level);
    }
}

// Packs a read's pieces into an area (false if the shared one is full)
bool DiscCache::PackJob(const Job* a_job, Area a_area) {
    if (a_area == AREA_SHARED && m_sharedCount == MAX_SHARED_ENTRIES) {
        return false;
    }
    Entry entry;
    entry.m_discPos = a_job->m_discPos;
    entry.m_size = a_job->m_size;
    entry.m_start = 0;
    entry.m_firstPiece.m_address = 0;
    entry.m_firstPiece.m_size = 0;
    u32 sharedStart = m_sharedNext;
    // From the last piece to the first, as each one says where the next is
    for (int offset = (a_job->m_size - 1) / PIECE_SIZE * PIECE_SIZE; offset >= 0; offset -= PIECE_SIZE) {
        int size = Smaller(a_job->m_size - offset, PIECE_SIZE);
        DCInvalidateRange(s_packInput, size);
        CopyAndWait(ARQ_TYPE_ARAM_TO_MRAM, a_job->m_address + offset, (u32)s_packInput, size);
        *(Piece*)s_packOutput = entry.m_firstPiece;
        int packedSize = sizeof(Piece) + Pack(s_packInput, size, s_packOutput + sizeof(Piece));
        packedSize = (packedSize + COPY_ALIGNMENT - 1) & ~(COPY_ALIGNMENT - 1);
        DCFlushRange(s_packOutput, packedSize);
        u32 address;
        if (a_area == AREA_SHARED) {
            address = m_sharedNext;
            if (address + packedSize > SHARED_END) {
                m_sharedNext = sharedStart;
                return false;
            }
            m_sharedNext += packedSize;
        } else {
            address = MakeLevelRoom(packedSize);
        }
        CopyAndWait(ARQ_TYPE_MRAM_TO_ARAM, (u32)s_packOutput, address, packedSize);
        if (entry.m_start == 0) {
            entry.m_start = address;
        }
        entry.m_firstPiece.m_address = address;
        entry.m_firstPiece.m_size = packedSize;
    }
    AddEntry(entry, a_area);
    return true;
}

// Frees room for a packed piece in the level area, and returns where
u32 DiscCache::MakeLevelRoom(int a_size) {
    BOOL level = OSDisableInterrupts();
    // One of the entries to be dropped could be the one being read
    while (m_isUnpacking) {
        OSSleepThread(&m_threadQueue);
    }
    if (m_levelNext + a_size > LEVEL_END) {
        DropLevelEntries(m_levelNext, LEVEL_END);
        m_levelNext = LEVEL_START;
    }
    u32 address = m_levelNext;
    m_levelNext += a_size;
    DropLevelEntries(address, m_levelNext);
    OSRestoreInterrupts(level);
    return address;
}

// Drops the oldest entries, as long as they start in the given range
void DiscCache::DropLevelEntries(u32 a_start, u32 a_end) {
    while (m_levelCount > 0) {
        Entry* oldest = &m_levelEntries[m_firstLevelEntry];
        if (oldest->m_start < a_start || oldest->m_start >= a_end) {
            break;
        }
        oldest->m_size = 0;
        m_firstLevelEntry = (m_firstLevelEntry + 1) % MAX_LEVEL_ENTRIES;
        m_levelCount--;
    }
}

void DiscCache::AddEntry(const Entry& a_entry, Area a_area) {
    BOOL level = OSDisableInterrupts();
    if (a_area == AREA_SHARED) {
        m_sharedEntries[m_sharedCount] = a_entry;
        m_sharedCount++;
    } else {
        if (m_levelCount == MAX_LEVEL_ENTRIES) {
            u32 oldest = m_levelEntries[m_firstLevelEntry].m_start;
            DropLevelEntries(oldest, oldest + 1);
        }
        m_levelEntries[(m_firstLevelEntry + m_levelCount) % MAX_LEVEL_ENTRIES] = a_entry;
        m_levelCount++;
    }
    OSRestoreInterrupts(level);
}

// The packing thread's copies wait while the sound system restarts
void DiscCache::CopyAndWait(u32 a_type, u32 a_source, u32 a_dest, int a_size) {
    BOOL level = OSDisableInterrupts();
    while (!m_isRunning) {
        OSSleepThread(&m_threadQueue);
    }
    m_isPackCopying = true;
    ARQPostRequest(&m_packRequest, 0, a_type, ARQ_PRIORITY_HIGH, a_source, a_dest, a_size, OnPackCopyDone);
    while (m_isPackCopying) {
        OSSleepThread(&m_threadQueue);
    }
    OSRestoreInterrupts(level);
}

void DiscCache::OnPackCopyDone(u32 a_request) {
    g_discCache.m_isPackCopying = false;
    OSWakeupThread(&g_discCache.m_threadQueue);
}
