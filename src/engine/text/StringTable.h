#ifndef ENGINE_STRINGTABLE_H
#define ENGINE_STRINGTABLE_H

// The file name is made up (the original's isn't known).
// The string tables (.stb files, StringTable.cpp) and the list of the loaded ones
// (StringTableList.cpp). The names are made up; unknown things keep their address names.

#include "engine/sound/StringArray.h"
#include "engine/util/SharedString.h"

// A string's entry in a table: its id (group in the high half), text, sound names and text scale
struct StringTableEntry {
    /* 0x00 */ unsigned int m_id;
    /* 0x04 */ unsigned int m_textOffset;
    /* 0x08 */ unsigned char m_waveCount;
    /* 0x0A */ unsigned short m_waveOffset;
    /* 0x0C */ float m_textScale;
};

// A string table (a .stb file): its entries sorted by id, their text (in 16-bit characters) and
// their sound names
class StringTable {
public:
    StringTable();
    ~StringTable();
    // Gets a string's text (and sound names, if a_waves); false if it isn't in the table
    bool GetText(unsigned int a_id, const unsigned short** a_text, StringArray* a_waves);
    // Gets its text and text scale
    bool GetTextAndValue(unsigned int a_id, const unsigned short** a_text, float* a_scale);
    bool Load(const char* a_name);  // loads the file
    StringTableEntry* FindEntry(unsigned int a_id);  // NULL if none

    /* 0x00 */ int m_entryCount;
    /* 0x04 */ unsigned short* m_text;
    /* 0x08 */ char* m_waveNames;
    /* 0x0C */ StringTableEntry* m_entries;
};

// A link in the list of loaded string tables
struct StringTableLink {
    /* 0x00 */ StringTableLink* m_next;
    /* 0x04 */ StringTableLink* m_prev;
};

// The list's head (pointing at itself when the list is empty)
struct StringTableList : public StringTableLink {
    StringTableList() {
        m_next = this;
        m_prev = this;
    }
    // Lets go of every table (StringTableList.cpp)
    ~StringTableList();
};

// A loaded string table (counted: it's freed when the last user lets go)
struct LoadedStringTable : public StringTableLink {
    LoadedStringTable();
    ~LoadedStringTable();

    /* 0x08 */ String m_path;
    /* 0x0C */ StringTable* m_table;
    /* 0x10 */ int m_refCount;
};

// The string table list: makes it and frees it
void InitStringTables();
void ShutdownStringTables();
// Loads a string table (or counts another user of it), and lets go of it
bool LoadStringTable(const char* a_name);
bool UnloadStringTable(const char* a_name);
// Reads an id written "group-number"
bool ParseStringId(const char* a_name, unsigned int* a_id);
// Copy and length of a 16-bit string (both return the length)
int CopyWideString(unsigned short* a_out, const unsigned short* a_string);
int WideStringLength(const unsigned short* a_string);
// A string's text and sound names, by name or id
bool GetTableString(const char* a_name, const unsigned short** a_text, StringArray* a_waves);
bool GetTableStringById(unsigned int a_id, const unsigned short** a_text, StringArray* a_waves);
// Its text and text scale
bool GetTableStringAndValue(const char* a_name, const unsigned short** a_text, float* a_scale);
// Its text in 8 bits (a_name itself if it's in no table)
String GetTableString8(const char* a_name);

#endif
