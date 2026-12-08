// The file name is made up (the original's isn't known).
// Streams: a buffer in front of a stream, the streams' base, a stream on memory, a file on the disc,
// the list of archives (opening and closing them, and which one holds a file), and a file being read
// that may be inside one of the archives. The names are made up.
// NON-MATCHING: 9 of 53 functions still differ slightly (each stays below 100% only in the order of
// the setup before the lookup loops, the order two loads are scheduled in, a redundant branch pair,
// or two stack slots swapped).
#include "engine/unk_80098F50.h"
#include "engine/unk_8009597C.h"
#include <string.h>

// The disc's files: open (by name and mode), open on the host, close, seek, read, write, tell,
// flush, size, read ahead and wait
extern "C" {
void* fn_800A07EC(const char* name, int mode);
void* fn_800A0E28(const char* name);
void fn_800A096C(void* f);
int fn_800A09A0(void* f, int offset, int whence);
int fn_800A0A18(void* buf, int size, void* f);
int fn_800A0E08(const void* buf, int size, void* f);
int fn_800A0E10(void* f);
unsigned int fn_800A0E18(void* f);
int fn_800A0E20(void* f);
int fn_800A0F7C(void* buf, int offset, int size, void* f);
int fn_800A109C(int request, void* status);
}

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

Struct_80098734::~Struct_80098734() {
    if (unk0 != 0) {
        delete[] unk0;
    }
}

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

inline int Struct_80098734::fn_read(void* buf, unsigned int size) {
    if (unk8 + size <= unk4) {
        memcpy(buf, unk8, size);
        unk8 += size;
        return size;
    }
    return fn_80098A94(buf, size);
}

inline int Struct_80098734::fn_write(const void* buf, unsigned int size) {
    if (unk8 + size <= unk4) {
        memcpy(unk8, buf, size);
        unk8 += size;
        return size;
    }
    return fn_80098BB4(buf, size);
}

inline unsigned int Struct_80098734::fn_tell() {
    if (unk18) {
        return unk14->fn_vt10() + (unk8 - unk0);
    }
    return unk14->fn_vt10() + (unk8 - unk4);
}

void Struct_80098734::fn_800988D8(unsigned int n, char fill) {
    // NON-MATCHING: stack layout, offsets or constants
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
                char c;
                fn_read(&c, 1);
            }
        }
    }
}

int Struct_80098734::fn_80098A94(void* buf, unsigned int size) {
    // NON-MATCHING: branch layout; register allocation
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
    if (size > got) {
        size = got;
    }
    memcpy(buf, unk8, size);
    unk8 += size;
    return size;
}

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

Struct_80098C90::~Struct_80098C90() {}

int Struct_80098C90::fn_vt20(void* buf, int offset, int size) {
    return 0;
}

int Struct_80098C90::fn_vt24(int request, void* status) {
    return 0;
}

int Struct_80098C90::fn_vt28() {
    return -1;
}

Struct_80098CF0::Struct_80098CF0() {
    unk10 = 0;
    unk14 = 0;
    unk18 = 0;
    unk1C = 0;
}

Struct_80098CF0::~Struct_80098CF0() {}

int Struct_80098CF0::fn_vtC(int offset, int whence) {
    unsigned int pos;
    switch (whence) {
    case 1:
        pos = unk10 + offset;
        break;
    case 2:
        pos = unk14 + offset;
        break;
    case 0:
        pos = offset;
        break;
    default:
        return -1;
    }
    if ((int)pos < 0) {
        return -1;
    }
    if (pos > unk14) {
        return -1;
    }
    unk10 = pos;
    return 0;
}

int Struct_80098CF0::fn_vt10() {
    return unk10;
}

int Struct_80098CF0::fn_vt14() {
    return unk14;
}

int Struct_80098CF0::fn_vt18(void* buf, int size) {
    unsigned int left = unk14 - unk10;
    if (size > left) {
        unk8 = -3;
        size = left;
    }
    memcpy(buf, unk1C + unk10, size);
    unk10 += size;
    return size;
}

