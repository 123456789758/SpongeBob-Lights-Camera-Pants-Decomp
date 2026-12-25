#ifndef GAME_UNK_800B314C_H
#define GAME_UNK_800B314C_H

#include "engine/files/unk_80098F50.h"

// The movie file's reader (unk_800B314C.cpp): reads a movie off the disc through two buffers. The
// names are made up.

// Reads the movie's file off the disc a half buffer at a time (the next half while the first is used)
class Struct_800B314C {
public:
    Struct_800B314C();
    virtual ~Struct_800B314C();

    // Opens the file (reading it through a buffer of the given size) and closes it
    bool fn_800B31FC(const char* name, char* buffer, unsigned int size);
    void fn_800B333C();
    // Reads size bytes into dst (how many it got, -1 at the end)
    int fn_800B33B8(void* dst, unsigned int size);
    // Checks on the read in progress: what it said (1 while it's still going)
    int fn_pollRead() {
        int status;
        int r = unk30.fn_vt24(unk4C, &status);
        if (r != 1) {
            if (r == 0) {
                unk1C[unk2C ^ 1] = 0;
            } else {
                unk1C[unk2C ^ 1] = status;
                unk24[unk2C ^ 1] = status;
            }
            unk4C = 0;
        }
        return r;
    }

    // Whether it's open
    /* 0x04 */ bool unk4;
    // How much of the file it's asked for, the file's size and the size of a buffer
    /* 0x08 */ int unk8;
    /* 0x0C */ int unkC;
    /* 0x10 */ int unk10;
    // The two buffers, how much of each is left (-1 while it's being filled) and how much it got
    /* 0x14 */ char* unk14[2];
    /* 0x1C */ int unk1C[2];
    /* 0x24 */ int unk24[2];
    // The buffer being read
    /* 0x2C */ int unk2C;
    /* 0x30 */ Struct_80099910 unk30;
    // The read in progress
    /* 0x4C */ unsigned int unk4C;
};

#endif
