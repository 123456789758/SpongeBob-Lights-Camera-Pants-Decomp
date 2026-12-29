#ifndef ENGINE_DISCCACHE_H
#define ENGINE_DISCCACHE_H

// Not in the original game: only linked with FASTER_LOADING.
// Keeps the resources read from the disc in the sound memory (ARAM) that the game doesn't use, packed,
// and reads them from there the next time. It lasts through the engine's restart at each level change.

#include "engine/files/DiscFile.h"
#include "dolphin/ar.h"
#include "dolphin/os.h"

class DiscCache {
public:
    // How long a file's reads are kept
    enum Area {
        AREA_NONE,
        AREA_SHARED,  // for good: the files that every level or the menus use
        AREA_LEVEL    // until newer ones need the room
    };

    // The area for the files of the given archive
    static Area GetArea(const char* a_archive);
    // The sound system sets the sound memory up again at each restart, so it's only used between these
    void Start();
    void Stop();
    // Starts a read, from the sound memory if it's kept there (instead of DVDReadAsyncPrio)
    bool Read(DiscFile* a_file, char* a_buffer, int a_size, int a_offset, DVDCallback a_callback);
    // Whether what is read from now on is kept. It is again after each Start
    void SetKeepingReads(bool a_keep) { m_isKeepingReads = a_keep; }
    // Waits until a file being closed is no longer in use here
    void WaitForFile(DiscFile* a_file);

private:
    enum {
        // The sound memory: the game's sounds start at 0xC00000
        SHARED_START = 0x4000,
        SHARED_END = 0x540000,
        LEVEL_START = SHARED_END,
        LEVEL_END = 0xB40000,
        WAITING_START = LEVEL_END,  // copies waiting to be packed
        WAITING_END = 0xC00000,

        MAX_SHARED_ENTRIES = 320,
        MAX_LEVEL_ENTRIES = 832,
        MAX_JOBS = 96
    };

    // Where a packed piece is in the sound memory, and its size there. Each piece starts with the next one's
    struct Piece {
        u32 m_address;
        u32 m_size;
    };

    // A read that is kept (m_size is 0 if there's none)
    struct Entry {
        u32 m_discPos;
        int m_size;
        u32 m_start;  // where its pieces start
        Piece m_firstPiece;
    };

    // A read that waits to be packed
    struct Job {
        u32 m_discPos;
        int m_size;
        u32 m_address;
        int m_takenSize;  // with what was left out at the memory's end
        Area m_area;
    };

    Entry* FindEntry(u32 a_discPos, int a_size);
    // The read in progress
    void ReadNextPiece();
    void FinishRead(s32 a_result);
    static void OnDiscReadDone(s32 a_result, DVDFileInfo* a_file);
    static void OnWaitingCopyDone(u32 a_request);
    static void OnPieceReadDone(u32 a_request);
    // The packing thread
    static void* PackThread(void* a_unused);
    bool PackJob(const Job* a_job, Area a_area);
    u32 MakeLevelRoom(int a_size);
    void DropLevelEntries(u32 a_start, u32 a_end);
    void AddEntry(const Entry& a_entry, Area a_area);
    void CopyAndWait(u32 a_type, u32 a_source, u32 a_dest, int a_size);
    static void OnPackCopyDone(u32 a_request);

    bool m_isRunning;
    bool m_isKeepingReads;
    bool m_isThreadCreated;
    OSThread m_thread;
    OSThreadQueue m_threadQueue;  // whoever waits for something here to change

    // The read in progress (m_file is NULL if there's none)
    DiscFile* m_file;
    char* m_buffer;
    int m_size;
    u32 m_discPos;
    DVDCallback m_callback;
    ARQRequest m_readRequest;
    bool m_isUnpacking;
    Piece m_piece;
    int m_unpackedSize;

    // The packing thread's copy to or from the sound memory
    ARQRequest m_packRequest;
    bool m_isPackCopying;

    // The reads waiting to be packed: a ring, as is their memory
    Job m_jobs[MAX_JOBS];
    int m_firstJob;
    int m_jobCount;
    u32 m_waitingNext;
    int m_waitingSize;

    // The shared area fills up once
    Entry m_sharedEntries[MAX_SHARED_ENTRIES];
    int m_sharedCount;
    u32 m_sharedNext;
    // The level area is a ring, and so are its entries, in the order of their pieces
    Entry m_levelEntries[MAX_LEVEL_ENTRIES];
    int m_firstLevelEntry;
    int m_levelCount;
    u32 m_levelNext;
};

extern DiscCache g_discCache;

#endif
