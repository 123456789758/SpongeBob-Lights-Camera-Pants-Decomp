#ifndef ENGINE_CODEMODULE_H
#define ENGINE_CODEMODULE_H

// The file name is made up (the original's isn't known).
// Modules of code and data loaded at run time (CodeModule.cpp). The names are made up; the functions
// not named yet keep their address names.

#include "engine/EngineTypes.h"
#include "engine/util/SharedString.h"

class Stream;
class CodeModule;

void* MemAlloc(int a_size, int);
void MemFree(void* a_memory);

// A symbol a module exports
struct ModuleSymbol {
    ModuleSymbol() {
        m_sectionNext = 0;
        m_module = 0;
    }

    /* 0x00 */ ModuleSymbol* m_hashNext;
    /* 0x04 */ String m_name;
    /* 0x08 */ void* m_address;
    /* 0x0C */ ModuleSymbol* m_sectionNext;  // the next one the same section exports
    /* 0x10 */ CodeModule* m_module;
};

// A hash table of the symbols, by name
class SymbolTable {
public:
    struct Iterator {
        Iterator(SymbolTable* a_table) {
            unsigned int bucket = 0;
            ModuleSymbol* symbol = 0;
            while (symbol == 0 && bucket < a_table->m_bucketCount) {
                symbol = a_table->m_buckets[bucket++];
            }
            m_table = a_table;
            m_symbol = symbol;
            m_bucket = bucket;
        }
        // Moves on to the next symbol
        void Next() {
            if (m_symbol != 0) {
                m_symbol = m_symbol->m_hashNext;
            }
            while (m_symbol == 0 && m_bucket < m_table->m_bucketCount) {
                m_symbol = m_table->m_buckets[m_bucket++];
            }
        }

        /* 0x00 */ SymbolTable* m_table;
        /* 0x04 */ ModuleSymbol* m_symbol;
        /* 0x08 */ unsigned int m_bucket;  // the next to look in
    };

    SymbolTable(int a_size);
    ~SymbolTable();
    // Adds it and returns NULL, or returns the symbol of its name already there
    ModuleSymbol* Add(ModuleSymbol* a_symbol);
    // Takes it out (NULL if it isn't in it)
    ModuleSymbol* Remove(ModuleSymbol* a_symbol);
    // The symbol of the given name (NULL if there's none)
    ModuleSymbol* Find(const String& a_name);
    // Takes out the iterator's symbol and moves it on
    ModuleSymbol* RemoveAndAdvance(Iterator* a_it);

    /* 0x00 */ ModuleSymbol** m_buckets;
    /* 0x04 */ unsigned int m_count;
    /* 0x08 */ unsigned int m_bucketCount;
};

// A module: code and data loaded from a "rad0" file, in up to 8 sections, linked against the other
// modules' symbols
class CodeModule {
public:
    // 0x80097B3C, 0x80097B94: Section's destructor and constructor, made by the compiler
    struct Section {
        /* 0x00 */ char* m_memory;
        /* 0x04 */ ModuleSymbol* m_exports;
        /* 0x08 */ bool m_isFreeable;  // can be freed on its own
        /* 0x0C */ String m_name;
    };

    CodeModule();
    ~CodeModule();
    // Loads it from the stream
    bool Load(Stream* a_stream, const char* a_name);
    // Frees every section
    bool Unload();
    // Frees the sections that can be freed on their own
    bool FreeSections();

    /* 0x00 */ ListLink m_link;
    /* 0x08 */ Section m_sections[8];
    /* 0x88 */ bool m_isLoaded;
    /* 0x8C */ String m_name;  // never set
    /* 0x90 */ int unk90[2];   // never used
};

// The modules and their symbols
class ModuleRegistry {
public:
    ModuleRegistry();
    ~ModuleRegistry();
    ModuleSymbol* Find(const char* a_name) {
        String name(a_name);
        return m_symbols.Find(name);
    }
    // Takes out and frees the symbol of the given name if the module has it
    void RemoveSymbol(const char* a_name, CodeModule* a_owner) {
        ModuleSymbol* symbol = m_symbols.Find(a_name);
        if (symbol != 0 && symbol->m_module == a_owner) {
            m_symbols.Remove(symbol);
            symbol->~ModuleSymbol();
            MemFree(symbol);
        }
    }

    /* 0x00 */ SymbolTable m_symbols;
    /* 0x0C */ ListLink m_modules;
};

// The memory the sections get and give back (a_name isn't used)
void* AllocSection(const char* a_name, int a_size, unsigned int a_align);
void FreeSection(const char* a_name, void* a_memory);
// Loads a module from a stream (a_name isn't used), unloads one, and frees one's sections that can
// be freed
CodeModule* LoadModule(Stream* a_stream, const char* a_name);
bool UnloadModule(CodeModule* a_module);
bool FreeModuleSections(CodeModule* a_module);
// The address of a symbol (from the modules, or else from the fallback)
void* FindSymbolAddress(const char* a_name);
// Makes and frees the modules
void InitModules();
void ShutdownModules();

#endif