int Struct_80098CF0::fn_vt1C(const void* buf, int size) {
    unsigned int end = unk10 + size;
    if (end > unk14) {
        if (end > unk18) {
            unk8 = -3;
            size = unk18 - unk10;
            unk14 = unk18;
        } else {
            unk14 = end;
        }
    }
    memcpy(unk1C + unk10, buf, size);
    unk10 += size;
    return size;
}

int Struct_80098CF0::fn_vt28() {
    return 0;
}

void Struct_80098CF0::fn_80098F2C(void* buf, unsigned int size, unsigned int capacity) {
    unk10 = 0;
    unk14 = size;
    unk18 = capacity;
    unk1C = (char*)buf;
    unkC = 0x4000001F;
}

Struct_80098F50::Struct_80098F50() {
    unk10 = 0;
    unkC = 0;
}

Struct_80098F50::~Struct_80098F50() {
    fn_8009912C();
}

bool Struct_80098F50::fn_80098FF4(const char* name, int mode) {
    fn_8009912C();
    if (mode & 4) {
        mode |= 2;
    }
    if (mode & 8) {
        mode |= 2;
    }
    int m = 0;
    if (mode & 1) {
        m |= 1;
    }
    if (mode & 2) {
        m |= 2;
    }
    if (mode & 4) {
        m |= 4;
    }
    if (mode & 8) {
        m |= 8;
    }
    if (mode & 0x10) {
        mode = 0x10;
        unk10 = fn_800A0E28(name);
    } else {
        unk10 = fn_800A07EC(name, m);
    }
    if (unk10 != 0) {
        unk8 = 0;
        if (mode & 1) {
            unkC |= 1;
        }
        if (mode & 2) {
            unkC |= 2;
        }
        if (mode & 0x10) {
            unkC |= 0x40000024;
        } else {
            unkC |= 0x4000001C;
        }
    } else {
        unk8 = -9;
        return false;
    }
    return true;
}

void Struct_80098F50::fn_8009912C() {
    if (unk10 != 0) {
        fn_800A096C(unk10);
        unk10 = 0;
    }
    unk8 = -1;
    unkC = 0;
}

int Struct_80098F50::fn_vtC(int offset, int whence) {
    if (unk10 != 0) {
        if (unkC & 8) {
        return fn_800A09A0(unk10, offset, whence);
        }
        unk8 = -10;
        return -1;
    }
    unk8 = -1;
    return -1;
}

int Struct_80098F50::fn_vt10() {
    if (unk10 != 0) {
        if (unkC & 0x10) {
        return fn_800A0E10(unk10);
        }
        unk8 = -10;
        return -1;
    }
    unk8 = -1;
    return -1;
}

int Struct_80098F50::fn_vt14() {
    // NON-MATCHING: branch layout (1 fewer instruction than the original)
    if (unk10 != 0) {
        if (unkC & 4) {
            return fn_800A0E20(unk10);
        }
        unk8 = -10;
        return -1;
    }
    unk8 = -1;
    return -1;
}

int Struct_80098F50::fn_vt18(void* buf, int size) {
    if (unk10 != 0) {
        if (unkC & 1) {
        unsigned int n = fn_800A0A18(buf, size, unk10);
        if (n != size) {
            unk8 = -3;
            return n;
        }
        return size;
        }
        unk8 = -10;
        return 0;
    }
    unk8 = -1;
    return 0;
}

int Struct_80098F50::fn_vt1C(const void* buf, int size) {
    if (unk10 != 0) {
        if (unkC & 2) {
        unsigned int n = fn_800A0E08(buf, size, unk10);
        if (n != size) {
            unk8 = -6;
            return n;
        }
        return size;
        }
        unk8 = -10;
        return 0;
    }
    unk8 = -1;
    return 0;
}

int Struct_80098F50::fn_vt20(void* buf, int offset, int size) {
    if (unk10 != 0) {
        if (unkC & 0x20) {
        return fn_800A0F7C(buf, offset, size, unk10);
        }
        unk8 = -10;
        return 0;
    }
    unk8 = -1;
    return 0;
}

int Struct_80098F50::fn_vt24(int request, void* status) {
    return fn_800A109C(request, status);
}

