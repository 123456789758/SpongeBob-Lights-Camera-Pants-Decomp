#ifndef GAME_UNK_800B3784_H
#define GAME_UNK_800B3784_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80027A14.h"
#include "game/movies/unk_800B314C.h"
#include "hvqm4.h"

// The movie player (HVQM4 movies decoded into a ring of frames; unk_800B3784.cpp), and the text
// drawn straight into a frame buffer and the memory manager (pools of fixed-size slots and the heap
// that holds them; unk_800B4B0C.cpp). The names are made up.

// A buffer the player decodes a frame into, kept in rings and queues
struct Struct_800B3784_Node {
    // Its memory
    unsigned char* fn_800B4938();

    /* 0x00 */ Struct_800B3784_Node* unk0;
    /* 0x04 */ Struct_800B3784_Node* unk4;
    // The next frame in the queue to be shown
    /* 0x08 */ Struct_800B3784_Node* unk8;
    /* 0x0C */ unsigned int unkC;
    /* 0x10 */ unsigned char* unk10;
    /* 0x14 */ int unk14;
};

// The frames' buffers: a ring of free ones, and the queue of decoded ones waiting to be shown
struct Struct_800B3784 {
    // Takes a node off the free ring (0 if it's empty)
    Struct_800B3784_Node* fn_takeFree() {
        Struct_800B3784_Node* taken = 0;
        Struct_800B3784_Node* n = unk0;
        if (n != 0) {
            taken = n;
            fn_unlink(n);
        }
        return taken;
    }
    // Takes a node out of the free ring
    void fn_unlink(Struct_800B3784_Node* n) {
        if (n == unk0) {
            if (n->unk0 == n) {
                unk0 = 0;
            } else {
                unk0 = n->unk0;
                n->unk4->unk0 = n->unk0;
                n->unk0->unk4 = n->unk4;
            }
        } else {
            n->unk4->unk0 = n->unk0;
            n->unk0->unk4 = n->unk4;
        }
        n->unk4 = 0;
        n->unk0 = 0;
    }
    // Puts a node back on the free ring
    void fn_giveFree(Struct_800B3784_Node* n) {
        if (unk0 == 0) {
            n->unk0 = n;
            n->unk4 = n;
            unk0 = n;
        } else {
            Struct_800B3784_Node* last = unk0->unk4;
            fn_link(unk0, n, last);
        }
    }
    // Links n into a ring between last and next
    static void fn_link(Struct_800B3784_Node* next, Struct_800B3784_Node* n,
                        Struct_800B3784_Node* last) {
        next->unk4 = n;
        n->unk0 = next;
        n->unk4 = last;
        last->unk0 = n;
    }
    // Puts a node at the end of the queue
    void fn_queue(Struct_800B3784_Node* n) {
        if (unk4 == 0) {
            unk4 = n;
            unk8 = n;
        } else {
            unk8->unk8 = n;
            unk8 = n;
        }
        n->unk8 = 0;
    }
    // Takes the first node off the queue (0 if it's empty)
    Struct_800B3784_Node* fn_dequeue() {
        Struct_800B3784_Node* n = unk4;
        if (n != 0) {
            if (n->unk8 == 0) {
                unk4 = 0;
                unk8 = 0;
            } else {
                unk4 = n->unk8;
            }
            n->unk8 = 0;
        }
        return n;
    }

    /* 0x00 */ Struct_800B3784_Node* unk0;
    /* 0x04 */ Struct_800B3784_Node* unk4;
    /* 0x08 */ Struct_800B3784_Node* unk8;
};

// A frame being decoded, and the ones it's predicted from
struct Struct_800B3B90_Frame {
    // Whether it's decoded, and whether it's still to be queued
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    // Which frame it holds
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ void* unkC;
    /* 0x10 */ Struct_800B3784_Node* unk10;
};

