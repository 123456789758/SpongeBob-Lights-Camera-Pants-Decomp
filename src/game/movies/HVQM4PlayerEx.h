#ifndef GAME_HVQM4PLAYEREX_H
#define GAME_HVQM4PLAYEREX_H

#include "engine/EngineTypes.h"
#include "engine/objects/ScriptedObject.h"
#include "game/movies/MovieFileReader.h"
#include "hvqm4.h"
#include <stdint.h>

// The header's name is made up to go with HVQM4PlayerEx.cpp (a real name, from an error message).
// The movie player (HVQM4PlayerEx.cpp), and the frame buffer text and memory manager (PoolHeap.cpp).
// The names are made up except decv_open, buff and bufv (real); unknown ones keep their addresses.

// The decoder keeps a current frame and two references; the ring has one buffer more to spare
const int DECODE_BUFFER_COUNT = 3;
const int VIDEO_BUFFER_COUNT = 4;

// HVQM4PlayerEx::m_state
enum MoviePlayerState { PLAYER_PLAYING = 0, PLAYER_PAUSED = 1 };

// A record's kind, and a video record's frame type
enum MovieRecordKind { RECORD_VIDEO = 1 };
enum MovieFrameType { FRAME_I = 0x10, FRAME_P = 0x20, FRAME_B = 0x30 };

// One of the ring's frame buffers
struct VideoBuffer {
    // Its memory
    unsigned char* GetData();

    /* 0x00 */ VideoBuffer* m_next;
    /* 0x04 */ VideoBuffer* m_prev;
    // The next frame in the queue to be shown
    /* 0x08 */ VideoBuffer* m_nextQueued;
    /* 0x0C */ unsigned int m_size;
    /* 0x10 */ unsigned char* m_data;
    /* 0x14 */ int unk14;  // set to 0, never read
};

// The frames' buffers: a ring of free ones, and the queue of decoded ones waiting to be shown
struct VideoBufferRing {
    // Takes a buffer off the free ring (NULL if it's empty)
    VideoBuffer* TakeFree() {
        VideoBuffer* taken = 0;
        VideoBuffer* buffer = m_free;
        if (buffer != 0) {
            taken = buffer;
            Unlink(buffer);
        }
        return taken;
    }
    // Takes a buffer out of the free ring
    void Unlink(VideoBuffer* a_buffer) {
        if (a_buffer == m_free) {
            if (a_buffer->m_next == a_buffer) {
                m_free = 0;
            } else {
                m_free = a_buffer->m_next;
                a_buffer->m_prev->m_next = a_buffer->m_next;
                a_buffer->m_next->m_prev = a_buffer->m_prev;
            }
        } else {
            a_buffer->m_prev->m_next = a_buffer->m_next;
            a_buffer->m_next->m_prev = a_buffer->m_prev;
        }
        a_buffer->m_prev = 0;
        a_buffer->m_next = 0;
    }
    // Puts a buffer back on the free ring
    void GiveFree(VideoBuffer* a_buffer) {
        if (m_free == 0) {
            a_buffer->m_next = a_buffer;
            a_buffer->m_prev = a_buffer;
            m_free = a_buffer;
        } else {
            VideoBuffer* last = m_free->m_prev;
            Link(m_free, a_buffer, last);
        }
    }
    static void Link(VideoBuffer* a_next, VideoBuffer* a_buffer,
                     VideoBuffer* a_previous) {
        a_next->m_prev = a_buffer;
        a_buffer->m_next = a_next;
        a_buffer->m_prev = a_previous;
        a_previous->m_next = a_buffer;
    }
    // Puts a buffer at the end of the queue
    void Enqueue(VideoBuffer* a_buffer) {
        if (m_queueHead == 0) {
            m_queueHead = a_buffer;
            m_queueTail = a_buffer;
        } else {
            m_queueTail->m_nextQueued = a_buffer;
            m_queueTail = a_buffer;
        }
        a_buffer->m_nextQueued = 0;
    }
    // Takes the first buffer off the queue (NULL if it's empty)
    VideoBuffer* Dequeue() {
        VideoBuffer* buffer = m_queueHead;
        if (buffer != 0) {
            if (buffer->m_nextQueued == 0) {
                m_queueHead = 0;
                m_queueTail = 0;
            } else {
                m_queueHead = buffer->m_nextQueued;
            }
            buffer->m_nextQueued = 0;
        }
        return buffer;
    }

    /* 0x00 */ VideoBuffer* m_free;
    /* 0x04 */ VideoBuffer* m_queueHead;
    /* 0x08 */ VideoBuffer* m_queueTail;
};

