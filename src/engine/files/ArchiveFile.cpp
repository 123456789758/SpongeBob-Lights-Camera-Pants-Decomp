// The file name is made up (the original's isn't known).
// The open archives, and a file on the disc that may be inside one of them. The names are made up;
// the functions not named yet keep their address names.
#include "engine/files/Streams.h"
#include "engine/memory/EngineHeap.h"
#include "engine/files/DiscFile.h"
#if FASTER_LOADING
#include "engine/files/DiscCache.h"
#endif
#include <string.h>

// The archives
Array<Archive*> g_archives;

// 0x800994B4
void FreeArchives() {
    for (unsigned int i = 0; i < g_archives.m_size; i++) {
        delete g_archives[i];
    }
    g_archives.Clear();
}

// 0x80099558
Archive* OpenArchive(const char* a_name) {
    Archive* archive = new Archive;
    if (archive->Load(a_name)) {
        g_archives.Add(archive);
        return archive;
    }
    delete archive;
    return 0;
}

// 0x80099614
bool CloseArchive(Archive* a_archive) {
    for (unsigned int i = 0; i < g_archives.m_size; i++) {
        if (g_archives[i] == a_archive) {
            delete g_archives[i];
            g_archives.EraseOrdered(i);
            return true;
        }
    }
    return false;
}

// A file's name as the archives have it (lower case, forward slashes)
static inline void NormalizePath(String& a_path) {
    a_path.ToLower();
    a_path.Replace('\\', '/');
}

// 0x800996DC
// The name of the archive holding the file, or else the name itself
String GetArchiveName(const char* a_name) {
    String path(a_name);
    NormalizePath(path);
    for (int i = g_archives.m_size; i-- != 0;) {
        if (g_archives[i]->m_directory.Find(path) != 0) {
            return g_archives[i]->m_name;
        }
    }
    return a_name;
}

// 0x800997A8
// Returns the file's offset in its archive (0 if it's in none). a_order gets that plus the sizes of
// the archives whose names come first, to sort reads by.
int GetFileDiscOrder(const char* a_name, unsigned int* a_order) {
    String path(a_name);
    NormalizePath(path);
    for (int i = g_archives.m_size; i-- != 0;) {
        ArchiveEntry* info = g_archives[i]->m_directory.Find(path);
        if (info != 0) {
            if (a_order != 0) {
                String archive(g_archives[i]->m_name);
                int sizeBefore = 0;
                for (int j = 0; j < g_archives.m_size; j++) {
                    if (i != j) {
                        String other(g_archives.m_data[j]->m_name);
                        if (strcmp(other.m_chars, archive.m_chars) < 0) {
                            sizeBefore += g_archives.m_data[j]->m_totalSize;
                        }
                    }
                }
                *a_order = sizeBefore + info->m_offset;
            }
            return info->m_offset;
        }
    }
    return 0;
}

// 0x80099910
ArchiveFile::ArchiveFile() {
    m_file = 0;
    m_start = 0;
    m_size = 0;
    m_flags = 0;
#if FASTER_LOADING
    m_useDiscCache = false;
#endif
}

// 0x8009994C
ArchiveFile::~ArchiveFile() {
    if (m_file != 0) {
        Close();
    }
}

// 0x800999C8
// Opens a file, in an archive if one has it: a_mode is ARCHIVE_OPEN_
bool ArchiveFile::Open(const char* a_name, unsigned int a_mode) {
    Close();
    String path(a_name);
    NormalizePath(path);
    for (int i = g_archives.m_size; i-- != 0;) {
        ArchiveEntry* info = g_archives[i]->m_directory.Find(path);
        if (info != 0) {
            m_start = info->m_offset;
            m_size = info->m_size;
            a_name = g_archives[i]->m_name.m_chars;
            break;
        }
    }
    if (a_mode & ARCHIVE_OPEN_ASYNC) {
        m_file = OpenDiscFileAsync(a_name);
#if FASTER_LOADING
        if (m_file != 0 && m_useDiscCache) {
            ((DiscFile*)m_file)->m_cacheArea = DiscCache::GetArea(a_name);
        }
#endif
        m_flags |= STREAM_UNK40000000 | STREAM_CAN_GET_SIZE | STREAM_CAN_READ_ASYNC;
    } else if (a_mode & ARCHIVE_OPEN_READ) {
        m_file = OpenDiscFile(a_name, FILE_OPEN_READ);
        m_flags |= STREAM_UNK40000000 | STREAM_CAN_READ | STREAM_CAN_GET_SIZE | STREAM_CAN_SEEK | STREAM_CAN_TELL;
    } else {
        return false;
    }
    if (m_file != 0) {
        if (m_start == 0) {
            m_size = GetDiscFileSize(m_file);
        } else if (!(m_flags & STREAM_CAN_READ_ASYNC)) {
            SeekDiscFile(m_file, m_start, 0);
        }
        m_error = STREAM_OK;
        return true;
    }
    m_error = STREAM_OPEN_FAILED;
    m_flags = 0;
    return false;
}

