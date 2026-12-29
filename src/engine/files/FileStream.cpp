// The file name is made up (the original's isn't known).
// A stream on a file on the disc. The names are made up; the functions not named yet keep their
// address names.
#include "engine/files/Streams.h"
#include "engine/memory/EngineHeap.h"
#include "engine/files/DiscFile.h"

// 0x80098F50
FileStream::FileStream() {
    m_file = 0;
    m_flags = 0;
}

// 0x80098F84
FileStream::~FileStream() {
    Close();
}

// 0x80098FF4
bool FileStream::Open(const char* a_name, int a_mode) {
    Close();
    if (a_mode & FILE_OPEN_UNK4) {
        a_mode |= FILE_OPEN_WRITE;
    }
    if (a_mode & FILE_OPEN_UNK8) {
        a_mode |= FILE_OPEN_WRITE;
    }
    int discMode = 0;
    if (a_mode & FILE_OPEN_READ) {
        discMode |= FILE_OPEN_READ;
    }
    if (a_mode & FILE_OPEN_WRITE) {
        discMode |= FILE_OPEN_WRITE;
    }
    if (a_mode & FILE_OPEN_UNK4) {
        discMode |= FILE_OPEN_UNK4;
    }
    if (a_mode & FILE_OPEN_UNK8) {
        discMode |= FILE_OPEN_UNK8;
    }
    if (a_mode & FILE_OPEN_ASYNC) {
        a_mode = FILE_OPEN_ASYNC;
        m_file = OpenDiscFileAsync(a_name);
    } else {
        m_file = OpenDiscFile(a_name, discMode);
    }
    if (m_file != 0) {
        m_error = STREAM_OK;
        if (a_mode & FILE_OPEN_READ) {
            m_flags |= STREAM_CAN_READ;
        }
        if (a_mode & FILE_OPEN_WRITE) {
            m_flags |= STREAM_CAN_WRITE;
        }
        if (a_mode & FILE_OPEN_ASYNC) {
            m_flags |= STREAM_UNK40000000 | STREAM_CAN_GET_SIZE | STREAM_CAN_READ_ASYNC;
        } else {
            m_flags |= STREAM_UNK40000000 | STREAM_CAN_GET_SIZE | STREAM_CAN_SEEK | STREAM_CAN_TELL;
        }
    } else {
        m_error = STREAM_OPEN_FAILED;
        return false;
    }
    return true;
}

// 0x8009912C
void FileStream::Close() {
    if (m_file != 0) {
        CloseDiscFile(m_file);
        m_file = 0;
    }
    m_error = STREAM_NOT_OPEN;
    m_flags = 0;
}

// 0x8009917C
int FileStream::Seek(int a_offset, int a_whence) {
    if (m_file != 0) {
        if (m_flags & STREAM_CAN_SEEK) {
            return SeekDiscFile(m_file, a_offset, a_whence);
        }
        m_error = STREAM_NOT_ALLOWED;
        return -1;
    }
    m_error = STREAM_NOT_OPEN;
    return -1;
}

// 0x800991D8
int FileStream::Tell() {
    if (m_file != 0) {
        if (m_flags & STREAM_CAN_TELL) {
            return TellDiscFile(m_file);
        }
        m_error = STREAM_NOT_ALLOWED;
        return -1;
    }
    m_error = STREAM_NOT_OPEN;
    return -1;
}

// 0x80099234
int FileStream::GetSize() {
    //! @bug: a file whose size it cannot give is reported as -1 (not open), not -10. Nothing uses
    //! this: every file the game opens can give its size
#if FIX_BUGS
    if (m_file != 0)
#else
    if (m_file != 0 && (m_flags & STREAM_CAN_GET_SIZE))
#endif
    {
        if (m_flags & STREAM_CAN_GET_SIZE) {
            return GetDiscFileSize(m_file);
        }
        m_error = STREAM_NOT_ALLOWED;
        return -1;
    }
    m_error = STREAM_NOT_OPEN;
    return -1;
}

// 0x80099294
int FileStream::Read(void* a_buffer, int a_size) {
    if (m_file != 0) {
        if (m_flags & STREAM_CAN_READ) {
            unsigned int count = ReadDiscFile(a_buffer, a_size, m_file);
            if (count != a_size) {
                m_error = STREAM_END;
                return count;
            }
            return a_size;
        }
        m_error = STREAM_NOT_ALLOWED;
        return 0;
    }
    m_error = STREAM_NOT_OPEN;
    return 0;
}

// 0x80099328
int FileStream::Write(const void* a_buffer, int a_size) {
    if (m_file != 0) {
        if (m_flags & STREAM_CAN_WRITE) {
            unsigned int count = WriteDiscFile(a_buffer, a_size, m_file);
            if (count != a_size) {
                m_error = STREAM_WRITE_FAILED;
                return count;
            }
            return a_size;
        }
        m_error = STREAM_NOT_ALLOWED;
        return 0;
    }
    m_error = STREAM_NOT_OPEN;
    return 0;
}

// 0x800993BC
int FileStream::ReadAsync(void* a_buffer, int a_offset, int a_size) {
    if (m_file != 0) {
        if (m_flags & STREAM_CAN_READ_ASYNC) {
            return QueueDiscRead(a_buffer, a_offset, a_size, m_file);
        }
        m_error = STREAM_NOT_ALLOWED;
        return 0;
    }
    m_error = STREAM_NOT_OPEN;
    return 0;
}

// 0x80099424
int FileStream::CheckRead(int a_request, void* a_status) {
    return CheckDiscRead(a_request, a_status);
}

// 0x8009944C
int FileStream::Flush() {
    if (m_file != 0) {
        if (FlushDiscFile(m_file) == 0) {
            return 0;
        }
        m_error = STREAM_WRITE_FAILED;
        return -1;
    }
    m_error = STREAM_NOT_OPEN;
    return -1;
}

// 0x800994B0
// Does nothing
void InitArchives() {}
