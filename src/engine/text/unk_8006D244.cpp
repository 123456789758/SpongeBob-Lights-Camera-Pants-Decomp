// The file name is made up (the original's isn't known).
// String tables: .stb files of 16-bit text (and the sound waves that go with it), looked up by
// "group-number" ids. The names are made up.
// NON-MATCHING: 2 of 9 functions (fn_8006D494 92.7% - the file loader's stack temporaries and the
// loop registers; fn_8006DCBC 86.7% - the copy loop's registers).
#include "engine/objects/unk_80021BB0.h"
#include "engine/scripts/unk_8006D004.h"
#include "engine/physics/unk_8000B700.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/files/unk_80098F50.h"
#include <stdio.h>
#include <string.h>

// Reads size bytes from r (straight from its buffer when they're in it)
static inline void fn_read(Struct_80098734* r, void* buf, unsigned int size) {
    if (r->unk8 + size <= r->unk4) {
        memcpy(buf, r->unk8, size);
        r->unk8 += size;
    } else {
        r->fn_80098A94(buf, size);
    }
}

// Reads a word (and a half word), turned round if the file's the other way round
static inline void fn_read32(Struct_80098734* r, unsigned int* v) {
    fn_read(r, v, 4);
    if (r->unk10 != 0) {
        *v = (*v << 24) | ((*v & 0xFF00) << 8) | ((*v >> 8) & 0xFF00) | (*v >> 24);
    }
}

static inline void fn_read16(Struct_80098734* r, unsigned short* v) {
    fn_read(r, v, 2);
    if (r->unk10 != 0) {
        *v = (*v << 8) | (*v >> 8);
    }
}

Struct_8006D244::Struct_8006D244() {
    unk0 = 0;
    unk4 = 0;
    unk8 = 0;
    unkC = 0;
}

Struct_8006D244::~Struct_8006D244() {
    if (unk4 != 0) {
        delete[] unk4;
        unk4 = 0;
    }
    if (unk8 != 0) {
        delete[] unk8;
        unk8 = 0;
    }
    if (unkC != 0) {
        delete[] unkC;
        unkC = 0;
    }
}

bool Struct_8006D244::fn_8006D2F0(unsigned int id, const unsigned short** text,
                                  Struct_8004C728* waves) {
    Struct_8006DBF8* e = fn_8006DBF8(id);
    if (e != 0) {
        if (text != 0) {
            *text = &unk4[e->unk4];
        }
        if (waves != 0) {
            unsigned short n = e->unk8;
            if (n != 0) {
                const char* s = &unk8[e->unkA];
                for (int i = 0; i < n; i++) {
                    waves->fn_add(s);
                    s += strlen(s) + 1;
                }
            }
        }
        return true;
    }
    if (text != 0) {
        *text = 0;
    }
    return false;
}

bool Struct_8006D244::fn_8006D408(unsigned int id, const unsigned short** text, float* value) {
    Struct_8006DBF8* e = fn_8006DBF8(id);
    if (e != 0) {
        if (text != 0) {
            *text = &unk4[e->unk4];
        }
        *value = e->unkC;
        return true;
    }
    if (text != 0) {
        *text = 0;
    }
    return false;
}

bool Struct_8006D244::fn_8006D494(const char* name) {
    // NON-MATCHING: register moves, loads and stores, integer arithmetic; register allocation, stack layout (4 fewer instructions than the original)
    unk0 = 0;
    if (unk4 != 0) {
        delete[] unk4;
        unk4 = 0;
    }
    if (unk8 != 0) {
        delete[] unk8;
        unk8 = 0;
    }
    if (unkC != 0) {
        delete[] unkC;
        unkC = 0;
    }
    Struct_80099910 file;
    if (!file.fn_800999C8(name, 1)) {
        return false;
    }
    Struct_80098734 r(&file, false, 0x1000, 0);
    unsigned int magic;
    unsigned int size;
    unsigned int count;
    fn_read32(&r, &magic);
    fn_read32(&r, &size);
    fn_read32(&r, &count);
    if (magic != 'stab') {
        return false;
    }
    // The entries
    unk0 = count;
    unkC = new Struct_8006DBF8[unk0];
    for (int i = 0; i < (int)unk0; i++) {
        unsigned int id;
        unsigned int offset;
        unsigned char waves;
        unsigned char pad;
        unsigned short waveOffset;
        float value;
        fn_read32(&r, &id);
        fn_read32(&r, &offset);
        fn_read(&r, &waves, 1);
        fn_read(&r, &pad, 1);
        fn_read16(&r, &waveOffset);
        fn_read32(&r, (unsigned int*)&value);
        unkC[i].unk0 = id;
        unkC[i].unk4 = offset;
        unkC[i].unk8 = waves;
        unkC[i].unkA = waveOffset;
        unkC[i].unkC = value;
    }
    // The text
    r.fn_800988D8(4, 0);
    fn_read32(&r, &magic);
    fn_read32(&r, &size);
    if (magic != 'strs') {
        return false;
    }
    unk4 = (unsigned short*)new char[size & ~1];
    unsigned short* c = unk4;
    for (unsigned int i = 0; i < size >> 1; i++) {
        fn_read16(&r, c);
        c++;
    }
    // The sound names
    r.fn_800988D8(4, 0);
    fn_read32(&r, &magic);
    fn_read32(&r, &size);
    if (magic != 'wavs') {
        return false;
    }
    unk8 = new char[size];
    fn_read(&r, unk8, size);
    return true;
}

Struct_8006DBF8* Struct_8006D244::fn_8006DBF8(unsigned int id) {
    int lo = 0;
    int hi = unk0 - 1;
    while (hi >= lo) {
        int mid = (lo + hi) / 2;
        Struct_8006DBF8* e = &unkC[mid];
        if (id == e->unk0) {
            return e;
        }
        if (id < e->unk0) {
            hi = mid - 1;
        } else {
            lo = mid + 1;
        }
    }
    return 0;
}

bool fn_8006DC58(const char* s, unsigned int* id) {
    int group;
    unsigned int number;
    if (sscanf(s, "%d-%d", &group, &number) == 2) {
        *id = (group << 16) | (number & 0xFFFF);
        return true;
    }
    return false;
}

int fn_8006DCBC(unsigned short* out, const unsigned short* s) {
    // NON-MATCHING: instruction order
    unsigned short* p = out;
    int n = 0;
    for (; *s != 0; s++, p++, n++) {
        *p = *s;
    }
    out[n] = 0;
    return n;
}

int fn_8006DCF8(const unsigned short* s) {
    int n = 0;
    for (; *s != 0; s++, n++) {
    }
    return n;
}
