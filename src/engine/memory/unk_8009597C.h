#ifndef ENGINE_UNK_8009597C_H
#define ENGINE_UNK_8009597C_H

#include "engine/util/unk_8009A140.h"

// Makes and frees the engine heap
void fn_8009597C();
void fn_800959B8();

// The engine heap (unk_8009597C.cpp): allocate (size, ?) and free
void* fn_800959F4(int size, int);
void fn_80095A24(void* p);
// Checks the heap
void fn_80095A4C();

// A pool of fixed-size blocks (unk_8009597C.cpp): built from the block size and how many blocks each
// chunk holds
class Struct_80095A70 {
public:
    // A chunk of blocks: the next and previous chunks, its memory, the next free block, and where
    // its blocks start and end (32-byte aligned)
    struct Chunk {
        /* 0x00 */ Chunk* unk0;
        /* 0x04 */ Chunk* unk4;
        /* 0x08 */ char* unk8;
        /* 0x0C */ char* unkC;
        /* 0x10 */ char* unk10;
        /* 0x14 */ char* unk14;
    };

    Struct_80095A70(int size, int count);
    virtual ~Struct_80095A70();
    // Frees every chunk
    void fn_80095AF4();
    void fn_80095B54();
    // A free block
    void* fn_80095BC8();
    // n free blocks in a row
    void* fn_80095D78(int n);
    // Starts handing out blocks from the first chunk again
    void fn_80095F34();
    // Moves on to the next chunk (adding one if there's none)
    void fn_nextChunk() {
        if (unk10 != 0 && unk10->unk0 != 0) {
            Chunk* c = unk10->unk0;
            c->unkC = c->unk10;
            unk10 = c;
            return;
        }
        Chunk* c = new Chunk;
        c->unk8 = new char[unk4 + 35];
        c->unk10 = (char*)((unsigned int)(c->unk8 + 35) & ~31);
        c->unk14 = c->unk10 + unk4;
        c->unkC = c->unk10;
        c->unk4 = unk10;
        c->unk0 = 0;
        if (unk10 != 0) {
            unk10->unk0 = c;
        }
        unk10 = c;
        if (unkC == 0) {
            unkC = unk10;
        }
    }

    // The bytes in a chunk, and in a block
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    // The first chunk, and the one blocks come from
    /* 0x0C */ Chunk* unkC;
    /* 0x10 */ Chunk* unk10;
};

// Blocks of 28 sizes (32 bytes doubling up), each size from its own pool
class Struct_80095F54 {
public:
    // A size's freed blocks, and its pool
    struct Bucket {
        Bucket(int size, int count) : unk4(size, count) { unk0 = 0; }
        ~Bucket() {
            unk0 = 0;
            unk4.fn_80095B54();
        }
        // Puts p on the freed blocks
        void fn_free(void* p) {
            if (p != 0) {
                *(void**)p = unk0;
                unk0 = p;
            }
        }

        /* 0x00 */ void* unk0;
        /* 0x04 */ Struct_80095A70 unk4;
    };

    Struct_80095F54();
    ~Struct_80095F54();
    void* fn_80096020(int size);
    void fn_80096170(void* p);
    // Frees every size's pool
    void fn_800961B4();

    /* 0x00 */ Bucket* unk0[28];
    // The bytes handed out
    /* 0x70 */ int unk70;
};

// Where a file is in an archive: its offset and size
struct Struct_800962F0 {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
};

// A hash table from file names to where they are
class Struct_800964E4 {
public:
    struct Node {
        /* 0x00 */ Struct_8009A2A8 unk0;
        /* 0x04 */ Struct_800962F0 unk4;
        /* 0x0C */ Node* unkC;
    };

    Struct_800964E4(int size);
    ~Struct_800964E4();
    // Adds name (false if it's there already)
    bool fn_800965AC(const Struct_8009A2A8& name, const Struct_800962F0& v);
    // Empties it
    void fn_800966B8();
    // Where name is (0 if it isn't there) (unk_800994B4.cpp)
    Struct_800962F0* fn_80099F0C(const Struct_8009A2A8& name);

    /* 0x00 */ Node** unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
};

// An archive: its name, the files in it, and their total size
class Struct_80096234 {
public:
    Struct_80096234();
    ~Struct_80096234();
    // Reads the archive's table of contents
    bool fn_800962F0(const char* name);

    /* 0x00 */ Struct_8009A2A8 unk0;
    /* 0x04 */ Struct_800964E4 unk4;
    /* 0x10 */ int unk10;
};

#endif
