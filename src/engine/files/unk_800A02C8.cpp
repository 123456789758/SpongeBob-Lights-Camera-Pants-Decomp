// The file name is made up (the original's isn't known).
// Reading files from the disc: finding a file's number from its name (kept in a table), opening,
// seeking and reading with the drive's alignment rules, and reads that are queued and run one after
// another. The names are made up.
// NON-MATCHING: fn_800A0A18 and fn_800A0F7C differ in register numbers, fn_800A1250 and fn_800A1308 in the hash's add order and a register.
#include "engine/files/unk_800A02C8.h"
#include "engine/util/unk_8009A140.h"
#include "dolphin/os.h"
#include <stdio.h>
#include <string.h>

static Struct_80095A70* lbl_804E68F8;
static Struct_800A1188* lbl_804E68FC;
static Struct_800A0F7C* lbl_804E6900;
static Struct_800A0F7C* lbl_804E6904;
static bool (*lbl_804E6908)(int status);

// How much of the file is read through the buffer at a time
static int lbl_804E56A0 = 0x2800;

// Sets the check the drive's status is run through
void fn_800A02C8(bool (*check)(int status)) {
    lbl_804E6908 = check;
}

// Whether the drive is fine
bool fn_800A02D0() {
    s32 status = DVDGetDriveStatus();
    if (lbl_804E6908 != 0 && !lbl_804E6908(status)) {
        return false;
    }
    switch (status) {
    case -1:
    case 4:
    case 5:
    case 6:
    case 0xB:
        return false;
    }
    return true;
}

// A file's number on the disc (-1 if there is no such file)
int fn_800A0358(const char* path) {
    if (path == 0 || *path == '\0' || lbl_804E68FC == 0) {
        return -1;
    }
    Struct_8009A2A8 name(path);
    int number;
    char* copy;
    const char* key;
    name.fn_8009AE88();
    name.fn_8009B1B8('\\', '/');
    key = name.unk0;
    int* found = lbl_804E68FC->fn_800A1250(key);
    if (found != 0) {
        return *found;
    }
    number = DVDConvertPathToEntrynum(name.unk0);
    copy = (char*)lbl_804E68F8->fn_80095D78(name.fn_length() + 1);
    strcpy(copy, name.unk0);
    lbl_804E68FC->fn_800A1308(copy, number);
    return number;
}

extern "C" {
void fn_800A044C() {
    lbl_804E68F8 = new Struct_80095A70(1, 0x1000);
    lbl_804E68FC = new Struct_800A1188(0x100);
    DVDInit();
}

void fn_800A04B0() {
    if (lbl_804E68FC != 0) {
        delete lbl_804E68FC;
        lbl_804E68FC = 0;
    }
    if (lbl_804E68F8 != 0) {
        delete lbl_804E68F8;
        lbl_804E68F8 = 0;
    }
}
}

void fn_800A0564(char next);

// A read in the queue is done
void fn_800A0514(s32 result, DVDFileInfo* file) {
    if (lbl_804E6900 != 0) {
        lbl_804E6900->unk4 = result == lbl_804E6900->unk14 ? 2 : 0;
        fn_800A0564(1);
    }
}

// Starts the first read in the queue (after the one that is done if next is set)
void fn_800A0564(char next) {
    if (lbl_804E6900 != 0) {
        if (next != 0) {
            lbl_804E6900 = lbl_804E6900->unk20;
            if (lbl_804E6900 == 0) {
                lbl_804E6904 = 0;
                return;
            }
        }
        Struct_800A0F7C* r = lbl_804E6900;
        if (!DVDReadAsyncPrio(r->unk0, r->unk10, r->unk14, r->unk18, fn_800A0514, 2)) {
            r->unk4 = 0;
            fn_800A0564(1);
        }
    }
}

// Opens a file for reading (0 if it can't be)
void* fn_800A07EC(const char* name, int mode) {
    if ((mode & 1) == 1) {
        if ((mode & 2) != 0) {
            return 0;
        }
    } else if ((mode & 0xE) != 0) {
        return 0;
    }
    int number = fn_800A0358(name);
    if (number < 0) {
        return 0;
    }
    Struct_800A07EC* f = (Struct_800A07EC*)fn_800959F4(sizeof(Struct_800A07EC), 0);
    if (!DVDFastOpen(number, f)) {
        fn_80095A24(f);
        return 0;
    }
    f->unk3C = f->length;
    f->unk44 = 0;
    f->unk40 = 0;
    f->unk4C = 0;
    f->unk48 = 0;
    return f;
}

void fn_800A096C(void* file) {
    DVDClose((Struct_800A07EC*)file);
    fn_80095A24(file);
}