int Struct_80098F50::fn_vt28() {
    if (unk10 != 0) {
        if (fn_800A0E18(unk10) == 0) {
            return 0;
        }
        unk8 = -6;
        return -1;
    }
    unk8 = -1;
    return -1;
}

// Does nothing
void fn_800994B0() {}

// The archives
Struct_80009A94<Struct_80096234*> lbl_804BFF4C;

void fn_800994B4() {
    for (unsigned int i = 0; i < lbl_804BFF4C.unk4; i++) {
        delete lbl_804BFF4C.unk0[i];
    }
    lbl_804BFF4C.fn_clear();
}

Struct_80096234* fn_80099558(const char* name) {
    Struct_80096234* a = new Struct_80096234;
    if (a->fn_800962F0(name)) {
        lbl_804BFF4C.fn_80009A94(a);
        return a;
    }
    delete a;
    return 0;
}

bool fn_80099614(Struct_80096234* archive) {
    // NON-MATCHING: branch layout
    unsigned int i = 0;
    Struct_80096234** p = lbl_804BFF4C.unk0;
    for (unsigned int n = lbl_804BFF4C.unk4; n != 0; n--) {
        if (*p == archive) {
            delete lbl_804BFF4C.unk0[i];
            lbl_804BFF4C.fn_eraseOrdered(i);
            return true;
        }
        p++;
        i++;
    }
    return false;
}

// A file's name as the archives have it (lower case, forward slashes)
static inline void fn_archivePath(Struct_8009A2A8& path) {
    path.fn_8009AE88();
    path.fn_8009B1B8('\\', '/');
}

Struct_8009A2A8 fn_800996DC(const char* name) {
    // NON-MATCHING: register moves, integer arithmetic; register allocation (2 more instructions than the original)
    Struct_8009A2A8 path(name);
    fn_archivePath(path);
    for (int i = lbl_804BFF4C.unk4; i-- != 0;) {
        if (lbl_804BFF4C.unk0[i]->unk4.fn_80099F0C(path) != 0) {
            return lbl_804BFF4C.unk0[i]->unk0;
        }
    }
    return name;
}

int fn_800997A8(const char* name, unsigned int* offset) {
    // NON-MATCHING: integer arithmetic; register allocation (1 more instruction than the original)
    Struct_8009A2A8 path(name);
    fn_archivePath(path);
    for (int i = lbl_804BFF4C.unk4; i-- != 0;) {
        Struct_800962F0* e = lbl_804BFF4C.unk0[i]->unk4.fn_80099F0C(path);
        if (e != 0) {
            if (offset != 0) {
                Struct_8009A2A8 archive(lbl_804BFF4C.unk0[i]->unk0);
                int before = 0;
                for (int j = 0; j < lbl_804BFF4C.unk4; j++) {
                    if (i != j) {
                        Struct_8009A2A8 other(lbl_804BFF4C.unk0[j]->unk0);
                        if (strcmp(other.unk0, archive.unk0) < 0) {
                            before += lbl_804BFF4C.unk0[j]->unk10;
                        }
                    }
                }
                *offset = before + e->unk0;
            }
            return e->unk0;
        }
    }
    return 0;
}

Struct_80099910::Struct_80099910() {
    unk10 = 0;
    unk14 = 0;
    unk18 = 0;
    unkC = 0;
}

Struct_80099910::~Struct_80099910() {
    if (unk10 != 0) {
        fn_80099B60();
    }
}

bool Struct_80099910::fn_800999C8(const char* name, unsigned int mode) {
    // NON-MATCHING: register moves, integer arithmetic; register allocation (2 more instructions than the original)
    fn_80099B60();
    Struct_8009A2A8 path(name);
    fn_archivePath(path);
    for (int i = lbl_804BFF4C.unk4; i-- != 0;) {
        Struct_800962F0* e = lbl_804BFF4C.unk0[i]->unk4.fn_80099F0C(path);
        if (e != 0) {
            unk14 = e->unk0;
            unk18 = e->unk4;
            name = lbl_804BFF4C.unk0[i]->unk0.unk0;
            break;
        }
    }
    if (mode & 2) {
        unk10 = fn_800A0E28(name);
        unkC |= 0x40000024;
    } else if (mode & 1) {
        unk10 = fn_800A07EC(name, 1);
        unkC |= 0x4000001D;
    } else {
        return false;
    }
    if (unk10 != 0) {
        if (unk14 == 0) {
            unk18 = fn_800A0E20(unk10);
        } else if (!(unkC & 0x20)) {
            fn_800A09A0(unk10, unk14, 0);
        }
        unk8 = 0;
        return true;
    }
    unk8 = -9;
    unkC = 0;
    return false;
}

