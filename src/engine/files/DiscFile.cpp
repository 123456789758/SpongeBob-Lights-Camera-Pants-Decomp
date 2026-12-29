// The file name is made up (the original's isn't known).
// Reading files from the disc: finding a file's number from its name (kept in a table), reading with
// the drive's alignment rules, and reads that are queued and run one after another. The names are
// made up; the functions not named yet keep their address names.
#include "engine/files/DiscFile.h"
#include "engine/util/SharedString.h"
#if FASTER_LOADING
#include "engine/files/DiscCache.h"
#endif
#include "dolphin/os.h"
#include <stdio.h>
#include <string.h>

static BlockPool* s_namePool;
static FileNumberTable* s_fileNumbers;
static DiscRead* s_firstRead;
static DiscRead* s_lastRead;
static bool (*s_statusCheck)(int status);

// Unaligned reads go through a buffer of this size
enum {
    DISC_BUFFER_SIZE = 0x2800
};
static int s_readBufferSize = DISC_BUFFER_SIZE;

// 0x800A02C8
// Sets the check the drive's status is run through
void SetDriveStatusCheck(bool (*a_check)(int a_status)) {
    s_statusCheck = a_check;
}

// 0x800A02D0
// Whether the drive is fine
bool IsDriveReady() {
    s32 status = DVDGetDriveStatus();
    if (s_statusCheck != 0 && !s_statusCheck(status)) {
        return false;
    }
    switch (status) {
    case -1:
    case 4:
    case 5:
    case 6:
    case 0xB:
        return false;
    }
    return true;
}

// 0x800A0358
// A file's number on the disc (-1 if there is no such file)
int GetFileNumber(const char* a_path) {
    if (a_path == 0 || *a_path == '\0' || s_fileNumbers == 0) {
        return -1;
    }
    String name(a_path);
    int number;
    char* copy;
    const char* key;
    name.ToLower();
    name.Replace('\\', '/');
    key = name.m_chars;
    int* found = s_fileNumbers->Find(key);
    if (found != 0) {
        return *found;
    }
    number = DVDConvertPathToEntrynum(name.m_chars);
#if AVOID_UB
    // the pool also holds the table's records, so names take a multiple of 4 to keep those aligned
    copy = (char*)s_namePool->AllocArray((name.Length() + 1 + 3) & ~3);
    // a name too long for the pool is looked up again each time
    if (copy == 0) {
        return number;
    }
#else
    copy = (char*)s_namePool->AllocArray(name.Length() + 1);
#endif
    strcpy(copy, name.m_chars);
    s_fileNumbers->Add(copy, number);
    return number;
}

extern "C" {
// 0x800A044C
void InitDiscFiles() {
    s_namePool = new BlockPool(1, 0x1000);
    s_fileNumbers = new FileNumberTable(0x100);
    DVDInit();
}

// 0x800A04B0
void ShutdownDiscFiles() {
    if (s_fileNumbers != 0) {
        delete s_fileNumbers;
        s_fileNumbers = 0;
    }
    if (s_namePool != 0) {
        delete s_namePool;
        s_namePool = 0;
    }
}
}

void StartNextRead(char a_next);

// 0x800A0514
// A read in the queue is done
void OnReadDone(s32 a_result, DVDFileInfo* a_file) {
    if (s_firstRead != 0) {
        s_firstRead->m_state = a_result == s_firstRead->m_readSize ? 2 : 0;
        StartNextRead(1);
    }
}

// 0x800A0564
// Starts the first read in the queue (after the one that is done if a_next is set)
void StartNextRead(char a_next) {
    if (s_firstRead != 0) {
        if (a_next != 0) {
            s_firstRead = s_firstRead->m_next;
            if (s_firstRead == 0) {
                s_lastRead = 0;
                return;
            }
        }
        DiscRead* read = s_firstRead;
#if FASTER_LOADING
        if (!g_discCache.Read(read->m_file, read->m_buffer, read->m_readSize, read->m_offset, OnReadDone))
#else
        if (!DVDReadAsyncPrio(read->m_file, read->m_buffer, read->m_readSize, read->m_offset, OnReadDone, 2))
#endif
        {
            read->m_state = 0;
            StartNextRead(1);
        }
    }
}

