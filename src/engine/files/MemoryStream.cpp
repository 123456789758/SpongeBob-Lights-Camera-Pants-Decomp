// The file name is made up (the original's isn't known).
// A stream on a block of memory. The names are made up; the functions not named yet keep their
// address names.
#include "engine/files/Streams.h"
#include "engine/memory/EngineHeap.h"
#include "engine/files/DiscFile.h"
#include <string.h>

// 0x80098CF0
MemoryStream::MemoryStream() {
    m_pos = 0;
    m_size = 0;
    m_capacity = 0;
    m_data = 0;
}

// 0x80098D2C
MemoryStream::~MemoryStream() {}

// 0x80098D88
int MemoryStream::Seek(int a_offset, int a_whence) {
    unsigned int pos;
    switch (a_whence) {
    case 1:
        pos = m_pos + a_offset;
        break;
    case 2:
        pos = m_size + a_offset;
        break;
    case 0:
        pos = a_offset;
        break;
    default:
        return -1;
    }
    if ((int)pos < 0) {
        return -1;
    }
    if (pos > m_size) {
        return -1;
    }
    m_pos = pos;
    return 0;
}

// 0x80098E00
int MemoryStream::Tell() {
    return m_pos;
}

// 0x80098E08
int MemoryStream::GetSize() {
    return m_size;
}

// 0x80098E10
int MemoryStream::Read(void* a_buffer, int a_size) {
    unsigned int left = m_size - m_pos;
    if (a_size > left) {
        m_error = STREAM_END;
        a_size = left;
    }
    memcpy(a_buffer, m_data + m_pos, a_size);
    m_pos += a_size;
    return a_size;
}

// 0x80098E8C
int MemoryStream::Write(const void* a_buffer, int a_size) {
    unsigned int end = m_pos + a_size;
    if (end > m_size) {
        if (end > m_capacity) {
            m_error = STREAM_END;
            a_size = m_capacity - m_pos;
            m_size = m_capacity;
        } else {
            m_size = end;
        }
    }
    memcpy(m_data + m_pos, a_buffer, a_size);
    m_pos += a_size;
    return a_size;
}

// 0x80098F24
int MemoryStream::Flush() {
    return 0;
}

// 0x80098F2C
void MemoryStream::SetBuffer(void* a_buffer, unsigned int a_size, unsigned int a_capacity) {
    m_pos = 0;
    m_size = a_size;
    m_capacity = a_capacity;
    m_data = (char*)a_buffer;
    m_flags = STREAM_UNK40000000 | STREAM_CAN_READ | STREAM_CAN_WRITE | STREAM_CAN_GET_SIZE | STREAM_CAN_SEEK |
              STREAM_CAN_TELL;
}