void Struct_80099910::fn_80099B60() {
    if (unk10 != 0) {
        fn_800A096C(unk10);
        unk10 = 0;
    }
    unk8 = -1;
    unk14 = 0;
    unk18 = 0;
    unkC = 0;
}

int Struct_80099910::fn_vtC(int offset, int whence) {
    if (unk10 != 0) {
        if (unkC & 8) {
            if (unk14 != 0) {
                if (whence == 0) {
                    offset += unk14;
                } else if (whence == 2) {
                    whence = 0;
                    offset = unk18 + offset;
                    offset = unk14 + offset;
                } else if (whence != 1) {
                    unk8 = -5;
                    return -1;
                }
                int r = fn_800A09A0(unk10, offset, whence);
                int pos = fn_800A0E10(unk10) - unk14;
                if (pos < 0) {
                    r = fn_800A09A0(unk10, unk14, 0);
                } else if (pos > unk18) {
                    r = fn_800A09A0(unk10, unk14 + unk18, 0);
                    unk8 = -3;
                }
                return r;
            }
            return fn_800A09A0(unk10, offset, whence);
        }
        unk8 = -10;
        return -1;
    }
    unk8 = -1;
    return -1;
}

int Struct_80099910::fn_vt10() {
    if (unk10 != 0) {
        if (unkC & 0x10) {
        return fn_800A0E10(unk10) - unk14;
        }
        unk8 = -10;
        return -1;
    }
    unk8 = -1;
    return -1;
}

int Struct_80099910::fn_vt14() {
    return unk18;
}

int Struct_80099910::fn_vt18(void* buf, int size) {
    // NON-MATCHING: register allocation
    if (unk10 != 0) {
        if (unkC & 1) {
            if (unk14 != 0) {
                int over = size + (fn_800A0E10(unk10) - unk14) - unk18;
                if (over > 0) {
                    size -= over;
                    unk8 = -3;
                }
                fn_800A0A18(buf, size, unk10);
                return size;
            }
            unsigned int n = fn_800A0A18(buf, size, unk10);
            if (n != size) {
                unk8 = -3;
                return n;
            }
            return size;
        }
        unk8 = -10;
        return 0;
    }
    unk8 = -1;
    return 0;
}

int Struct_80099910::fn_vt1C(const void* buf, int size) {
    unk8 = -10;
    return 0;
}

int Struct_80099910::fn_vt20(void* buf, int offset, int size) {
    // NON-MATCHING: register allocation
    if (unk10 != 0) {
        if (unkC & 0x20) {
        int over = offset + size - unk18;
        if (over > 0) {
            size = (size - over + 31) & ~31;
        }
        return fn_800A0F7C(buf, offset + unk14, size, unk10);
        }
        unk8 = -10;
        return 0;
    }
    unk8 = -1;
    return 0;
}

int Struct_80099910::fn_vt24(int request, void* status) {
    return fn_800A109C(request, status);
}

int Struct_80099910::fn_vt28() {
    return 0;
}

Struct_800962F0* Struct_800964E4::fn_80099F0C(const Struct_8009A2A8& name) {
    unsigned int h = fn_hash(name.unk0);
    for (Node** link = &unk0[(unk8 - 1) & h]; *link != 0; link = &(*link)->unkC) {
        int d = strcmp((*link)->unk0.unk0, name.unk0);
        if (d == 0) {
            return &(*link)->unk4;
        }
        if (d > 0) {
            return 0;
        }
    }
    return 0;
}
