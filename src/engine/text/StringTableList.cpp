// The file name is made up (the original's isn't known).
// The list of loaded string tables: loading and unloading them by name, and looking text up in all
// of them. The names are made up; the functions not named yet keep their address names.
#include "engine/objects/GameObject.h"
#include "engine/text/StringTable.h"
#include "engine/physics/StaticCollisionMesh.h"
#include "engine/objects/parts/Module.h"
#include "engine/memory/EngineHeap.h"
#include "engine/files/Streams.h"
#include <string.h>

StringTableList* g_stringTables;

// 0x8006DD1C
void InitStringTables() {
    g_stringTables = new StringTableList;
}

// Where an iteration is: a table's link and the list's head (nothing until it's given them)
struct StringTableIterPos {
    StringTableIterPos() {
        m_link = 0;
        m_head = 0;
    }

    /* 0x00 */ StringTableLink* m_link;
    /* 0x04 */ StringTableLink* m_head;
};

// Goes through the list of loaded tables
struct StringTableIter : public StringTableIterPos {
    StringTableIter(StringTableLink* a_link, StringTableLink* a_head) {
        m_link = a_link;
        m_head = a_head;
    }
    bool IsValid() const {
        const StringTableIter* it = this;
        StringTableLink* end = it->m_head;
        return end != 0 && it->m_link != end;
    }
    LoadedStringTable* Get() const { return (LoadedStringTable*)m_link; }
    StringTableIter& Next() {
        m_link = Get()->m_next;
        return *this;
    }
};

// Drops a user of a table (freeing it with the last one)
static inline void ReleaseTable(LoadedStringTable* a_table) {
    if (--a_table->m_refCount == 0) {
        delete a_table;
    }
}

inline StringTableList::~StringTableList() {
    while (m_next != this) {
        ReleaseTable((LoadedStringTable*)m_next);
    }
}

// 0x8006DD54
void ShutdownStringTables() {
    if (g_stringTables != 0) {
        delete g_stringTables;
        g_stringTables = 0;
    }
}

static inline void PushBack(StringTableLink* a_list, StringTableLink* a_link) {
    a_link->m_prev = a_list->m_prev;
    a_link->m_next = a_list;
    a_list->m_prev->m_next = a_link;
    a_list->m_prev = a_link;
}

// 0x8006DDC0
bool LoadStringTable(const char* a_name) {
    String path(a_name);
    path.FixSlashes(true);
    for (StringTableIter it(g_stringTables->m_next, g_stringTables); it.IsValid(); it.Next()) {
        LoadedStringTable* table = it.Get();
        if (strcmp(table->m_path.m_chars, path.m_chars) == 0) {
            table->m_refCount++;
            return true;
        }
    }
    LoadedStringTable* table = new LoadedStringTable;
    table->m_table = new StringTable;
    PushBack(g_stringTables, table);
    if (table->m_table->Load(path.m_chars)) {
        table->m_path = path;
        return true;
    }
    ReleaseTable(table);
    return false;
}

// 0x8006DF34
bool UnloadStringTable(const char* a_name) {
    String path(a_name);
    path.FixSlashes(true);
    for (StringTableIter it(g_stringTables->m_next, g_stringTables); it.IsValid(); it.Next()) {
        LoadedStringTable* table = it.Get();
        if (strcmp(table->m_path.m_chars, path.m_chars) == 0) {
            ReleaseTable(table);
            return true;
        }
    }
    return false;
}

// 0x8006E018
bool GetTableString(const char* a_name, const unsigned short** a_text, StringArray* a_waves) {
    unsigned int id;
    if (ParseStringId(a_name, &id)) {
        return GetTableStringById(id, a_text, a_waves);
    }
    *a_text = 0;
    return false;
}

// 0x8006E07C
bool GetTableStringById(unsigned int a_id, const unsigned short** a_text, StringArray* a_waves) {
    for (StringTableIter it(g_stringTables->m_next, g_stringTables); it.IsValid(); it.Next()) {
        if (it.Get()->m_table->GetText(a_id, a_text, a_waves)) {
            return true;
        }
    }
    *a_text = 0;
    return false;
}

// 0x8006E144
bool GetTableStringAndValue(const char* a_name, const unsigned short** a_text, float* a_scale) {
    unsigned int id;
    if (ParseStringId(a_name, &id)) {
        for (StringTableIter it(g_stringTables->m_next, g_stringTables); it.IsValid(); it.Next()) {
            if (it.Get()->m_table->GetTextAndValue(id, a_text, a_scale)) {
                return true;
            }
        }
    }
    *a_text = 0;
    return false;
}

// 0x8006E210
String GetTableString8(const char* a_name) {
    const unsigned short* text = 0;
    if (!GetTableString(a_name, &text, 0)) {
        return String(a_name);
    }
    int length = 0;
    for (const unsigned short* cursor = text; *cursor != 0; cursor++, length++) {
    }
    if (length > 0) {
        String result;
        char* chars = result.GetBufferSetLength(length);
        for (int i = 0; i < length; i++) {
            chars[i] = text[i];
        }
        result.ReleaseBuffer(-1);
        return result;
    }

    return String::EmptyString();
}

// 0x8006E47C
LoadedStringTable::LoadedStringTable() {
    m_table = 0;
    m_refCount = 1;
    m_prev = 0;
    m_next = 0;
}

// 0x8006E4B0
LoadedStringTable::~LoadedStringTable() {
    if (m_table != 0) {
        delete m_table;
        m_table = 0;
    }
    if (m_next != 0) {
        m_next->m_prev = m_prev;
        m_prev->m_next = m_next;
        m_prev = 0;
        m_next = 0;
    }
}
