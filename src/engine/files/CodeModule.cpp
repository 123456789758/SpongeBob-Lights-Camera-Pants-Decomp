// The file name is made up (the original's isn't known).
// Modules: code and data loaded from "rad0" files (sections, the symbols they export and import, and
// the pointers to patch), linked against each other through a hash table of symbols. The names are
// made up; the functions not named yet keep their address names.
#include "engine/files/CodeModule.h"
#include "engine/files/Streams.h"
#include "engine/macros.h"
#include <string.h>

// Looks up the symbols no module has (never set)
void* (*g_findExternalSymbol)(const char* a_name);
ModuleRegistry* g_modules;

// What the sections are allocated and freed with
void* (*g_allocSection)(const char* a_name, int a_size, unsigned int a_align) = AllocSection;
void (*g_freeSection)(const char* a_name, void* a_memory) = FreeSection;

// 0x80097604
// Keeps the address of the whole block just before the aligned one
void* AllocSection(const char* a_name, int a_size, unsigned int a_align) {
    if (a_align < 4) {
        a_align = 4;
    }
    char* block = new char[a_size + (a_align + 3)];
    char** aligned = (char**)((unsigned int)(block + (a_align + 3)) & ~(a_align - 1));
    aligned[-1] = block;
    return aligned;
}

// 0x8009765C
void FreeSection(const char* a_name, void* a_memory) {
    delete[] ((char**)a_memory)[-1];
}

// 0x80097680
CodeModule* LoadModule(Stream* a_stream, const char* a_name) {
    CodeModule* module = new CodeModule;
    if (module->Load(a_stream, a_name)) {
        ListLink* head = &g_modules->m_modules;
        module->m_link.m_prev = head;
        module->m_link.m_next = head->m_next;
        head->m_next->m_prev = &module->m_link;
        head->m_next = &module->m_link;
        return module;
    }
    delete module;
    return 0;
}

// 0x80097724
bool UnloadModule(CodeModule* a_module) {
    for (ListIterator<ListLink> it(&g_modules->m_modules); it.IsValid(); ++it) {
        if (it.m_node == &a_module->m_link) {
            a_module->m_link.m_next->m_prev = a_module->m_link.m_prev;
            a_module->m_link.m_prev->m_next = a_module->m_link.m_next;
            delete a_module;
            return true;
        }
    }
    return false;
}

// 0x800977BC
bool FreeModuleSections(CodeModule* a_module) {
    for (ListIterator<ListLink> it(&g_modules->m_modules); it.IsValid(); ++it) {
        if (it.m_node == &a_module->m_link) {
            return a_module->FreeSections();
        }
    }
    return false;
}

// 0x80097834
void* FindSymbolAddress(const char* a_name) {
    ModuleSymbol* symbol = g_modules->m_symbols.Find(a_name);
    if (symbol != 0) {
        return symbol->m_address;
    }
    if (g_findExternalSymbol != 0) {
        return g_findExternalSymbol(a_name);
    }
    return 0;
}

// 0x800978BC
void InitModules() {
    g_modules = new ModuleRegistry;
}

// 0x800978F4
void ShutdownModules() {
    delete g_modules;
    g_modules = 0;
}

// 0x80097924
ModuleRegistry::ModuleRegistry() : m_symbols(0x80) {
    m_modules.m_next = &m_modules;
    m_modules.m_prev = &m_modules;
}

// 0x80097964
ModuleRegistry::~ModuleRegistry() {
    ListLink* link = m_modules.m_next;
    while (link != &m_modules) {
        CodeModule* module = (CodeModule*)link;
        link = link->m_next;
        delete module;
    }
    m_modules.m_next = &m_modules;
    m_modules.m_prev = &m_modules;
    SymbolTable::Iterator it(&m_symbols);
    while (it.m_symbol != 0) {
        ModuleSymbol* symbol = m_symbols.RemoveAndAdvance(&it);
        symbol->~ModuleSymbol();
        MemFree(symbol);
    }
}

// 0x80097A70
CodeModule::CodeModule() {
    m_isLoaded = false;
    for (int i = 0; i < ARRAY_SIZE(m_sections); i++) {
        m_sections[i].m_memory = 0;
        m_sections[i].m_exports = 0;
        m_sections[i].m_isFreeable = false;
    }
}

// 0x80097BB0
CodeModule::~CodeModule() {
    Unload();
}

// A module file's header: "rad0", its size, and where its names, sections and commands are
struct ModuleFileHeader {
    /* 0x00 */ int m_magic;
    /* 0x04 */ char unk4;             // has to be 0, meaning unknown
    /* 0x05 */ char unk5;             // has to be ' ', meaning unknown
    /* 0x08 */ unsigned int m_size;
    /* 0x0C */ int m_namesOffset;
    /* 0x10 */ int m_sectionsOffset;  // the count, then the sections
    /* 0x14 */ int m_commandsOffset;
};