// Moves to offset (from the start 0, from here 1, from the end 2)
int fn_800A09A0(void* file, int offset, int whence) {
    Struct_800A07EC* f = (Struct_800A07EC*)file;
    switch (whence) {
    case 0:
        f->unk40 = offset;
        break;
    case 1:
        f->unk40 += offset;
        break;
    case 2:
        f->unk40 = f->unk3C - offset;
        break;
    }
    if (f->unk40 < 0) {
        f->unk40 = 0;
    } else if (f->unk40 > f->unk3C) {
        f->unk40 = f->unk3C;
    }
    return 0;
}

// Reads length bytes at offset from the disc once, waiting for the drive (how many were read, below 0
// if it failed)
static inline s32 fn_readOnce(Struct_800A07EC* f, void* buf, int length, const int& offset) {
    DVDReadAsyncPrio(f, buf, length, offset, 0, 2);
    while (DVDGetCommandBlockStatus(&f->cb) != 0) {
        while (!fn_800A02D0()) {
            OSYieldThread();
        }
    }
    return DVDGetTransferredSize(f);
}

// Reads length bytes at offset from the disc, trying again if it fails
static inline void fn_readBlocking(Struct_800A07EC* f, void* buf, int length, const int& offset, const char* format) {
    s32 result;
    while ((result = fn_readOnce(f, buf, length, offset)) < 0) {
        printf(format, offset, length, result);
    }
}

// Reads up to size bytes from where the file is (the number of bytes)
int fn_800A0A18(void* buf, int size, void* file) {
    // NON-MATCHING: register moves; register allocation (1 fewer instruction than the original)
    int length;
    Struct_800A07EC* f = (Struct_800A07EC*)file;
    length = f->unk3C - f->unk40;
    if (size < length) {
        length = size;
    }
    if (length == 0) {
        return 0;
    }
    if (f->unk40 % 4 == 0 && ((unsigned int)buf & 0x1F) == 0 && length % 0x20 == 0) {
        fn_readBlocking(f, buf, length, f->unk40, "ngcfread() - read error at file offset %d for %d bytes. (res=%d)\n");
    } else {
        char* temp = (char*)fn_800959F4(0x2800, 0);
        int left = length;
        char* dst = (char*)buf;
        int offset = f->unk40;
        if (offset % 4 != 0) {
            int start = offset / 4 * 4;
            fn_readBlocking(f, temp, 0x20, start, "ngcfread() - read error at file offset %d for %d bytes (res=%d)\n");
            int skip = f->unk40 - start;
            int n = 0x20 - skip;
            if (n > length) {
                n = length;
            }
            memcpy(dst, temp + skip, n);
            dst += n;
            left = length - n;
            offset = start + 0x20;
        }
        while (left > 0) {
            int chunk = 0x2800;
            if (left < 0x2800) {
                chunk = (left + 0x1F) & ~0x1F;
            }
            fn_readBlocking(f, temp, chunk, offset, "ngcfread() - read error at file offset %d for %d bytes (res=%d). Retrying...\n");
            int n = lbl_804E56A0;
            if (left < n) {
                n = left;
            }
            memcpy(dst, temp, n);
            dst += n;
            left -= 0x2800;
            offset += 0x2800;
        }
        fn_80095A24(temp);
    }
    f->unk40 += length;
    return length;
}

// What a file can't do: write, and whether it's at its end; where it is, and how big it is
int fn_800A0E08(const void* buf, int size, void* file) {
    return 0;
}

int fn_800A0E10(void* file) {
    return ((Struct_800A07EC*)file)->unk40;
}

unsigned int fn_800A0E18(void* file) {
    return 0;
}

int fn_800A0E20(void* file) {
    return ((Struct_800A07EC*)file)->unk3C;
}

// Opens a file for writing (0 if it can't be)
void* fn_800A0E28(const char* name) {
    int number = fn_800A0358(name);
    if (number < 0) {
        return 0;
    }
    Struct_800A07EC* f = (Struct_800A07EC*)fn_800959F4(sizeof(Struct_800A07EC), 0);
    if (!DVDFastOpen(number, f)) {
        fn_80095A24(f);
        return 0;
    }
    f->unk3C = f->length;
    f->unk44 = 1;
    f->unk4C = 0;
    f->unk48 = 0;
    return f;
}

