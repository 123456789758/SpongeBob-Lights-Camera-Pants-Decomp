// The file name is made up (the original's isn't known).
// An allocator keeping a pool for each of 28 block sizes (32 bytes doubling up), with a list of
// each size's freed blocks; each block is preceded by the size it came from. The names are made up.
#include "engine/memory/unk_8009597C.h"

// 0x80095F54
Struct_80095F54::Struct_80095F54() {
    for (int i = 0; i < 28; i++) {
        unk0[i] = 0;
    }
    unk70 = 0;
}

// 0x80095FD0
Struct_80095F54::~Struct_80095F54() {
    fn_800961B4();
}

// 0x80096020
void* Struct_80095F54::fn_80096020(int size) {
    Bucket** slot;
    unsigned int n = size + 4;
    int i;
    unsigned int blockSize = 32;
    for (i = 0; i < 28; i++) {
        if (n <= blockSize) {
            break;
        }
        blockSize <<= 1;
    }
    unk70 += blockSize;
    slot = &unk0[i];
    if (*slot == 0) {
        unsigned int count = 256 >> (i >> 1);
        if (count < 4) {
            count = 4;
        }
        *slot = new Bucket(blockSize, count);
    }
    Bucket* b = *slot;
    void** p = (void**)b->unk0;
    if (p != 0) {
        b->unk0 = *p;
    } else {
        p = (void**)b->unk4.fn_80095BC8();
    }
    p[-1] = slot;
    return p;
}

// 0x80096170
void Struct_80095F54::fn_80096170(void* p) {
    if (p != 0) {
        Bucket** slot = ((Bucket***)p)[-1];
        (*slot)->fn_free(p);
        unk70 -= 16 << (slot - unk0);
    }
}

// 0x800961B4
void Struct_80095F54::fn_800961B4() {
    Bucket* b;
    int i;
    for (i = 0; i < 28; i++) {
        b = unk0[i];
        if (b != 0) {
            delete b;
            unk0[i] = 0;
        }
    }
    unk70 = 0;
}