// What the movie's file starts with (the version, the sizes and counts, and the video's format)
struct Struct_800B314C_Header {
    /* 0x00 */ char unk0[16];
    /* 0x10 */ unsigned int unk10;
    /* 0x14 */ unsigned int unk14;
    // How many blocks (groups of frames) it has
    /* 0x18 */ unsigned int unk18;
    /* 0x1C */ unsigned int unk1C;
    /* 0x20 */ unsigned int unk20;
    // How long a frame is shown, in microseconds
    /* 0x24 */ unsigned int unk24;
    // The biggest frame
    /* 0x28 */ unsigned int unk28;
    /* 0x2C */ unsigned int unk2C;
    /* 0x30 */ unsigned int unk30;
    // (its first spare byte has flags: 1 and 2 if the movie is interlaced)
    /* 0x34 */ VideoInfo unk34;
    /* 0x3C */ unsigned int unk3C[2];
};

// What starts each block: how many frames and sounds it has
struct Struct_800B314C_Block {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
    /* 0x10 */ unsigned int unk10;
};

// A movie player: takes the movie apart, decodes the frames, and hands them out in order
class Struct_800B3894 {
public:
    // Makes the frame buffers
    int fn_800B3894(int* error);
    // Decodes a frame of a type from its data
    int fn_800B3B90(unsigned short type, unsigned int* data);
    // Reads the movie up to its next frame, and decodes it
    int fn_800B3D4C();
    // Moves it on one step
    void fn_800B4184();
    // Whether it's playing, and its frame size
    int fn_800B4920();
    int fn_800B4928();
    int fn_800B4930();
    // The next frame to show (0 if there isn't one yet)
    Struct_800B3784_Node* fn_800B4940();
    // Whether it's stopped, stops it, starts it and ends it
    int fn_800B4A40();
    bool fn_800B4A50();
    bool fn_800B4AC8();
    bool fn_800B4AF8();

    // Queues the frame waiting to be shown (the one it's just decoded, or the one it's predicted from)
    void fn_queueDecoded() {
        if (unk444->unk4 == 1) {
            unk444->unk4 = 0;
            unkA8->fn_queue(unk444->unk10);
        } else if (unk440->unk4 == 1) {
            unk440->unk4 = 0;
            unkA8->fn_queue(unk440->unk10);
        } else if (unk440->unk4 == 0 && unk444->unk4 == 0 && unk448->unk4 == 1) {
            unk448->unk4 = 0;
            unkA8->fn_queue(unk448->unk10);
        }
    }

    // What reads its file
    /* 0x00 */ Struct_800B314C unk0;
    /* 0x50 */ Struct_800B314C_Header unk50;
    /* 0x94 */ SeqObj unk94;
    /* 0xA0 */ int unkA0;
    /* 0xA4 */ int unkA4;
    /* 0xA8 */ Struct_800B3784* unkA8;
    /* 0xAC */ char unkAC[0x3C8 - 0xAC];
    /* 0x3C8 */ int unk3C8;
    // The room for a frame's data, and where it's put
    /* 0x3CC */ unsigned int unk3CC;
    /* 0x3D0 */ unsigned int* unk3D0;
    // Which block it's on
    /* 0x3D4 */ unsigned int unk3D4;
    /* 0x3D8 */ Struct_800B314C_Block unk3D8;
    // Which record of the block it's on (-1 before it's read the block's start)
    /* 0x3EC */ int unk3EC;
    /* 0x3F0 */ int unk3F0;
    // Whether it's playing
    /* 0x3F4 */ int unk3F4;
    /* 0x3F8 */ int unk3F8;
    // Its state (0 stopped, 1 playing)
    /* 0x3FC */ unsigned int unk3FC;
    /* 0x400 */ int unk400;
    /* 0x404 */ int unk404;
    /* 0x408 */ int unk408;
    /* 0x40C */ int unk40C;
    /* 0x410 */ int unk410;
    /* 0x414 */ unsigned int unk414;
    /* 0x418 */ int unk418;
    /* 0x41C */ int unk41C;
    /* 0x420 */ long long unk420;
    /* 0x428 */ long long unk428;
    /* 0x430 */ unsigned int unk430;
    // What it calls when it's played to the end, and what it passes it
    /* 0x434 */ void (*unk434)(Struct_800B3894* player, void* data);
    /* 0x438 */ void* unk438;
    /* 0x43C */ unsigned int unk43C;
    // The frame it's predicted from, the one it's decoding into and the one it's decoded
    /* 0x440 */ Struct_800B3B90_Frame* unk440;
    /* 0x444 */ Struct_800B3B90_Frame* unk444;
    /* 0x448 */ Struct_800B3B90_Frame* unk448;
    /* 0x44C */ Struct_800B3B90_Frame unk44C[3];
    /* 0x488 */ int unk488;
    /* 0x48C */ int unk48C;
    /* 0x490 */ int unk490;
    /* 0x494 */ int unk494;
};