// A section in a module file
struct ModuleFileSection {
    /* 0x00 */ int m_index;
    /* 0x04 */ int m_isFreeable;
    /* 0x08 */ int m_nameOffset;
    /* 0x0C */ unsigned int m_align;
    /* 0x10 */ int m_offset;  // in the file
    /* 0x14 */ unsigned int m_size;
};

// A new symbol of the module: its name and where it is
static inline ModuleSymbol* MakeSymbol(const char* a_name, void* a_address, CodeModule* a_owner) {
    ModuleSymbol* symbol = (ModuleSymbol*)MemAlloc(sizeof(ModuleSymbol), 0);
    new (symbol) ModuleSymbol;
    symbol->m_name = a_name;
    symbol->m_sectionNext = 0;
    symbol->m_address = a_address;
    symbol->m_module = a_owner;
    return symbol;
}

// Adds a symbol of the module to the table. If the table has the name already, only an owner of NULL
// can change its address, and only that of another such symbol; NULL if it isn't added.
static inline ModuleSymbol* ExportSymbol(const char* a_names, int a_nameOffset, void* a_base, int a_offset,
                                         CodeModule* a_owner) {
    const char* name = a_names + a_nameOffset;
    void* address = (char*)a_base + a_offset;
    ModuleRegistry* modules = g_modules;
    ModuleSymbol* symbol = modules->m_symbols.Find(name);
    if (symbol != 0) {
        if (a_owner == 0) {
            if (symbol->m_module != 0) {
                symbol = 0;
            } else {
                symbol->m_address = address;
            }
        } else {
            symbol = 0;
        }
    } else {
        symbol = MakeSymbol(name, address, a_owner);
        modules->m_symbols.Add(symbol);
    }
    return symbol;
}

// 0x80097C24
bool CodeModule::Load(Stream* a_stream, const char*) {
    if (m_isLoaded) {
        return false;
    }
    char* data = 0;
    ModuleFileHeader header;
    if (a_stream->Read(&header, sizeof(header)) == sizeof(header) && header.m_magic == 'rad0' &&
        header.unk4 == 0 && header.unk5 == ' ') {
        header.m_size -= sizeof(header);
        data = new char[header.m_size];
        if (header.m_size == a_stream->Read(data, header.m_size)) {
            unsigned int i;
            unsigned int count = *(unsigned int*)&data[header.m_sectionsOffset - sizeof(header)];
            const char* names = &data[header.m_namesOffset - sizeof(header)];
            int* command = (int*)&data[header.m_commandsOffset - sizeof(header)];
            ModuleFileSection* entry =
                (ModuleFileSection*)&data[header.m_sectionsOffset - sizeof(header) + sizeof(int)];
            for (i = 0; i < count; i++) {
                Section* section = &m_sections[entry->m_index];
                section->m_isFreeable = entry->m_isFreeable != 0;
                section->m_name = names + entry->m_nameOffset;
                section->m_memory = static_cast<char*>(
                    g_allocSection(section->m_name.m_chars, entry->m_size, entry->m_align));
                if (section->m_memory == 0) {
                    //! @bug: a failed load leaks the sections allocated so far and leaves its symbols in the
                    //! table: the module is deleted, but Unload only frees a loaded one's. Only when there's no
                    //! memory left for a section, or the file can't be read
                    goto fail;
                }
                a_stream->Seek(entry->m_offset, 0);
                if (entry->m_size != a_stream->Read(section->m_memory, entry->m_size)) {
                    goto fail;
                }
                entry++;
            }
            bool done = false;
            while (!done) {
                int tag = *command++;
                switch (tag) {
                case 'ptch': {
                    // Adds a section's address to words in another
                    int toIndex = command[0];
                    int fromIndex = command[1];
                    unsigned int patchCount = command[2];
                    command += 3;
                    Section* to = &m_sections[toIndex];
                    Section* from = &m_sections[fromIndex];
                    for (unsigned int i = 0; i < patchCount; i++) {
                        int offset = *command++;
                        *(int*)(to->m_memory + offset) += (int)from->m_memory;
                    }
                    break;
                }
                case 'expl': {
                    int index = command[0];
                    unsigned int symbolCount = command[1];
                    command += 2;
                    Section* section = &m_sections[index];
                    for (unsigned int i = 0; i < symbolCount; i++) {
                        int nameOffset = command[0];
                        int offset = command[1];
                        command += 2;
                        ModuleSymbol* symbol = ExportSymbol(names, nameOffset, section->m_memory, offset, this);
                        if (symbol != 0) {
                            symbol->m_sectionNext = section->m_exports;
                            section->m_exports = symbol;
                        }
                    }
                    break;
                }
                case 'impl': {
                    int index = command[0];
                    unsigned int symbolCount = command[1];
                    command += 2;
                    Section* section = &m_sections[index];
                    for (unsigned int i = 0; i < symbolCount; i++) {
                        int nameOffset = command[0];
                        int offset = command[1];
                        command += 2;
                        *(void**)(section->m_memory + offset) = FindSymbolAddress(names + nameOffset);
                    }
                    break;
                }
                case 'done':
                    done = true;
                    break;
                default:
                    goto fail;
                }
            }
            m_isLoaded = true;
            if (data != 0) {
                // new[] but delete, here and below (harmless: both operator deletes do the same)
#if AVOID_UB
                delete[] data;
#else
                delete data;
#endif
            }
            return true;
        }
    }
fail:
#if FIX_BUGS
    // Frees what was loaded so far and takes its symbols out of the table
    m_isLoaded = true;
    Unload();
#endif
    if (data != 0) {
#if AVOID_UB
        delete[] data;
#else
        delete data;
#endif
    }
    return false;
}

