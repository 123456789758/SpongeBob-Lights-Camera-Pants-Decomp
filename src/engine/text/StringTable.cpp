// The file name is made up (the original's isn't known).
// String tables: .stb files of 16-bit text (and the names of the sounds that go with it), looked up
// by "group-number" ids. The names are made up; the functions not named yet keep their address
// names.
#include "engine/objects/GameObject.h"
#include "engine/text/StringTable.h"
#include "engine/physics/StaticCollisionMesh.h"
#include "engine/objects/parts/Module.h"
#include "engine/memory/EngineHeap.h"
#include "engine/files/Streams.h"
#include <stdio.h>
#include <string.h>

// Reads words, half words and bytes (the first two turned round if the file's the other way
// round)
static inline StreamBuffer& operator>>(StreamBuffer& a_reader, unsigned int& a_value) {
    a_reader.Read(&a_value, 4);
    if (a_reader.m_swapBytes != 0) {
        a_value = (a_value << 24) | ((a_value & 0xFF00) << 8) | ((a_value >> 8) & 0xFF00) | (a_value >> 24);
    }
    return a_reader;
}

static inline StreamBuffer& operator>>(StreamBuffer& a_reader, unsigned short& a_value) {
    a_reader.Read(&a_value, 2);
    if (a_reader.m_swapBytes != 0) {
        a_value = (a_value << 8) | ((unsigned int)a_value >> 8);
    }
    return a_reader;
}

static inline StreamBuffer& operator>>(StreamBuffer& a_reader, unsigned char& a_value) {
    a_reader.Read(&a_value, 1);
    return a_reader;
}

static inline StreamBuffer& operator>>(StreamBuffer& a_reader, float& a_value) {
    return a_reader >> (unsigned int&)a_value;
}

// Reads a_length 16-bit characters
static inline void ReadText(StreamBuffer& a_reader, unsigned short* a_chars, unsigned int a_length) {
    for (unsigned int i = 0; i < a_length; i++) {
        a_reader >> *a_chars;
        a_chars++;
    }
}

// 0x8006D244
StringTable::StringTable() {
    m_entryCount = 0;
    m_text = 0;
    m_waveNames = 0;
    m_entries = 0;
}

// 0x8006D25C
StringTable::~StringTable() {
    if (m_text != 0) {
        delete[] (char*)m_text;  // allocated as bytes
        m_text = 0;
    }
    if (m_waveNames != 0) {
        delete[] m_waveNames;
        m_waveNames = 0;
    }
    if (m_entries != 0) {
        delete[] m_entries;
        m_entries = 0;
    }
}

// 0x8006D2F0
bool StringTable::GetText(unsigned int a_id, const unsigned short** a_text,
                          StringArray* a_waves) {
    StringTableEntry* entry = FindEntry(a_id);
    if (entry != 0) {
        if (a_text != 0) {
            *a_text = &m_text[entry->m_textOffset];
        }
        if (a_waves != 0) {
            unsigned short count = entry->m_waveCount;
            if (count != 0) {
                const char* name = &m_waveNames[entry->m_waveOffset];
                for (int i = 0; i < count; i++) {
                    a_waves->Add(name);
                    name += strlen(name) + 1;
                }
            }
        }
        return true;
    }
    if (a_text != 0) {
        *a_text = 0;
    }
    return false;
}

// 0x8006D408
bool StringTable::GetTextAndValue(unsigned int a_id, const unsigned short** a_text, float* a_scale) {
    StringTableEntry* entry = FindEntry(a_id);
    if (entry != 0) {
        if (a_text != 0) {
            *a_text = &m_text[entry->m_textOffset];
        }
        *a_scale = entry->m_textScale;
        return true;
    }
    if (a_text != 0) {
        *a_text = 0;
    }
    return false;
}

// 0x8006D494
bool StringTable::Load(const char* a_name) {
    m_entryCount = 0;
    if (m_text != 0) {
        delete[] (char*)m_text;  // allocated as bytes
        m_text = 0;
    }
    if (m_waveNames != 0) {
        delete[] m_waveNames;
        m_waveNames = 0;
    }
    if (m_entries != 0) {
        delete[] m_entries;
        m_entries = 0;
    }
    ArchiveFile file;
    if (!file.Open(a_name, ARCHIVE_OPEN_READ)) {
        return false;
    }
    StreamBuffer reader(&file, false, 0x1000, 0);
    // Every chunk starts with its tag and size (the first has the number of entries too)
    unsigned int magic;
    unsigned int size;
    unsigned int count;
    reader >> magic >> size >> count;
    if (magic != 'stab') {
        return false;
    }
    // The entries
    m_entryCount = count;
    m_entries = new StringTableEntry[m_entryCount];
    for (int i = 0; i < m_entryCount; i++) {
        unsigned int id;
        unsigned int offset;
        unsigned char waves;
        unsigned char pad;
        unsigned short waveOffset;
        float scale;
        reader >> id >> offset >> waves >> pad >> waveOffset >> scale;
        m_entries[i].m_id = id;
        m_entries[i].m_textOffset = offset;
        m_entries[i].m_waveCount = waves;
        m_entries[i].m_waveOffset = waveOffset;
        m_entries[i].m_textScale = scale;
    }
    // The text
    reader.Align(4, 0);
    reader >> magic >> count;
    if (magic != 'strs') {
        return false;
    }
    m_text = (unsigned short*)new char[count & ~1];
    ReadText(reader, m_text, count >> 1);
    // The sound names
    reader.Align(4, 0);
    reader >> magic >> count;
    if (magic != 'wavs') {
        return false;
    }
    m_waveNames = new char[count];
    reader.Read(m_waveNames, count);
    return true;
}

// 0x8006DBF8
StringTableEntry* StringTable::FindEntry(unsigned int a_id) {
    int low = 0;
    int high = m_entryCount - 1;
    while (high >= low) {
        int middle = (low + high) / 2;
        StringTableEntry* entry = &m_entries[middle];
        if (a_id == entry->m_id) {
            return entry;
        }
        if (a_id < entry->m_id) {
            high = middle - 1;
        } else {
            low = middle + 1;
        }
    }
    return 0;
}

// 0x8006DC58
bool ParseStringId(const char* a_name, unsigned int* a_id) {
    int group;
    unsigned int number;
    if (sscanf(a_name, "%d-%d", &group, &number) == 2) {
        *a_id = (group << 16) | (number & 0xFFFF);
        return true;
    }
    return false;
}

// 0x8006DCBC
int CopyWideString(unsigned short* a_out, const unsigned short* a_text) {
    int length;
    for (length = 0; a_text[length] != 0; length++) {
        a_out[length] = a_text[length];
    }
    a_out[length] = 0;
    return length;
}

// 0x8006DCF8
int WideStringLength(const unsigned short* a_text) {
    int length = 0;
    for (; *a_text != 0; a_text++, length++) {
    }
    return length;
}