// 0x80099B60
void ArchiveFile::Close() {
    if (m_file != 0) {
        CloseDiscFile(m_file);
        m_file = 0;
    }
    m_error = STREAM_NOT_OPEN;
    m_start = 0;
    m_size = 0;
    m_flags = 0;
}

// 0x80099BB8
int ArchiveFile::Seek(int a_offset, int a_whence) {
    if (m_file != 0) {
        if (m_flags & STREAM_CAN_SEEK) {
            if (m_start != 0) {
                if (a_whence == 0) {
                    a_offset += m_start;
                } else if (a_whence == 2) {
                    a_whence = 0;
                    //! @bug: from the end, this adds the offset where SeekDiscFile (for files outside
                    //! an archive) subtracts it (nothing uses this)
#if FIX_BUGS
                    a_offset = m_size - a_offset;
#else
                    a_offset = m_size + a_offset;
#endif
                    a_offset = m_start + a_offset;
                } else if (a_whence != 1) {
                    m_error = STREAM_BAD_WHENCE;
                    return -1;
                }
                int result = SeekDiscFile(m_file, a_offset, a_whence);
                int pos = TellDiscFile(m_file) - m_start;
                if (pos < 0) {
                    result = SeekDiscFile(m_file, m_start, 0);
                } else if (pos > m_size) {
                    result = SeekDiscFile(m_file, m_start + m_size, 0);
                    m_error = STREAM_END;
                }
                return result;
            }
            return SeekDiscFile(m_file, a_offset, a_whence);
        }
        m_error = STREAM_NOT_ALLOWED;
        return -1;
    }
    m_error = STREAM_NOT_OPEN;
    return -1;
}

// 0x80099CD8
int ArchiveFile::Tell() {
    if (m_file != 0) {
        if (m_flags & STREAM_CAN_TELL) {
            return TellDiscFile(m_file) - m_start;
        }
        m_error = STREAM_NOT_ALLOWED;
        return -1;
    }
    m_error = STREAM_NOT_OPEN;
    return -1;
}

// 0x80099D44
int ArchiveFile::GetSize() {
    return m_size;
}

// 0x80099D4C
int ArchiveFile::Read(void* a_buffer, int a_size) {
    if (m_file != 0) {
        if (m_flags & STREAM_CAN_READ) {
            if (m_start != 0) {
                int pos = TellDiscFile(m_file) - m_start;
                int excess = a_size + pos - m_size;
                if (excess > 0) {
                    a_size -= excess;
                    m_error = STREAM_END;
                }
                ReadDiscFile(a_buffer, a_size, m_file);
                return a_size;
            }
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

// 0x80099E3C
int ArchiveFile::Write(const void* a_buffer, int a_size) {
    m_error = STREAM_NOT_ALLOWED;
    return 0;
}

// 0x80099E4C
int ArchiveFile::ReadAsync(void* a_buffer, int a_offset, int a_size) {
    if (m_file != 0) {
        if (m_flags & STREAM_CAN_READ_ASYNC) {
            int excess = a_offset + a_size - m_size;
            if (excess > 0) {
                a_size -= excess;
                a_size = (a_size + 31) & ~31;  // the disc reads multiples of 32
            }
            return QueueDiscRead(a_buffer, a_offset + m_start, a_size, m_file);
        }
        m_error = STREAM_NOT_ALLOWED;
        return 0;
    }
    m_error = STREAM_NOT_OPEN;
    return 0;
}

// 0x80099EDC
int ArchiveFile::CheckRead(int a_request, void* a_status) {
    return CheckDiscRead(a_request, a_status);
}

// 0x80099F04
int ArchiveFile::Flush() {
    return 0;
}

// 0x80099F0C
ArchiveEntry* ArchiveDirectory::Find(const String& a_name) {
    unsigned int hash = Hash(a_name.m_chars);
    for (Node** link = &m_buckets[(m_bucketCount - 1) & hash]; *link != 0; link = &(*link)->m_next) {
        int order = strcmp((*link)->m_name.m_chars, a_name.m_chars);
        if (order == 0) {
            return &(*link)->m_entry;
        }
        if (order > 0) {
            return 0;
        }
    }
    return 0;
}