// One of the decoder's frames
struct DecodeBuffer {
    /* 0x00 */ int m_isDecoded;
    // Still to be queued for showing (-1 before it's ever decoded)
    /* 0x04 */ int m_isWaiting;
    /* 0x08 */ unsigned int m_frameNumber;
    /* 0x0C */ void* m_pixels;
    /* 0x10 */ VideoBuffer* bufv; // real (error message)
};

// What the movie's file starts with
struct MovieFileHeader {
    /* 0x00 */ char m_version[16];
    /* 0x10 */ unsigned int m_headerSize;
    // The blocks' total size, and 16 bytes more
    /* 0x14 */ unsigned int m_dataSize;
    // A block is a group of frames
    /* 0x18 */ unsigned int m_blockCount;
    /* 0x1C */ unsigned int m_frameCount;
    /* 0x20 */ unsigned int unk20;  // 0 in all the game's movies, never read
    // In microseconds
    /* 0x24 */ unsigned int m_frameTime;
    // The biggest record's size
    /* 0x28 */ unsigned int m_maxFrameSize;
    /* 0x2C */ unsigned int unk2C;  // 0 in all the game's movies, never read
    /* 0x30 */ unsigned int unk30;  // 0 in all the game's movies, never read
    // (its first spare byte has flags: 1 and 2 if the movie is interlaced)
    /* 0x34 */ VideoInfo m_video;
    /* 0x3C */ unsigned int unk3C[2];  // 0 in all the game's movies, never read
};

// What starts each block, before its records. Only the two counts are read
struct MovieBlockHeader {
    // With its header; 0 in the first block
    /* 0x00 */ unsigned int m_previousBlockSize;
    // Without this header
    /* 0x04 */ unsigned int m_blockSize;
    /* 0x08 */ unsigned int m_videoRecordCount;
    // 0 in all the game's movies, which only have video
    /* 0x0C */ unsigned int m_otherRecordCount;
    /* 0x10 */ unsigned int unk10;  // 0x01000000 in all the game's movies, never read
};

// The movie player: reads the movie, decodes its frames and hands them out in order
class HVQM4PlayerEx {
public:
    // Gives the decoder its frames their buffers
    int decv_open(int* a_error); // real (error message)
    // a_data: the frame's number, then the coded picture
    int DecodeFrame(unsigned short a_type, unsigned int* a_data);
    // Reads the block's records up to its next video frame, and decodes it
    int ReadRecord();
    void Update();
    // False once the end has been reached
    int IsRunning();
    int GetWidth();
    int GetHeight();
    // The next frame to show (NULL if there isn't one yet)
    VideoBuffer* GetFrame();
    // False while paused
    int IsPlaying();
    bool Resume();
    bool Pause();
    bool Quit();

    // Queues the frame that's next to be shown: a B frame at once, a reference frame later
    void QueueDecoded() {
        if (m_work->m_isWaiting == 1) {
            m_work->m_isWaiting = 0;
            m_buffers->Enqueue(m_work->bufv);
        } else if (m_past->m_isWaiting == 1) {
            m_past->m_isWaiting = 0;
            m_buffers->Enqueue(m_past->bufv);
        } else if (m_past->m_isWaiting == 0 && m_work->m_isWaiting == 0 && m_future->m_isWaiting == 1) {
            m_future->m_isWaiting = 0;
            m_buffers->Enqueue(m_future->bufv);
        }
    }