// Queues a read of size bytes at offset into buf (the read)
int fn_800A0F7C(void* buf, int offset, int sizeArg, void* file) {
    // NON-MATCHING: register allocation
    Struct_800A07EC* f = (Struct_800A07EC*)file;
    unsigned int size = sizeArg;
    Struct_800A0F7C* r = (Struct_800A0F7C*)fn_800959F4(sizeof(Struct_800A0F7C), 0);
    r->unk0 = f;
    r->unk4 = 1;
    r->unk8 = 0;
    r->unkC = size;
    r->unk10 = (char*)buf;
    r->unk18 = offset;
    if (size + offset > (unsigned int)f->unk3C) {
        size = f->unk3C - offset;
        r->unk8 = 1;
        r->unkC = size;
        if ((size & 0x1F) != 0) {
            size = ((size >> 5) + 1) * 0x20;
        }
    }
    r->unk14 = size;
    bool idle = lbl_804E6900 == 0;
    Struct_800A0F7C_Node* node = (Struct_800A0F7C_Node*)fn_800959F4(sizeof(Struct_800A0F7C_Node), 0);
    node->unk4 = 0;
    node->unk0 = r;
    r->unk1C = f;
    if (f->unk48 == 0) {
        f->unk48 = node;
        f->unk4C = node;
    } else {
        f->unk4C->unk4 = node;
        f->unk4C = node;
    }
    r->unk20 = 0;
    if (lbl_804E6900 == 0) {
        lbl_804E6900 = r;
    } else {
        lbl_804E6904->unk20 = r;
    }
    lbl_804E6904 = r;
    if (idle) {
        fn_800A0564(0);
    }
    return (int)r;
}

// Checks on a queued read (1 while it's reading, 2 or 3 when it's done; status is how many bytes)
int fn_800A109C(int request, void* status) {
    // NON-MATCHING: register allocation
    Struct_800A0F7C* r = (Struct_800A0F7C*)request;
    int state = r->unk4;
    *(int*)status = r->unkC;
    if (state != 1) {
        if (state == 2) {
            state += r->unk8;
        } else if (state == 0) {
            *(int*)status = 0;
        }
        Struct_800A07EC* f = r->unk1C;
        Struct_800A0F7C_Node* first = f->unk48;
        Struct_800A0F7C_Node* n = first;
        Struct_800A0F7C_Node* prev = first;
        for (; n != 0; n = n->unk4) {
            if (n->unk0 == r) {
                if (prev == n) {
                    f->unk48 = first->unk4;
                    if (n == f->unk4C) {
                        f->unk4C = 0;
                    }
                } else {
                    prev->unk4 = n->unk4;
                    if (n == f->unk4C) {
                        f->unk4C = prev;
                    }
                }
                fn_80095A24(n);
                break;
            }
            prev = n;
        }
        fn_80095A24(r);
    }
    return state;
}

Struct_800A1188::Struct_800A1188(int size) {
    unk8 = size;
    unk0 = new Node*[size];
    int i = unk8;
    while (i-- != 0) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

Struct_800A1188::~Struct_800A1188() {
    fn_800A1400();
    delete[] unk0;
}

int* Struct_800A1188::fn_800A1250(const char* const& name) {
    // NON-MATCHING: instruction order; register allocation
    unsigned int hash = 0;
    for (const unsigned char* p = (const unsigned char*)name; *p != 0; p++) {
        unsigned int sum = *p + hash;
        hash = (hash << 5) + sum;
    }
    for (Node** link = &unk0[hash & (unk8 - 1)]; *link != 0; link = &(*link)->unk8) {
        int c = strcmp((*link)->unk0, name);
        if (c == 0) {
            return &(*link)->unk4;
        }
        if (c > 0) {
            return 0;
        }
    }
    return 0;
}

bool Struct_800A1188::fn_800A1308(const char* const& name, const int& value) {
    // NON-MATCHING: instruction order; register allocation
    unsigned int hash = 0;
    for (const unsigned char* p = (const unsigned char*)name; *p != 0; p++) {
        unsigned int sum = *p + hash;
        hash = (hash << 5) + sum;
    }
    Node** link = &unk0[hash & (unk8 - 1)];
    for (; *link != 0; link = &(*link)->unk8) {
        int c = strcmp(name, (*link)->unk0);
        if (c == 0) {
            return false;
        }
        if (c < 0) {
            break;
        }
    }
    Node* n = (Node*)lbl_804E68F8->fn_80095D78(sizeof(Node));
    n->unk0 = name;
    n->unk4 = value;
    n->unk8 = *link;
    *link = n;
    unk4++;
    return true;
}

void Struct_800A1188::fn_800A1400() {
    int i = unk8;
    while (i-- != 0) {
        for (Node* n = unk0[i]; n != 0; n = n->unk8) {
        }
        unk0[i] = 0;
    }
    unk4 = 0;
}