// 0x800A07EC
// Opens a file for reading (NULL if it can't be, or if a_mode asks to write)
void* OpenDiscFile(const char* a_name, int a_mode) {
    if ((a_mode & FILE_OPEN_READ) == FILE_OPEN_READ) {
        if ((a_mode & FILE_OPEN_WRITE) != 0) {
            return 0;
        }
    } else if ((a_mode & (FILE_OPEN_WRITE | FILE_OPEN_UNK4 | FILE_OPEN_UNK8)) != 0) {
        return 0;
    }
    int number = GetFileNumber(a_name);
    if (number < 0) {
        return 0;
    }
    DiscFile* file = (DiscFile*)MemAlloc(sizeof(DiscFile), 0);
    if (!DVDFastOpen(number, file)) {
        MemFree(file);
        return 0;
    }
    file->m_size = file->length;
    file->m_isAsync = 0;
    file->m_pos = 0;
    file->m_lastRead = 0;
    file->m_firstRead = 0;
    return file;
}

// 0x800A096C
void CloseDiscFile(void* a_file) {
    //! @bug: a read still queued on the file isn't dropped, and is later started on the freed file
    //! (a cutscene freed while it reads its header doesn't wait for the read). Doesn't happen in
    //! the game: the scripts always let a cutscene start and end before it's freed
#if AVOID_UB || FIX_BUGS || FASTER_LOADING
    // waits for them
    for (DiscReadNode* node = ((DiscFile*)a_file)->m_firstRead; node != 0; node = node->m_next) {
        while (node->m_read->m_state == 1) {
            OSYieldThread();
        }
    }
#endif
    DVDClose((DiscFile*)a_file);
#if FASTER_LOADING
    g_discCache.WaitForFile((DiscFile*)a_file);
#endif
    MemFree(a_file);
}

// 0x800A09A0
// Moves to a_offset (from the start 0, from here 1, back from the end 2)
int SeekDiscFile(void* a_file, int a_offset, int a_whence) {
    DiscFile* file = (DiscFile*)a_file;
    switch (a_whence) {
    case 0:
        file->m_pos = a_offset;
        break;
    case 1:
        file->m_pos += a_offset;
        break;
    case 2:
        file->m_pos = file->m_size - a_offset;
        break;
    }
    if (file->m_pos < 0) {
        file->m_pos = 0;
    } else if (file->m_pos > file->m_size) {
        file->m_pos = file->m_size;
    }
    return 0;
}

// Reads a_length bytes at a_offset from the disc once, waiting for the drive (how many were read,
// below 0 if it failed)
static inline s32 ReadDiscOnce(DiscFile* a_file, void* a_buffer, int a_length, const int& a_offset) {
    DVDReadAsyncPrio(a_file, a_buffer, a_length, a_offset, 0, 2);
    while (DVDGetCommandBlockStatus(&a_file->cb) != 0) {
        while (!IsDriveReady()) {
            OSYieldThread();
        }
    }
    return DVDGetTransferredSize(a_file);
}

// Reads a_length bytes at a_offset from the disc, trying again if it fails
static inline void ReadDiscBlocking(DiscFile* a_file, void* a_buffer, int a_length, const int& a_offset,
                                    const char* a_format) {
    s32 result;
    while ((result = ReadDiscOnce(a_file, a_buffer, a_length, a_offset)) < 0) {
        printf(a_format, a_offset, a_length, result);
    }
}