    /* 0x00 */ MovieFileReader m_reader;
    /* 0x50 */ MovieFileHeader m_header;
    /* 0x94 */ SeqObj m_seqObj;
    /* 0xA0 */ int m_width;
    /* 0xA4 */ int m_height;
    /* 0xA8 */ VideoBufferRing* m_buffers;
    /* 0xAC */ char unkAC[0x3C8 - 0xAC];  // never used
    /* 0x3C8 */ int unk3C8;               // set to 0, never read
    // The room for a record's data, and where it's read to
    /* 0x3CC */ unsigned int m_dataSize;
    /* 0x3D0 */ unsigned int* m_data;
    /* 0x3D4 */ unsigned int m_block;
    /* 0x3D8 */ MovieBlockHeader m_blockHeader;
    // -1 before the block's start has been read
    /* 0x3EC */ int m_record;
    /* 0x3F0 */ int m_waitForQueue;
    // False once the end has been reached
    /* 0x3F4 */ int m_isRunning;
    /* 0x3F8 */ int unk3F8;  // set to 0 or 1, never read
    // A MoviePlayerState
    /* 0x3FC */ unsigned int m_state;
    /* 0x400 */ int m_isJustPaused;
    /* 0x404 */ int m_isStopping;
    /* 0x408 */ int m_pauseCount;
    /* 0x40C */ int m_skipToNewest;
    /* 0x410 */ int m_isQuitting;
    /* 0x414 */ unsigned int m_isInterlaced;
    /* 0x418 */ int unk418;  // set from a_mode or the movie's flags, never read
    /* 0x41C */ int unk41C;  // never used
    /* 0x420 */ long long m_calledBuffersFull;
    /* 0x428 */ long long unk428;  // set to 0, never read
    /* 0x430 */ unsigned int m_frameTime;
    // Called (once an update) when there's no free buffer for a frame; nothing sets it
    /* 0x434 */ void (*m_onBuffersFull)(HVQM4PlayerEx* a_player, void* a_data);
    /* 0x438 */ void* m_callbackData;
    /* 0x43C */ unsigned int m_bufferSize;
    // The older reference frame, the one being decoded into and the newer reference frame
    /* 0x440 */ DecodeBuffer* m_past;
    /* 0x444 */ DecodeBuffer* m_work;
    /* 0x448 */ DecodeBuffer* m_future;
    /* 0x44C */ DecodeBuffer buff[DECODE_BUFFER_COUNT]; // real (error message)
    // Frames still queued when it reached the end
    /* 0x488 */ int m_framesLeft;
    /* 0x48C */ int unk48C;  // never used
    /* 0x490 */ int m_missedFrames;
    /* 0x494 */ int unk494;  // never used
};

// Makes a player for a movie, in the memory given (NULL and an error code if it can't)
HVQM4PlayerEx* CreateHVQM4Player(const char* a_name, char* a_buffer, unsigned int a_size, int a_mode,
                                 int* a_error);
bool DestroyHVQM4Player(HVQM4PlayerEx* a_player, int* a_error);
// Does nothing, and returns true
bool fn_800B4918(HVQM4PlayerEx* a_player);

// Sets the frame buffer's width and its size in bytes, and the frame buffer text is drawn into
void SetTextBufferSize(int a_width, int a_size);
void SetTextBuffer(unsigned char* a_buffer);
// Draws formatted text at a column and row, sets the color it's drawn in and fills the frame buffer
// with a color
void DrawFrameBufferText(unsigned short a_column, unsigned short a_row, const char* a_format, ...);
void SetFrameBufferTextColor(int a_color);
void ClearFrameBuffer(int a_color);

// A region of memory the heap got from the system: where it starts and ends, its chunk's header,
// and which kind of pool it's for (0 small, 1 medium, 2 large)
struct PoolChunk;
struct SmallPoolChunk;
struct HeapRegion {
    /* 0x00 */ unsigned int m_start;
    /* 0x04 */ unsigned int m_end;
    // The chunk (of a small pool when m_kind is 0)
    union {
        /* 0x08 */ PoolChunk* m_chunk;
        /* 0x08 */ SmallPoolChunk* m_smallChunk;
    };
    /* 0x0C */ int m_kind;

    // Fills it in: the chunk of size bytes at mem, of a pool of the given kind
    const HeapRegion& Set(char* a_memory, int a_size, PoolChunk* a_chunk, int a_kind) {
        m_start = (uintptr_t)a_memory;
        m_end = (uintptr_t)a_memory + a_size;
        m_kind = a_kind;
        m_chunk = a_chunk;
        return *this;
    }
    const HeapRegion& Set(char* a_memory, int a_size, SmallPoolChunk* a_chunk, int a_kind) {
        m_start = (uintptr_t)a_memory;
        m_end = (uintptr_t)a_memory + a_size;
        m_kind = a_kind;
        m_smallChunk = a_chunk;
        return *this;
    }
};

// A pool of slots of one size that hands them out of chunks: where its chunks are, the ring of its
// free slots, and how many slots a chunk has
struct SlotPool {
    /* 0x00 */ int m_slotSize;
    /* 0x04 */ ListLink m_chunks;
    /* 0x0C */ ListLink m_freeSlots;
    /* 0x14 */ int unk14;  // never used
    /* 0x18 */ int m_slotsPerChunk;
};

// What a medium or large pool gets its slots from: its place in the pool's list of chunks, where
// its slots are, how many are in use and its pool
struct PoolChunk {
    /* 0x00 */ ListLink m_link;
    /* 0x08 */ char* m_slots;
    /* 0x0C */ int m_used;
    /* 0x10 */ SlotPool* m_pool;
};

// A free slot of a medium or large pool: its place in the pool's ring and its chunk
struct PoolSlot : public ListLink {
    /* 0x08 */ PoolChunk* m_chunk;
};

