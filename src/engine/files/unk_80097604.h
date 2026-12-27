#ifndef ENGINE_UNK_80097604_H
#define ENGINE_UNK_80097604_H

#include "engine/unk_types.h"
#include "engine/util/unk_8009A140.h"

class Struct_80098C90;
class Struct_80097A70;

void* fn_800959F4(int size, int);
void fn_80095A24(void* p);

// A symbol a module exports: the next in its hash chain, its name, its address, the next the same
// section exports, and the module
struct Struct_8009845C {
    Struct_8009845C() {
        unkC = 0;
        unk10 = 0;
    }

    /* 0x00 */ Struct_8009845C* unk0;
    /* 0x04 */ Struct_8009A2A8 unk4;
    /* 0x08 */ void* unk8;
    /* 0x0C */ Struct_8009845C* unkC;
    /* 0x10 */ Struct_80097A70* unk10;
};

// A hash table of the symbols, by name
class Struct_80098398 {
public:
    // Walks the table: the table, the next symbol, and the next bucket
    struct Iterator {
        Iterator(Struct_80098398* t) {
            unsigned int i = 0;
            Struct_8009845C* s = 0;
            while (s == 0 && i < t->unk8) {
                s = t->unk0[i++];
            }
            unk0 = t;
            unk4 = s;
            unk8 = i;
        }
        // Moves on to the next symbol
        void fn_next() {
            if (unk4 != 0) {
                unk4 = unk4->unk0;
            }
            while (unk4 == 0 && unk8 < unk0->unk8) {
                unk4 = unk0->unk0[unk8++];
            }
        }

        /* 0x00 */ Struct_80098398* unk0;
        /* 0x04 */ Struct_8009845C* unk4;
        /* 0x08 */ unsigned int unk8;
    };

    Struct_80098398(int size);
    ~Struct_80098398();
    // Adds s (or gives back the symbol of its name already there)
    Struct_8009845C* fn_8009845C(Struct_8009845C* s);
    // Takes s out (0 if it isn't in it)
    Struct_8009845C* fn_80098528(Struct_8009845C* s);
    // The symbol of the given name (0 if there's none)
    Struct_8009845C* fn_800985A8(const Struct_8009A2A8& name);
    // Takes out the iterator's symbol and moves it on
    Struct_8009845C* fn_80098654(Iterator* it);

    /* 0x00 */ Struct_8009845C** unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
};

// A module: code and data loaded from a "rad0" file, in up to 8 sections, linked against the other
// modules' symbols
class Struct_80097A70 {
public:
    // 0x80097B3C, 0x80097B94: its destructor and constructor, made by the compiler
    // A section: its memory, the symbols it exports, whether it can be freed on its own, and its
    // name
    struct Section {
        /* 0x00 */ char* unk0;
        /* 0x04 */ Struct_8009845C* unk4;
        /* 0x08 */ bool unk8;
        /* 0x0C */ Struct_8009A2A8 unkC;
    };

    Struct_80097A70();
    ~Struct_80097A70();
    // Loads it from the stream
    bool fn_80097C24(Struct_80098C90* s, const char* name);
    // Frees it, and frees the sections that can be freed on their own
    bool fn_8009817C();
    bool fn_80098288();

    /* 0x00 */ Struct_80008A8C unk0;
    /* 0x08 */ Section unk8[8];
    /* 0x88 */ bool unk88;
    /* 0x8C */ Struct_8009A2A8 unk8C;
    /* 0x90 */ int unk90[2];
};

// The modules and their symbols
class Struct_80097924 {
public:
    Struct_80097924();
    ~Struct_80097924();
    Struct_8009845C* fn_find(const char* name) {
        Struct_8009A2A8 s(name);
        return unk0.fn_800985A8(s);
    }
    // Takes out and frees the symbol of the given name if the module has it
    void fn_remove(const char* name, Struct_80097A70* owner) {
        Struct_8009845C* s = unk0.fn_800985A8(name);
        if (s != 0 && s->unk10 == owner) {
            unk0.fn_80098528(s);
            s->~Struct_8009845C();
            fn_80095A24(s);
        }
    }

    /* 0x00 */ Struct_80098398 unk0;
    /* 0x0C */ Struct_80008A8C unkC;
};

// The memory the sections get (by name, size and alignment) and give back
void* fn_80097604(const char* name, int size, unsigned int align);
void fn_8009765C(const char* name, void* p);
// Loads a module from a stream (name, the file's, isn't used), unloads one, and frees one's sections
// that can be freed
Struct_80097A70* fn_80097680(Struct_80098C90* s, const char* name);
bool fn_80097724(Struct_80097A70* m);
bool fn_800977BC(Struct_80097A70* m);
// The address of a symbol (from the modules, or else from the fallback)
void* fn_80097834(const char* name);
// Makes and frees the modules
void fn_800978BC();
void fn_800978F4();

#endif