// 0x800A0A18
// Reads up to a_size bytes from where the file is (returning how many)
int ReadDiscFile(void* a_buffer, int a_size, void* a_file) {
    int length;
    DiscFile* file = (DiscFile*)a_file;
    length = file->m_size - file->m_pos;
    if (a_size < length) {
        length = a_size;
    }
    if (length == 0) {
        return 0;
    }
    // The drive reads from a multiple of 4, a multiple of 32 bytes, to memory aligned to 32
    if (file->m_pos % 4 == 0 && ((unsigned int)a_buffer & 0x1F) == 0 && length % 0x20 == 0) {
        ReadDiscBlocking(file, a_buffer, length, file->m_pos,
                         "ngcfread() - read error at file offset %d for %d bytes. (res=%d)\n");
    } else {
        char* temp = (char*)MemAlloc(DISC_BUFFER_SIZE, 0);
        int left = length;
        char* dest = (char*)a_buffer;
        int offset = file->m_pos;
        if (file->m_pos % 4 != 0) {
            int start = offset / 4 * 4;
            ReadDiscBlocking(file, temp, 0x20, start,
                             "ngcfread() - read error at file offset %d for %d bytes (res=%d)\n");
            int skip = file->m_pos - start;
            int count = 0x20 - skip;
            if (count > length) {
                count = length;
            }
            memcpy(dest, temp + skip, count);
            dest += count;
            left = length - count;
            offset = start + 0x20;
        }
        while (left > 0) {
            int chunk = DISC_BUFFER_SIZE;
            if (left < DISC_BUFFER_SIZE) {
                chunk = (left + 0x1F) & ~0x1F;
            }
            ReadDiscBlocking(file, temp, chunk, offset,
                             "ngcfread() - read error at file offset %d for %d bytes (res=%d). Retrying...\n");
            offset += DISC_BUFFER_SIZE;
            int count = left < s_readBufferSize ? left : s_readBufferSize;
            memcpy(dest, temp, count);
            dest += count;
            left -= DISC_BUFFER_SIZE;
        }
        MemFree(temp);
    }
    file->m_pos += length;
    return length;
}

// 0x800A0E08
// Files on the disc can't be written
int WriteDiscFile(const void* a_buffer, int a_size, void* a_file) {
    return 0;
}

// 0x800A0E10
int TellDiscFile(void* a_file) {
    return ((DiscFile*)a_file)->m_pos;
}

// 0x800A0E18
// Nothing to write out
unsigned int FlushDiscFile(void* a_file) {
    return 0;
}

// 0x800A0E20
int GetDiscFileSize(void* a_file) {
    return ((DiscFile*)a_file)->m_size;
}

// 0x800A0E28
// Opens a file for asynchronous reads (NULL if it can't be)
void* OpenDiscFileAsync(const char* a_name) {
    int number = GetFileNumber(a_name);
    if (number < 0) {
        return 0;
    }
    DiscFile* file = (DiscFile*)MemAlloc(sizeof(DiscFile), 0);
    if (!DVDFastOpen(number, file)) {
        MemFree(file);
        return 0;
    }
    file->m_size = file->length;
    file->m_isAsync = 1;
#if FASTER_LOADING
    file->m_cacheArea = DiscCache::AREA_NONE;
#endif
    file->m_lastRead = 0;
    file->m_firstRead = 0;
    return file;
}

// 0x800A0F7C
// Queues a read of a_size bytes at a_offset into a_buffer, and returns the request
int QueueDiscRead(void* a_buffer, int a_offset, int a_size, void* a_file) {
    int size = a_size;
    DiscFile* file = (DiscFile*)a_file;
    DiscRead* read = (DiscRead*)MemAlloc(sizeof(DiscRead), 0);
    read->m_file = file;
    read->m_state = 1;
    read->m_isPastEnd = 0;
    read->m_size = size;
    read->m_buffer = (char*)a_buffer;
    read->m_offset = a_offset;
    if (size + a_offset > (unsigned int)file->m_size) {
        size = file->m_size - a_offset;
        read->m_isPastEnd = 1;
        read->m_size = size;
        if ((size & 0x1F) != 0) {
            size = (unsigned int)size >> 5;
            size++;
            size <<= 5;
        }
    }
    read->m_readSize = size;
    //! @bug: interrupts stay on, so OnReadDone (the drive's callback) can empty the queue after
    //! this line: idle is then stale, and this read and all later ones are never started
#if !(FIX_BUGS || FASTER_LOADING)
    bool idle = s_firstRead == 0;
#endif
    DiscReadNode* node = (DiscReadNode*)MemAlloc(sizeof(DiscReadNode), 0);
    node->m_next = 0;
    node->m_read = read;
    read->m_owner = file;
    if (file->m_firstRead == 0) {
        file->m_firstRead = node;
        file->m_lastRead = node;
    } else {
        file->m_lastRead->m_next = node;
        file->m_lastRead = node;
    }
    read->m_next = 0;
#if FIX_BUGS || FASTER_LOADING
    // OnReadDone (the drive's interrupt) mustn't change the queue until the read is in it
    BOOL enabled = OSDisableInterrupts();
    bool idle = s_firstRead == 0;
#endif
    if (s_firstRead == 0) {
        s_firstRead = read;
    } else {
        s_lastRead->m_next = read;
    }
    s_lastRead = read;
#if FIX_BUGS || FASTER_LOADING
    OSRestoreInterrupts(enabled);
#endif
    if (idle) {
        StartNextRead(0);
    }
    return (int)read;
}

