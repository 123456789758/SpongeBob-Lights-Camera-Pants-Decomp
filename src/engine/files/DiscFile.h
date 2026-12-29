#ifndef ENGINE_DISCFILE_H
#define ENGINE_DISCFILE_H

// The file name is made up (the original's isn't known).
// The file layer on the disc (DiscFile.cpp): files are read in blocks the drive can handle, and
// reads can be queued and checked on later. The names are made up; the functions not named yet keep
// their address names.

#include "dolphin/dvd.h"
#include "engine/memory/EngineHeap.h"

class DiscFile;

// A queued read
struct DiscRead {
    /* 0x00 */ DiscFile* m_file;
    /* 0x04 */ int m_state;  // 1 reading, 2 done, 0 failed
    /* 0x08 */ int m_isPastEnd;
    /* 0x0C */ int m_size;  // of the bytes wanted
    /* 0x10 */ char* m_buffer;
    /* 0x14 */ int m_readSize;  // of the bytes to read from the disc
    /* 0x18 */ int m_offset;
    /* 0x1C */ DiscFile* m_owner;
    /* 0x20 */ DiscRead* m_next;  // in the queue
};

// A read in a file's list
struct DiscReadNode {
    /* 0x00 */ DiscRead* m_read;
    /* 0x04 */ DiscReadNode* m_next;
};

// An open file
class DiscFile : public DVDFileInfo {
public:
    /* 0x3C */ int m_size;
    /* 0x40 */ int m_pos;
    /* 0x44 */ int m_isAsync;
    /* 0x48 */ DiscReadNode* m_firstRead;
    /* 0x4C */ DiscReadNode* m_lastRead;
#if FASTER_LOADING
    int m_cacheArea;  // DiscCache::Area
#endif
};

// A hash table from file names to their numbers on the disc
class FileNumberTable {
public:
    struct Node {
        /* 0x00 */ const char* m_name;
        /* 0x04 */ int m_number;
        /* 0x08 */ Node* m_next;
    };

    FileNumberTable(int a_size);
    ~FileNumberTable();
    // Where the name's number is (NULL if it isn't there)
    int* Find(const char* const& a_name);
    // Adds it (false if it's there already)
    bool Add(const char* const& a_name, const int& a_number);
    void Clear();

    /* 0x00 */ Node** m_buckets;
    /* 0x04 */ int m_count;
    /* 0x08 */ int m_bucketCount;
};

// Sets the check the drive's status is run through (false = the drive isn't ready)
void SetDriveStatusCheck(bool (*a_check)(int a_status));
// Whether the drive is fine
bool IsDriveReady();
// How a file is opened (OpenDiscFile and FileStream::Open)
enum {
    FILE_OPEN_READ = 1,
    FILE_OPEN_WRITE = 2,  // the disc can't be written
    FILE_OPEN_UNK4 = 4,  // implies FILE_OPEN_WRITE, otherwise unused
    FILE_OPEN_UNK8 = 8,  // implies FILE_OPEN_WRITE, otherwise unused
    FILE_OPEN_ASYNC = 0x10  // FileStream::Open only: read asynchronously
};

// Opens a file for reading (NULL if it can't be), and closes it
void* OpenDiscFile(const char* a_name, int a_mode);  // a_mode: FILE_OPEN_
void CloseDiscFile(void* a_file);
// Moves to a_offset (from the start 0, from here 1, back from the end 2)
int SeekDiscFile(void* a_file, int a_offset, int a_whence);
// Reads and writes (how many bytes were; a file on the disc can't be written)
int ReadDiscFile(void* a_buffer, int a_size, void* a_file);
int WriteDiscFile(const void* a_buffer, int a_size, void* a_file);
// Where it is, writing buffered data out (there is none), and how big it is
int TellDiscFile(void* a_file);
unsigned int FlushDiscFile(void* a_file);
int GetDiscFileSize(void* a_file);
// Opens a file for asynchronous reads (NULL if it can't be)
void* OpenDiscFileAsync(const char* a_name);
// Queues a read of a_size bytes at a_offset into a_buffer (returning the request), and checks on it
// (1 while it's reading, 2 or 3 when it's done; a_status gets the number of bytes)
int QueueDiscRead(void* a_buffer, int a_offset, int a_size, void* a_file);
int CheckDiscRead(int a_request, void* a_status);

#endif