// A medium pool (slots of 0x60 to 0x200 bytes, in chunks of 0x3000)
struct MediumPool : public SlotPool {
    MediumPool();
    ~MediumPool();
    // Sets its slot size
    void Init(int a_size);
};

// A large pool (slots of 0x300 to 0x1800 bytes, in chunks of 0x6000)
struct LargePool : public SlotPool {
    LargePool();
    ~LargePool();
    void Init(int a_size);
};

class SmallPool;

// What a small pool gets its slots from
struct SmallPoolChunk {
    /* 0x00 */ ListLink m_link;
    /* 0x08 */ char* m_slots;
    /* 0x0C */ SmallPool* m_pool;
};

// A pool of small slots (8 to 0x40 bytes, in chunks of 0x1800): the free ones are kept in a singly
// linked list
class SmallPool {
public:
    SmallPool();
    ~SmallPool();
    // Sets its slot size
    void Init(int a_size) {
        m_slotSize = a_size;
        m_chunks.m_next = &m_chunks;
        m_chunks.m_prev = &m_chunks;
        m_freeSlots = 0;
    }

    /* 0x00 */ int m_slotSize;
    /* 0x04 */ ListLink m_chunks;
    /* 0x0C */ void* m_freeSlots;
};

// What the system's blocks are given before them (for sizes the pools don't take)
struct HeapBlockHeader {
    /* 0x00 */ unsigned int m_size;
    /* 0x04 */ char* m_raw;
};

// The heap: pools for each size of slot up to 0x1800 bytes, and the table of regions they're in
class MemoryManager {
public:
    MemoryManager();
    ~MemoryManager();
    // Allocates size bytes, resizes a block and frees one
    void* Alloc(unsigned long a_size, int a_flags);
    void* Realloc(void* a_block, int a_size, int a_flags);
    void Free(void* a_block);
    // Checks the heap
    void Check();
    // Frees everything it has and sets its pools up again
    void Reset();
    // The region an address is in (NULL if none)
    HeapRegion* FindRegion(unsigned int a_address);
    // Gets a chunk for a pool and puts its slots in the pool's ring
    void AddLargeChunk(LargePool* a_pool);
    void AddMediumChunk(MediumPool* a_pool);
    void AddSmallChunk(SmallPool* a_pool);
    // Gives a slot back to its pool
    void FreeLarge(PoolChunk* a_chunk, void* a_slot);
    void FreeMedium(PoolChunk* a_chunk, void* a_slot);
    void FreeSmall(SmallPoolChunk* a_chunk, void* a_slot);
    // Adds a region to the table (keeping it in order)
    void AddRegion(const HeapRegion& a_region);
    // Takes a slot out of a pool, getting it a chunk first if it has no free ones
    void* TakeLarge(LargePool* a_pool) {
        if (a_pool->m_freeSlots.m_next == &a_pool->m_freeSlots) {
            AddLargeChunk(a_pool);
        }
        ListLink* slot = a_pool->m_freeSlots.m_next;
        if (slot == &a_pool->m_freeSlots) {
            slot = 0;
        } else {
            slot->m_next->m_prev = slot->m_prev;
            slot->m_prev->m_next = slot->m_next;
        }
        static_cast<PoolSlot*>(slot)->m_chunk->m_used++;
        return slot;
    }
    void* TakeMedium(MediumPool* a_pool) {
        if (a_pool->m_freeSlots.m_next == &a_pool->m_freeSlots) {
            AddMediumChunk(a_pool);
        }
        ListLink* slot = a_pool->m_freeSlots.m_next;
        if (slot == &a_pool->m_freeSlots) {
            slot = 0;
        } else {
            slot->m_next->m_prev = slot->m_prev;
            slot->m_prev->m_next = slot->m_next;
        }
        static_cast<PoolSlot*>(slot)->m_chunk->m_used++;
        return slot;
    }
    void* TakeSmall(SmallPool* a_pool) {
        if (a_pool->m_freeSlots == 0) {
            AddSmallChunk(a_pool);
        }
        void* slot = a_pool->m_freeSlots;
        a_pool->m_freeSlots = *static_cast<void**>(slot);
        return slot;
    }

    // The regions, how many there's room for and how many there are
    /* 0x00 */ HeapRegion* m_regions;
    /* 0x04 */ int m_regionCapacity;
    /* 0x08 */ int m_regionCount;
    /* 0x0C */ LargePool m_largePools[7];
    /* 0xD0 */ MediumPool m_mediumPools[6];
    /* 0x178 */ SmallPool m_smallPools[5];
};

#endif