// 0x800A109C
// Checks on a queued read (1 while it's reading; else it's freed and 2 is done, 3 done but past the
// file's end, 0 failed). a_status gets the number of bytes.
int CheckDiscRead(int a_request, void* a_status) {
    DiscRead* read = (DiscRead*)a_request;
    int state = read->m_state;
    *(int*)a_status = read->m_size;
    if (state != 1) {
        if (state == 2) {
            state += read->m_isPastEnd;
        } else if (state == 0) {
            *(int*)a_status = 0;
        }
        DiscFile* file = read->m_owner;
        DiscReadNode* node = file->m_firstRead;
        DiscReadNode* prev = node;
        for (; node != 0; node = node->m_next) {
            if (node->m_read == read) {
                if (prev == node) {
                    file->m_firstRead = file->m_firstRead->m_next;
                    if (node == file->m_lastRead) {
                        file->m_lastRead = 0;
                    }
                } else {
                    prev->m_next = node->m_next;
                    if (node == file->m_lastRead) {
                        file->m_lastRead = prev;
                    }
                }
                MemFree(node);
                break;
            }
            prev = node;
        }
        MemFree(read);
    }
    return state;
}

// 0x800A1188
FileNumberTable::FileNumberTable(int a_size) {
    m_bucketCount = a_size;
    m_buckets = new Node*[a_size];
    int bucket = m_bucketCount;
    while (bucket-- != 0) {
        m_buckets[bucket] = 0;
    }
    m_count = 0;
}

// 0x800A11F8
FileNumberTable::~FileNumberTable() {
    Clear();
    delete[] m_buckets;
}

// 0x800A1250
int* FileNumberTable::Find(const char* const& a_name) {
    unsigned int hash = Hash(a_name);
    for (Node** link = &m_buckets[(m_bucketCount - 1) & hash]; *link != 0; link = &(*link)->m_next) {
        int order = strcmp((*link)->m_name, a_name);
        if (order == 0) {
            return &(*link)->m_number;
        }
        if (order > 0) {
            return 0;
        }
    }
    return 0;
}

// 0x800A1308
bool FileNumberTable::Add(const char* const& a_name, const int& a_number) {
    unsigned int hash = Hash(a_name);
    Node** link = &m_buckets[(m_bucketCount - 1) & hash];
    for (; *link != 0; link = &(*link)->m_next) {
        int order = strcmp(a_name, (*link)->m_name);
        if (order == 0) {
            return false;
        }
        if (order < 0) {
            break;
        }
    }
    Node* node = (Node*)s_namePool->AllocArray(sizeof(Node));
    node->m_name = a_name;
    node->m_number = a_number;
    node->m_next = *link;
    *link = node;
    m_count++;
    return true;
}

// 0x800A1400
void FileNumberTable::Clear() {
    int bucket = m_bucketCount;
    while (bucket-- != 0) {
        // The nodes are the name pool's, so there's nothing to free
        for (Node* node = m_buckets[bucket]; node != 0; node = node->m_next) {
        }
        m_buckets[bucket] = 0;
    }
    m_count = 0;
}
