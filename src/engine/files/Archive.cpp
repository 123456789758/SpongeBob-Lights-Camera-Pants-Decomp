// The file name is made up (the original's isn't known).
// An archive's table of contents, read from the archive's start: a hash table from the names of the
// files in it to where they are and how big. The names are made up; the functions not named yet
// keep their address names.
#include "engine/memory/EngineHeap.h"
#include "engine/files/Streams.h"
#include <stdlib.h>
#include <string.h>
#include <new>

// 0x80096234
Archive::Archive() : m_directory(0x80) {}

// 0x80096284
Archive::~Archive() {
    m_directory.Clear();
}

// The archive's header, and each file's entry in it
struct ArchiveHeader {
    /* 0x00 */ int m_magic;  // 'pack'
    /* 0x04 */ int unk4;     // never read, 0 in all the game's archives
    /* 0x08 */ int m_tableSize;  // of the header and table
    /* 0x0C */ int m_fileSize;
    /* 0x10 */ int m_namesOffset;
    /* 0x14 */ unsigned int m_fileCount;
};

struct ArchiveFileInfo {
    /* 0x00 */ int m_nameOffset;  // from the names' start
    /* 0x04 */ int m_offset;
    /* 0x08 */ int m_size;
};

// 0x800962F0
bool Archive::Load(const char* a_name) {
    ArchiveFile file;
    if (file.Open(a_name, ARCHIVE_OPEN_READ)) {
        unsigned int base = file.m_start;  // not 0 if this archive is in another one
        ArchiveHeader header;
        if (file.Read(&header, sizeof(header)) != sizeof(header)) {
            return false;
        }
        ArchiveFileInfo* entry;
        ArchiveFileInfo* entries;
        unsigned int size = header.m_tableSize - sizeof(header);
        entries = (ArchiveFileInfo*)malloc(size);
        if (size != file.Read(entries, size)) {
            free(entries);
            return false;
        }
        entry = entries;
        const char* names = (const char*)entries + (header.m_namesOffset - sizeof(header));
        m_totalSize = 0;
        for (unsigned int i = 0; i < header.m_fileCount; entry++, i++) {
            String key;
            ArchiveEntry info;
            info.m_offset = base + entry->m_offset;
            info.m_size = entry->m_size;
            key = names + entry->m_nameOffset;
            m_directory.Add(key, info);
            m_totalSize += info.m_size;
        }
        free(entries);

        // An archive in another one goes under that one's name
        m_name = base != 0 ? GetArchiveName(a_name) : String(a_name);
        return true;
    }
    return false;
}

// 0x800964E4
ArchiveDirectory::ArchiveDirectory(int a_size) {
    m_bucketCount = a_size;
    m_buckets = new Node*[a_size];
    for (int i = m_bucketCount; i-- != 0;) {
        m_buckets[i] = 0;
    }
    m_count = 0;
}

// 0x80096554
ArchiveDirectory::~ArchiveDirectory() {
    Clear();
    delete[] m_buckets;
}

// 0x800965AC
// Adds a file (false if it's there already); the chains are kept in name order
bool ArchiveDirectory::Add(const String& a_name, const ArchiveEntry& a_info) {
    unsigned int hash = Hash(a_name.m_chars);
    Node** link;
    for (link = &m_buckets[(m_bucketCount - 1) & hash]; *link != 0; link = &(*link)->m_next) {
        int order = strcmp(a_name.m_chars, (*link)->m_name.m_chars);
        if (order == 0) {
            return false;
        }
        if (order < 0) {
            break;
        }
    }
    Node* node = new (MemAlloc(sizeof(Node), 0)) Node;
    node->m_name = a_name;
    node->m_entry = a_info;
    node->m_next = *link;
    *link = node;
    m_count++;
    return true;
}

// 0x800966B8
void ArchiveDirectory::Clear() {
    for (int i = m_bucketCount; i-- != 0;) {
        Node* node = m_buckets[i];
        while (node != 0) {
            Node* next = node->m_next;
            node->~Node();
            MemFree(node);
            node = next;
        }
        m_buckets[i] = 0;
    }
    m_count = 0;
}
