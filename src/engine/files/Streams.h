#ifndef ENGINE_STREAMS_H
#define ENGINE_STREAMS_H

// The file name is made up (the original's isn't known).
// The streams: their base and a buffer in front of one (StreamBuffer.cpp), a stream on memory
// (MemoryStream.cpp), a file on the disc (FileStream.cpp), and a file that may be in an archive
// (ArchiveFile.cpp). The names are made up; the functions not named yet keep their address names.

#include <cstring>

class String;

// What a stream can do (Stream::m_flags)
enum StreamFlags {
    STREAM_CAN_READ = 1,
    STREAM_CAN_WRITE = 2,
    STREAM_CAN_GET_SIZE = 4,
    STREAM_CAN_SEEK = 8,
    STREAM_CAN_TELL = 0x10,
    STREAM_CAN_READ_ASYNC = 0x20,
    STREAM_UNK40000000 = 0x40000000  // set on every open stream, never read
};

// The last error (m_error)
enum StreamError {
    STREAM_OK = 0,
    STREAM_NOT_OPEN = -1,
    STREAM_END = -3,
    STREAM_BAD_WHENCE = -5,
    STREAM_WRITE_FAILED = -6,
    STREAM_OPEN_FAILED = -9,
    STREAM_NOT_ALLOWED = -10
};

// A stream of bytes
class Stream {
public:
    Stream() {
        m_error = STREAM_NOT_OPEN;
        m_flags = 0;
    }
    virtual ~Stream() {}
    // Seeks (a_whence 0 from the start, 1 from here, 2 from the end)
    virtual int Seek(int a_offset, int a_whence) = 0;
    // Where it is, and its size
    virtual int Tell() = 0;
    virtual int GetSize() = 0;
    // Reads and writes (how many bytes were)
    virtual int Read(void* a_buffer, int a_size) = 0;
    virtual int Write(const void* a_buffer, int a_size) = 0;
    // Starts reading a_size bytes at a_offset into a_buffer (returning the request), and checks on a
    // request (1 while it's reading, 2 or 3 once it's done; a_status gets the bytes read)
    // 0x80098CD8
    virtual int ReadAsync(void* a_buffer, int a_offset, int a_size) {
        return 0;
    }
    // 0x80098CE0
    virtual int CheckRead(int a_request, void* a_status) {
        return 0;
    }
    // Flushes it
    // 0x80098CE8
    virtual int Flush() {
        return -1;
    }

    /* 0x04 */ int unk4;  // never used
    /* 0x08 */ int m_error;
    /* 0x0C */ unsigned int m_flags;  // STREAM_ flags
};

// A buffer in front of a stream, for reading or for writing
class StreamBuffer {
public:
    StreamBuffer(Stream* a_stream, bool a_isWriting, int a_size, int a_swapBytes);
    ~StreamBuffer();
    // Gives back what's read ahead (or writes out what's buffered)
    int Flush();
    // Skips (or writes a_fill) up to a multiple of a_alignment
    void Align(unsigned int a_alignment, char a_fill);
    // Reads and writes what the buffer can't take at once
    int ReadThrough(void* a_buffer, unsigned int a_size);
    int WriteThrough(const void* a_buffer, unsigned int a_size);
    int Read(void* a_buffer, unsigned int a_size);
    int Write(const void* a_buffer, unsigned int a_size);
    // Where it's at, in the stream
    unsigned int Tell();

    /* 0x00 */ char* m_buffer;
    /* 0x04 */ char* m_end;  // of what's in the buffer
    /* 0x08 */ char* m_pos;
    /* 0x0C */ unsigned int m_size;
    /* 0x10 */ int m_swapBytes;  // swap the bytes of numbers
    /* 0x14 */ Stream* m_stream;
    /* 0x18 */ bool m_isWriting;  // writing
};

inline int StreamBuffer::Read(void* a_buffer, unsigned int a_size) {
    if (m_pos + a_size <= m_end) {
        memcpy(a_buffer, m_pos, a_size);
        m_pos += a_size;
        return a_size;
    }
    return ReadThrough(a_buffer, a_size);
}

inline int StreamBuffer::Write(const void* a_buffer, unsigned int a_size) {
    if (m_pos + a_size <= m_end) {
        memcpy(m_pos, a_buffer, a_size);
        m_pos += a_size;
        return a_size;
    }
    return WriteThrough(a_buffer, a_size);
}

// A stream on memory
class MemoryStream : public Stream {
public:
    MemoryStream();
    virtual ~MemoryStream();
    virtual int Seek(int a_offset, int a_whence);
    virtual int Tell();
    virtual int GetSize();
    virtual int Read(void* a_buffer, int a_size);
    virtual int Write(const void* a_buffer, int a_size);
    virtual int Flush();
    // Uses a_buffer (a_size bytes in it, room for a_capacity)
    void SetBuffer(void* a_buffer, unsigned int a_size, unsigned int a_capacity);

    /* 0x10 */ unsigned int m_pos;  // where it's at
    /* 0x14 */ unsigned int m_size;  // its size
    /* 0x18 */ unsigned int m_capacity;
    /* 0x1C */ char* m_data;  // the memory
};

// A file on the disc
class FileStream : public Stream {
public:
    FileStream();
    virtual ~FileStream();
    virtual int Seek(int a_offset, int a_whence);
    virtual int Tell();
    virtual int GetSize();
    virtual int Read(void* a_buffer, int a_size);
    virtual int Write(const void* a_buffer, int a_size);
    virtual int ReadAsync(void* a_buffer, int a_offset, int a_size);
    virtual int CheckRead(int a_request, void* a_status);
    virtual int Flush();
    // Opens it: a_mode is FILE_OPEN_ (DiscFile.h)
    bool Open(const char* a_name, int a_mode);
    void Close();

    /* 0x10 */ void* m_file;
};

// How ArchiveFile::Open reads a file
enum {
    ARCHIVE_OPEN_READ = 1,
    ARCHIVE_OPEN_ASYNC = 2
};

// A file being read, from an archive if one has it
class ArchiveFile : public Stream {
public:
    ArchiveFile();
    virtual ~ArchiveFile();
    virtual int Seek(int a_offset, int a_whence);
    virtual int Tell();
    virtual int GetSize();
    virtual int Read(void* a_buffer, int a_size);
    virtual int Write(const void* a_buffer, int a_size);
    virtual int ReadAsync(void* a_buffer, int a_offset, int a_size);
    virtual int CheckRead(int a_request, void* a_status);
    virtual int Flush();
    // Opens a file: a_mode is ARCHIVE_OPEN_
    bool Open(const char* a_name, unsigned int a_mode);
    // Closes it
    void Close();

    /* 0x10 */ void* m_file;
    /* 0x14 */ unsigned int m_start;  // where it starts in its archive (0 if it isn't in one)
    /* 0x18 */ unsigned int m_size;
#if FASTER_LOADING
    bool m_useDiscCache;  // asynchronous reads go through the disc cache
#endif
};

// The archives (ArchiveFile.cpp): frees them all, opens one, closes one
void FreeArchives();
class Archive* OpenArchive(const char* a_name);
bool CloseArchive(class Archive* a_archive);
// The name of the archive a file is in (or the file's own)
String GetArchiveName(const char* a_name);
// The file's offset in its archive (0 if it's in none), and in a_order where to sort its reads
int GetFileDiscOrder(const char* a_name, unsigned int* a_order);

#endif