// Makes a player for a movie (0 if it can't), and ends one
Struct_800B3894* fn_800B43E0(const char* name, char* buffer, unsigned int size, int mode, int* error);
bool fn_800B4878(Struct_800B3894* player, int* error);
// Always works
bool fn_800B4918(Struct_800B3894* player);

// Sets the frame buffer's width and its size in bytes, and the frame buffer text is drawn into
void fn_800B4B0C(int width, int size);
void fn_800B4B18(unsigned char* buffer);
// Draws formatted text at a place, sets the colour it's drawn in and fills the frame buffer with a
// colour
void fn_800B4B20(unsigned short x, unsigned short y, const char* format, ...);
void fn_800B4BD4(int colour);
void fn_800B4C08(int colour);

// A region of memory the heap got from the system: where it starts and ends, its chunk's header,
// and which kind of pool it's for (0 small, 1 medium, 2 large)
struct Struct_800B5B34;
struct Struct_800B5E88;
struct Struct_800B5A34 {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ unsigned int unk4;
    // The chunk (of a small pool when unkC is 0)
    union {
        /* 0x08 */ Struct_800B5B34* unk8;
        /* 0x08 */ Struct_800B5E88* unk8_small;
    };
    /* 0x0C */ int unkC;

    // Fills it in: the chunk of size bytes at mem, of a pool of the given kind
    const Struct_800B5A34& fn_set(char* mem, int size, Struct_800B5B34* chunk, int kind) {
        unk0 = (unsigned int)mem;
        unk4 = (unsigned int)mem + size;
        unkC = kind;
        unk8 = chunk;
        return *this;
    }
    const Struct_800B5A34& fn_set(char* mem, int size, Struct_800B5E88* chunk, int kind) {
        unk0 = (unsigned int)mem;
        unk4 = (unsigned int)mem + size;
        unkC = kind;
        unk8_small = chunk;
        return *this;
    }
};

// A pool of slots of one size that hands them out of chunks: where its chunks are, the ring of its
// free slots, and how many slots a chunk has
struct Struct_800B5B00 {
    /* 0x00 */ int unk0;
    /* 0x04 */ Struct_80008A8C unk4;
    /* 0x0C */ Struct_80008A8C unkC;
    /* 0x14 */ int unk14;
    /* 0x18 */ int unk18;
};

// What a medium or large pool gets its slots from: its place in the pool's list of chunks, where
// its slots are, how many are in use and its pool
struct Struct_800B5B34 {
    /* 0x00 */ Struct_80008A8C unk0;
    /* 0x08 */ char* unk8;
    /* 0x0C */ int unkC;
    /* 0x10 */ Struct_800B5B00* unk10;
};

// A free slot of a medium or large pool: its place in the pool's ring and its chunk
struct Struct_800B5B34_Slot : public Struct_80008A8C {
    /* 0x08 */ Struct_800B5B34* unk8;
};

// A medium pool (slots of 0x60 to 0x200 bytes, in chunks of 0x3000)
struct Struct_800B6018 : public Struct_800B5B00 {
    Struct_800B6018();
    ~Struct_800B6018();
    // Sets its slot size
    void fn_800B5CA4(int size);
};

