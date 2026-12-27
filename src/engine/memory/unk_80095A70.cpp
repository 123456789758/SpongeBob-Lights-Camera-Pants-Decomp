// The file name is made up (the original's isn't known).
// A pool of fixed-size blocks, handed out from a list of 32-byte aligned chunks that it adds to
// when it runs out. The names are made up.
#include "engine/memory/unk_8009597C.h"

// 0x80095A70
Struct_80095A70::Struct_80095A70(int size, int count) {
    unk4 = count * size;
    unk8 = size;
    unkC = 0;
    unk10 = 0;
}

// 0x80095A98
Struct_80095A70::~Struct_80095A70() {
    fn_80095AF4();
}

// 0x80095AF4
void Struct_80095A70::fn_80095AF4() {
    if (unkC != 0) {
        Chunk* c = unkC;
        while (c != 0) {
            Chunk* cur = c;
            c = c->unk0;
            delete[] cur->unk8;
            delete cur;
        }
    }
}

// 0x80095B54
void Struct_80095A70::fn_80095B54() {
    fn_80095AF4();
    unkC = 0;
    unk10 = 0;
}

// 0x80095BC8
void* Struct_80095A70::fn_80095BC8() {
    if (unkC == 0) {
        fn_nextChunk();
    }
    if (unk10->unkC + unk8 > unk10->unk14) {
        fn_nextChunk();
    }
    void* p = unk10->unkC;
    unk10->unkC += unk8;
    return p;
}

// 0x80095D78
void* Struct_80095A70::fn_80095D78(int n) {
    if (unkC == 0) {
        fn_nextChunk();
    }
    int size = n * unk8;
    if (unk10->unkC + size > unk10->unk14) {
        fn_nextChunk();
    }
    void* p = unk10->unkC;
    unk10->unkC += size;
    return p;
}

// 0x80095F34
void Struct_80095A70::fn_80095F34() {
    unk10 = unkC;
    if (unk10 != 0) {
        unk10->unkC = unk10->unk10;
    }
}
