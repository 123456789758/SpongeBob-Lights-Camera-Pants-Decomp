// The file name is made up (the original's isn't known).
// The movie file's reader: opens a movie on the disc and reads it a half buffer at a time, the
// next half while the first is used. The names are made up.
// NON-MATCHING: 1 function
#include "game/movies/unk_800B314C.h"
#include <string.h>

// 0x800B314C
// The player's buffers are set up
Struct_800B314C::Struct_800B314C() {
    unk4 = false;
}

// 0x800B3194
// Closes the file
Struct_800B314C::~Struct_800B314C() {
    fn_800B333C();
}

// 0x800B31FC
// Opens the movie's file and reads its first half buffer
bool Struct_800B314C::fn_800B31FC(const char* name, char* buffer, unsigned int size) {
    fn_800B333C();
    if (buffer == 0 || (size & 0x7FFF) != 0) {
        return false;
    }
    if (!unk30.fn_800999C8(name, 1)) {
        return false;
    }
    unk2C = 0;
    unk10 = size >> 1;
    unk14[0] = buffer;
    unk14[1] = unk14[0] + unk10;
    unk1C[0] = unk30.fn_vt18(unk14[0], unk10);
    unk1C[1] = -1;
    unk24[0] = unk1C[0];
    unk24[1] = 0;
    unkC = unk30.fn_vt14();
    unk8 = unk1C[0];
    unk30.fn_80099B60();
    if (!unk30.fn_800999C8(name, 2)) {
        return false;
    }
    unk4 = true;
    unk4C = 0;
    return true;
}

// 0x800B333C
// Closes the file, waiting for the read in progress
void Struct_800B314C::fn_800B333C() {
    if (unk4) {
        if (unk4C != 0) {
            int status;
            while (unk30.fn_vt24(unk4C, &status) == 1) {
            }
            unk4C = 0;
        }
        unk30.fn_80099B60();
    }
    unk4 = false;
}

// 0x800B33B8
// Reads size bytes of the movie into dst, from the buffer being used and the other one (which is
// read in ahead)
int Struct_800B314C::fn_800B33B8(void* dst, unsigned int size) {
    // NON-MATCHING: first draft
    if (!unk4) {
        return 0;
    }
    unsigned int got = 0;
    if (unk4C != 0) {
        fn_pollRead();
    }
    if (size <= unk1C[unk2C]) {
        memcpy(dst, unk14[unk2C] + (unk24[unk2C] - unk1C[unk2C]), size);
        got = size;
        unk1C[unk2C] -= size;
    } else {
        if (unk4C != 0) {
            while (fn_pollRead() == 1) {
            }
        }
        if (unk1C[0] + unk1C[1] < 1) {
            return -1;
        }
        if (unk1C[unk2C] != 0) {
            got = unk1C[unk2C];
            memcpy(dst, unk14[unk2C] + (unk24[unk2C] - unk1C[unk2C]), unk1C[unk2C]);
        }
        size -= unk1C[unk2C];
        if (size > unk1C[unk2C ^ 1]) {
            size = unk1C[unk2C ^ 1];
        }
        if (size != 0) {
            memcpy((char*)dst + unk1C[unk2C], unk14[unk2C ^ 1], size);
            got += size;
            unk1C[unk2C ^ 1] -= size;
        }
        unk1C[unk2C] = -1;
        unk2C ^= 1;
    }
    // Starts the other buffer filling
    if (unk4C == 0 && unk1C[unk2C ^ 1] < 0) {
        int n = unkC - unk8;
        int amount = unk10;
        bool whole = n > unk10;
        if (whole) {
            n = unk10;
        }
        if (!whole) {
            amount = n;
        }
        // The disc is read 32 bytes at a time
        if (n % 32 != 0) {
            n = (n / 32 + 1) * 32;
        }
        if (n > 0) {
            unk4C = unk30.fn_vt20(unk14[unk2C ^ 1], unk8, n);
            if (unk4C == 0) {
                unk1C[unk2C ^ 1] = 0;
            } else {
                unk1C[unk2C ^ 1] = amount;
                unk24[unk2C ^ 1] = amount;
                unk8 += amount;
            }
        } else {
            unk1C[unk2C ^ 1] = 0;
        }
    }
    return got;
}