// A large pool (slots of 0x300 to 0x1800 bytes, in chunks of 0x6000)
struct Struct_800B6070 : public Struct_800B5B00 {
    Struct_800B6070();
    ~Struct_800B6070();
    void fn_800B5AD4(int size);
};

class Struct_800B4E78;

// What a small pool gets its slots from
struct Struct_800B5E88 {
    /* 0x00 */ Struct_80008A8C unk0;
    /* 0x08 */ char* unk8;
    /* 0x0C */ Struct_800B4E78* unkC;
};

// A pool of small slots (8 to 0x40 bytes, in chunks of 0x1800): the free ones are kept in a singly
// linked list
class Struct_800B4E78 {
public:
    Struct_800B4E78();
    ~Struct_800B4E78();
    // Sets its slot size
    void fn_init(int size) {
        unk0 = size;
        unk4.unk0 = &unk4;
        unk4.unk4 = &unk4;
        unkC = 0;
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ Struct_80008A8C unk4;
    /* 0x0C */ void* unkC;
};

// What the system's blocks are given before them (for sizes the pools don't take)
struct Struct_800B50C0 {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ char* unk4;
};

// The heap: pools for each size of slot up to 0x1800 bytes, and the table of regions they're in
class Struct_800B4DA0 {
public:
    Struct_800B4DA0();
    ~Struct_800B4DA0();
    // Allocates size bytes, resizes a block and frees one
    void* fn_800B50C0(unsigned long size, int flags);
    void* fn_800B576C(void* p, int size, int flags);
    void fn_800B5974(void* p);
    // Checks the heap
    void fn_800B5A20();
    // Frees everything it has and sets its pools up again
    void fn_800B4F20();
    // The region an address is in (0 if none)
    Struct_800B5A34* fn_800B5A34(unsigned int p);
    // Gets a chunk for a pool and puts its slots in the pool's ring
    void fn_800B5B34(Struct_800B6070* pool);
    void fn_800B5D04(Struct_800B6018* pool);
    void fn_800B5E88(Struct_800B4E78* pool);
    // Gives a slot back to its pool
    void fn_800B5B00(Struct_800B5B34* chunk, void* p);
    void fn_800B5CD0(Struct_800B5B34* chunk, void* p);
    void fn_800B5E74(Struct_800B5E88* chunk, void* p);
    // Adds a region to the table (keeping it in order)
    void fn_addRegion(const Struct_800B5A34& r);
    // Takes a slot out of a pool, getting it a chunk first if it has no free ones
    void* fn_takeLarge(Struct_800B6070* pool) {
        if (pool->unkC.unk0 == &pool->unkC) {
            fn_800B5B34(pool);
        }
        Struct_80008A8C* n = pool->unkC.unk0;
        if (n == &pool->unkC) {
            n = 0;
        } else {
            n->unk0->unk4 = n->unk4;
            n->unk4->unk0 = n->unk0;
        }
        static_cast<Struct_800B5B34_Slot*>(n)->unk8->unkC++;
        return n;
    }
    void* fn_takeMedium(Struct_800B6018* pool) {
        if (pool->unkC.unk0 == &pool->unkC) {
            fn_800B5D04(pool);
        }
        Struct_80008A8C* n = pool->unkC.unk0;
        if (n == &pool->unkC) {
            n = 0;
        } else {
            n->unk0->unk4 = n->unk4;
            n->unk4->unk0 = n->unk0;
        }
        static_cast<Struct_800B5B34_Slot*>(n)->unk8->unkC++;
        return n;
    }
    void* fn_takeSmall(Struct_800B4E78* pool) {
        if (pool->unkC == 0) {
            fn_800B5E88(pool);
        }
        void* p = pool->unkC;
        pool->unkC = *static_cast<void**>(p);
        return p;
    }

    // The regions, how many there's room for and how many there are
    /* 0x00 */ Struct_800B5A34* unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ Struct_800B6070 unkC[7];
    /* 0xD0 */ Struct_800B6018 unkD0[6];
    /* 0x178 */ Struct_800B4E78 unk178[5];
};

#endif