// 0x8009817C
bool CodeModule::Unload() {
    if (m_isLoaded) {
        for (int i = 0; i < ARRAY_SIZE(m_sections); i++) {
            Section* section = &m_sections[i];
            ModuleSymbol* symbol = section->m_exports;
            while (symbol != 0) {
                ModuleSymbol* next = symbol->m_sectionNext;
                g_modules->RemoveSymbol(symbol->m_name.m_chars, this);
                symbol = next;
            }
            section->m_exports = 0;
            if (section->m_memory != 0) {
                g_freeSection(section->m_name.m_chars, section->m_memory);
                section->m_memory = 0;
            }
        }
        m_isLoaded = false;
        return true;
    }
    return false;
}

// 0x80098288
bool CodeModule::FreeSections() {
    if (m_isLoaded) {
        for (int i = 0; i < ARRAY_SIZE(m_sections); i++) {
            Section* section = &m_sections[i];
            if (section->m_isFreeable) {
                ModuleSymbol* symbol = section->m_exports;
                while (symbol != 0) {
                    ModuleSymbol* next = symbol->m_sectionNext;
                    g_modules->RemoveSymbol(symbol->m_name.m_chars, this);
                    symbol = next;
                }
                section->m_exports = 0;
                if (section->m_memory != 0) {
                    g_freeSection(section->m_name.m_chars, section->m_memory);
                    section->m_memory = 0;
                }
            }
        }
        return true;
    }
    return false;
}

// 0x80098398
SymbolTable::SymbolTable(int a_size) {
    m_bucketCount = a_size;
    m_buckets = new ModuleSymbol*[a_size];
    for (int i = m_bucketCount; i-- != 0;) {
        m_buckets[i] = 0;
    }
    m_count = 0;
}

// 0x80098408
SymbolTable::~SymbolTable() {
    delete[] m_buckets;
}

// 0x8009845C
ModuleSymbol* SymbolTable::Add(ModuleSymbol* a_symbol) {
    ModuleSymbol** link;
    for (link = &m_buckets[Hash(a_symbol->m_name.m_chars) & (m_bucketCount - 1)]; *link != 0;
         link = &(*link)->m_hashNext) {
        int order = strcmp(a_symbol->m_name.m_chars, (*link)->m_name.m_chars);
        if (order == 0) {
            return *link;
        }
        if (order < 0) {
            break;
        }
    }
    a_symbol->m_hashNext = *link;
    *link = a_symbol;
    m_count++;
    return 0;
}

// 0x80098528
ModuleSymbol* SymbolTable::Remove(ModuleSymbol* a_symbol) {
    ModuleSymbol** link = &m_buckets[Hash(a_symbol->m_name.m_chars) & (m_bucketCount - 1)];
    for (; *link != 0; link = &(*link)->m_hashNext) {
        if (a_symbol == *link) {
            *link = a_symbol->m_hashNext;
            m_count--;
            return a_symbol;
        }
    }
    return 0;
}

// 0x800985A8
ModuleSymbol* SymbolTable::Find(const String& a_name) {
    for (ModuleSymbol* symbol = m_buckets[Hash(a_name.m_chars) & (m_bucketCount - 1)]; symbol != 0;
         symbol = symbol->m_hashNext) {
        int order = strcmp(symbol->m_name.m_chars, a_name.m_chars);
        if (order == 0) {
            return symbol;
        }
        if (order > 0) {
            return 0;
        }
    }
    return 0;
}

// 0x80098654
ModuleSymbol* SymbolTable::RemoveAndAdvance(Iterator* a_it) {
    if (a_it->m_symbol != 0) {
        ModuleSymbol* symbol = a_it->m_symbol;
        a_it->Next();
        return Remove(symbol);
    }
    return 0;
}
