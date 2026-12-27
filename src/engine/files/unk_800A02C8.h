#ifndef ENGINE_UNK_800A02C8_H
#define ENGINE_UNK_800A02C8_H

#include "dolphin/dvd.h"
#include "engine/memory/unk_8009597C.h"

// The file layer on the disc (unk_800A02C8.cpp): files are read in blocks the drive can handle, and
// reads can be started and checked on later

// An open file: the disc's file, its size, where it is, whether it is for writing, and the reads
// started on it
class Struct_800A07EC;

// A read started on a file: its state (1 reading, 2 done, 0 failed), whether it went past the end,
// how many bytes it was asked for, where they go, how many to read from the disc, where from, and the
// next read in the queue
struct Struct_800A0F7C {
    /* 0x00 */ Struct_800A07EC* unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ int unkC;
    /* 0x10 */ char* unk10;
    /* 0x14 */ int unk14;
    /* 0x18 */ int unk18;
    /* 0x1C */ Struct_800A07EC* unk1C;
    /* 0x20 */ Struct_800A0F7C* unk20;
};

// A read in a file's list
struct Struct_800A0F7C_Node {
    /* 0x00 */ Struct_800A0F7C* unk0;
    /* 0x04 */ Struct_800A0F7C_Node* unk4;
};

class Struct_800A07EC : public DVDFileInfo {
public:
    /* 0x3C */ int unk3C;
    /* 0x40 */ int unk40;
    /* 0x44 */ int unk44;
    /* 0x48 */ Struct_800A0F7C_Node* unk48;
    /* 0x4C */ Struct_800A0F7C_Node* unk4C;
};

// A hash table from file names to their numbers on the disc
class Struct_800A1188 {
public:
    struct Node {
        /* 0x00 */ const char* unk0;
        /* 0x04 */ int unk4;
        /* 0x08 */ Node* unk8;
    };

    Struct_800A1188(int size);
    ~Struct_800A1188();
    // Where name's number is (0 if it isn't there), and adds it (false if it's there already)
    int* fn_800A1250(const char* const& name);
    bool fn_800A1308(const char* const& name, const int& value);
    // Empties it
    void fn_800A1400();

    /* 0x00 */ Node** unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
};

// Sets the check the drive's status is run through (false = the drive isn't ready)
void fn_800A02C8(bool (*check)(int status));
// Whether the drive is fine
bool fn_800A02D0();
// Opens a file for reading (0 if it can't be), and closes it
void* fn_800A07EC(const char* name, int mode);
void fn_800A096C(void* file);
// Moves to offset (from the start 0, from here 1, from the end 2)
int fn_800A09A0(void* file, int offset, int whence);
// Reads and writes (how many bytes were; a file on the disc can't be written)
int fn_800A0A18(void* buf, int size, void* file);
int fn_800A0E08(const void* buf, int size, void* file);
// Where it is, whether it's at its end, and how big it is
int fn_800A0E10(void* file);
unsigned int fn_800A0E18(void* file);
int fn_800A0E20(void* file);
// Opens a file for writing (0 if it can't be)
void* fn_800A0E28(const char* name);
// Queues a read of size bytes at offset into buf (the read), and checks on it (1 while it's reading, 2
// or 3 when it's done; status is how many bytes)
int fn_800A0F7C(void* buf, int offset, int size, void* file);
int fn_800A109C(int request, void* status);

#endif
