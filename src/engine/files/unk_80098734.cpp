// The file name is made up (the original's isn't known).
// Streams: a buffer in front of a stream, and the streams' base. The names are made up.
#include "engine/files/unk_80098F50.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/files/unk_800A02C8.h"
#include <string.h>

// 0x80098734
Struct_80098734::Struct_80098734(Struct_80098C90* stream, bool write, int size, int a) {
    unk10 = a;
    unk14 = stream;
    unk18 = write;
    if (size == 0) {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
    } else if (unk18) {
        unk0 = new char[size];
        unk4 = unk0 + size;
        unk8 = unk0;
        unkC = size;
    } else {
        unk0 = new char[size];
        unk4 = unk0;
        unk8 = unk0;
        unkC = size;
    }
}

// 0x800987E8
Struct_80098734::~Struct_80098734() {
    if (unk0 != 0) {
        delete[] unk0;
    }
}

// 0x80098844
int Struct_80098734::fn_80098844() {
    if (unk18) {
        unk14->fn_vt1C(unk0, unk8 - unk0);
        unk8 = unk0;
    } else {
        int n = unk8 - unk4;
        unk8 = unk4;
        if (n != 0) {
            return unk14->fn_vtC(n, 1);
        }
    }
    return 0;
}

inline unsigned int Struct_80098734::fn_tell() {
    if (unk18) {
        return unk14->fn_vt10() + (unk8 - unk0);
    }
    return unk14->fn_vt10() + (unk8 - unk4);
}

// 0x800988D8
void Struct_80098734::fn_800988D8(unsigned int n, char fill) {
    // What a skipped byte is read into
    char skipped;
    if (unk18) {
        unsigned int pos = fn_tell();
        int r = pos % n;
        if (r != 0) {
            for (unsigned int k = n - r; k-- != 0;) {
                char c = fill;
                fn_write(&c, 1);
            }
        }
    } else {
        unsigned int pos = fn_tell();
        int r = pos % n;
        if (r != 0) {
            for (unsigned int k = n - r; k-- != 0;) {
                fn_read(&skipped, 1);
            }
        }
    }
}

// 0x80098A94
int Struct_80098734::fn_80098A94(void* buf, unsigned int size) {
    if (size > unkC) {
        int n = unk8 - unk4;
        unk8 = unk4;
        if (n != 0) {
            unk14->fn_vtC(n, 1);
        }
        return unk14->fn_vt18(buf, size);
    }
    int n = unk8 - unk4;
    unk8 = unk4;
    if (n != 0) {
        unk14->fn_vtC(n, 1);
    }
    unsigned int got = unk14->fn_vt18(unk0, unkC);
    unk4 = unk0 + got;
    unk8 = unk0;
    if (got < size) {
        size = got;
    }
    memcpy(buf, unk8, size);
    unk8 += size;
    return size;
}

// 0x80098BB4
int Struct_80098734::fn_80098BB4(const void* buf, unsigned int size) {
    if (size > unkC) {
        unk14->fn_vt1C(unk0, unk8 - unk0);
        unk8 = unk0;
        return unk14->fn_vt1C(buf, size);
    }
    unk14->fn_vt1C(unk0, unk8 - unk0);
    unk8 = unk0;
    memcpy(unk8, buf, size);
    unk8 += size;
    return size;
}

// This function isn't in the game. The original has this file's copies of the stream base's
// destructor and inline functions, so something here that the linker stripped used them. What that
// was is unknown: the name, the argument and the body (deleting a stream) are all a guess
static void dummy(Struct_80098C90* stream) {
    delete stream;
}
