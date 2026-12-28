// The file name is made up (the original's isn't known).
// A buffer in front of a stream, and the streams' base. The names are made up; the functions not
// named yet keep their address names.
#include "engine/files/Streams.h"
#include "engine/memory/EngineHeap.h"
#include "engine/files/DiscFile.h"
#include <string.h>

// 0x80098734
StreamBuffer::StreamBuffer(Stream* a_stream, bool a_isWriting, int a_size, int a_swapBytes) {
    m_swapBytes = a_swapBytes;
    m_stream = a_stream;
    m_isWriting = a_isWriting;
    if (a_size == 0) {
        m_buffer = 0;
        m_end = 0;
        m_pos = 0;
        m_size = 0;
    } else if (m_isWriting) {
        m_buffer = new char[a_size];
        m_end = m_buffer + a_size;
        m_pos = m_buffer;
        m_size = a_size;
    } else {
        m_buffer = new char[a_size];
        m_end = m_buffer;
        m_pos = m_buffer;
        m_size = a_size;
    }
}

// 0x800987E8
StreamBuffer::~StreamBuffer() {
    if (m_buffer != 0) {
        delete[] m_buffer;
    }
}

// 0x80098844
int StreamBuffer::Flush() {
    if (m_isWriting) {
        m_stream->Write(m_buffer, m_pos - m_buffer);
        m_pos = m_buffer;
    } else {
        int unread = m_pos - m_end;
        m_pos = m_end;
        if (unread != 0) {
            return m_stream->Seek(unread, 1);
        }
    }
    return 0;
}

inline unsigned int StreamBuffer::Tell() {
    if (m_isWriting) {
        return m_stream->Tell() + (m_pos - m_buffer);
    }
    return m_stream->Tell() + (m_pos - m_end);
}

// 0x800988D8
void StreamBuffer::Align(unsigned int a_alignment, char a_fill) {
    // What a skipped byte is read into
    char skipped;
    if (m_isWriting) {
        unsigned int pos = Tell();
        int remainder = pos % a_alignment;
        if (remainder != 0) {
            for (unsigned int i = a_alignment - remainder; i-- != 0;) {
                char value = a_fill;
                Write(&value, 1);
            }
        }
    } else {
        unsigned int pos = Tell();
        int remainder = pos % a_alignment;
        if (remainder != 0) {
            for (unsigned int i = a_alignment - remainder; i-- != 0;) {
                Read(&skipped, 1);
            }
        }
    }
}

// 0x80098A94
int StreamBuffer::ReadThrough(void* a_buffer, unsigned int a_size) {
    if (a_size > m_size) {
        int unread = m_pos - m_end;
        m_pos = m_end;
        if (unread != 0) {
            m_stream->Seek(unread, 1);
        }
        return m_stream->Read(a_buffer, a_size);
    }
    int unread = m_pos - m_end;
    m_pos = m_end;
    if (unread != 0) {
        m_stream->Seek(unread, 1);
    }
    unsigned int count = m_stream->Read(m_buffer, m_size);
    m_end = m_buffer + count;
    m_pos = m_buffer;
    if (count < a_size) {
        a_size = count;
    }
    memcpy(a_buffer, m_pos, a_size);
    m_pos += a_size;
    return a_size;
}

// 0x80098BB4
int StreamBuffer::WriteThrough(const void* a_buffer, unsigned int a_size) {
    if (a_size > m_size) {
        m_stream->Write(m_buffer, m_pos - m_buffer);
        m_pos = m_buffer;
        return m_stream->Write(a_buffer, a_size);
    }
    m_stream->Write(m_buffer, m_pos - m_buffer);
    m_pos = m_buffer;
    memcpy(m_pos, a_buffer, a_size);
    m_pos += a_size;
    return a_size;
}

// This function isn't in the game. The original has this file's copies of the stream base's
// destructor and inline functions, so something here that the linker stripped used them. What that
// was is unknown: the name, the argument and the body (deleting a stream) are all a guess
static void dummy(Stream* a_stream) {
    delete a_stream;
}
