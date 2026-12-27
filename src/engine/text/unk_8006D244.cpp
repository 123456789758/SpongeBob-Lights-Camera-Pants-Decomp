// The file name is made up (the original's isn't known).
// String tables: .stb files of 16-bit text (and the sound waves that go with it), looked up by
// "group-number" ids. The names are made up.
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

// Reads words, half words and bytes (the first two turned round if the file's the other way
// round)
static inline Struct_80098734& operator>>(Struct_80098734& r, unsigned int& v) {
    fn_read(&r, &v, 4);
    if (r.unk10 != 0) {
        v = (v << 24) | ((v & 0xFF00) << 8) | ((v >> 8) & 0xFF00) | (v >> 24);
    }
    return r;
}

static inline Struct_80098734& operator>>(Struct_80098734& r, unsigned short& v) {
    fn_read(&r, &v, 2);
    if (r.unk10 != 0) {
        v = (v << 8) | ((unsigned int)v >> 8);
    }
    return r;
}

static inline Struct_80098734& operator>>(Struct_80098734& r, unsigned char& v) {
    fn_read(&r, &v, 1);
    return r;
}

static inline Struct_80098734& operator>>(Struct_80098734& r, float& v) {
    return r >> (unsigned int&)v;
}

// Reads length 16-bit characters
static inline void fn_readText(Struct_80098734& r, unsigned short* c, unsigned int length) {
    for (unsigned int i = 0; i < length; i++) {
        r >> *c;
        c++;
    }
}

// 0x8006D244
Struct_8006D244::Struct_8006D244() {
    unk0 = 0;
    unk4 = 0;
    unk8 = 0;
    unkC = 0;
}

// 0x8006D25C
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

// 0x8006D2F0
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

// 0x8006D408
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

// 0x8006D494
bool Struct_8006D244::fn_8006D494(const char* name) {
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
    // Every chunk starts with its tag and size (the first has the number of entries too)
    unsigned int magic;
    unsigned int size;
    unsigned int n;
    r >> magic >> size >> n;
    if (magic != 'stab') {
        return false;
    }
    // The entries
    unk0 = n;
    unkC = new Struct_8006DBF8[unk0];
    for (int i = 0; i < unk0; i++) {
        unsigned int id;
        unsigned int offset;
        unsigned char waves;
        unsigned char pad;
        unsigned short waveOffset;
        float value;
        r >> id >> offset >> waves >> pad >> waveOffset >> value;
        unkC[i].unk0 = id;
        unkC[i].unk4 = offset;
        unkC[i].unk8 = waves;
        unkC[i].unkA = waveOffset;
        unkC[i].unkC = value;
    }
    // The text
    r.fn_800988D8(4, 0);
    r >> magic >> n;
    if (magic != 'strs') {
        return false;
    }
    unk4 = (unsigned short*)new char[n & ~1];
    fn_readText(r, unk4, n >> 1);
    // The sound names
    r.fn_800988D8(4, 0);
    r >> magic >> n;
    if (magic != 'wavs') {
        return false;
    }
    unk8 = new char[n];
    fn_read(&r, unk8, n);
    return true;
}

// 0x8006DBF8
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

// 0x8006DC58
bool fn_8006DC58(const char* s, unsigned int* id) {
    int group;
    unsigned int number;
    if (sscanf(s, "%d-%d", &group, &number) == 2) {
        *id = (group << 16) | (number & 0xFFFF);
        return true;
    }
    return false;
}

// 0x8006DCBC
int fn_8006DCBC(unsigned short* out, const unsigned short* s) {
    int n;
    for (n = 0; s[n] != 0; n++) {
        out[n] = s[n];
    }
    out[n] = 0;
    return n;
}

// 0x8006DCF8
int fn_8006DCF8(const unsigned short* s) {
    int n = 0;
    for (; *s != 0; s++, n++) {
    }
    return n;
}
