// The file name is made up (the original's isn't known).
// The list of archives (opening and closing them, and which one holds a file), and a file being read
// that may be inside one of them. The names are made up.
#include "engine/files/unk_80098F50.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/files/unk_800A02C8.h"
#include <string.h>

// The archives
Struct_80009A94<Struct_80096234*> lbl_804BFF4C;

// 0x800994B4
void fn_800994B4() {
    for (unsigned int i = 0; i < lbl_804BFF4C.unk4; i++) {
        delete lbl_804BFF4C[i];
    }
    lbl_804BFF4C.fn_clear();
}

// 0x80099558
Struct_80096234* fn_80099558(const char* name) {
    Struct_80096234* a = new Struct_80096234;
    if (a->fn_800962F0(name)) {
        lbl_804BFF4C.fn_80009A94(a);
        return a;
    }
    delete a;
    return 0;
}

// 0x80099614
bool fn_80099614(Struct_80096234* archive) {
    for (unsigned int i = 0; i < lbl_804BFF4C.unk4; i++) {
        if (lbl_804BFF4C[i] == archive) {
            delete lbl_804BFF4C[i];
            lbl_804BFF4C.fn_eraseOrdered(i);
            return true;
        }
    }
    return false;
}

// A file's name as the archives have it (lower case, forward slashes)
static inline void fn_archivePath(Struct_8009A2A8& path) {
    path.fn_8009AE88();
    path.fn_8009B1B8('\\', '/');
}

// 0x800996DC
Struct_8009A2A8 fn_800996DC(const char* name) {
    Struct_8009A2A8 path(name);
    fn_archivePath(path);
    for (int i = lbl_804BFF4C.unk4; i-- != 0;) {
        if (lbl_804BFF4C[i]->unk4.fn_80099F0C(path) != 0) {
            return lbl_804BFF4C[i]->unk0;
        }
    }
    return name;
}

// 0x800997A8
int fn_800997A8(const char* name, unsigned int* offset) {
    Struct_8009A2A8 path(name);
    fn_archivePath(path);
    for (int i = lbl_804BFF4C.unk4; i-- != 0;) {
        Struct_800962F0* e = lbl_804BFF4C[i]->unk4.fn_80099F0C(path);
        if (e != 0) {
            if (offset != 0) {
                Struct_8009A2A8 archive(lbl_804BFF4C[i]->unk0);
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

// 0x80099910
Struct_80099910::Struct_80099910() {
    unk10 = 0;
    unk14 = 0;
    unk18 = 0;
    unkC = 0;
}

// 0x8009994C
Struct_80099910::~Struct_80099910() {
    if (unk10 != 0) {
        fn_80099B60();
    }
}

// 0x800999C8
bool Struct_80099910::fn_800999C8(const char* name, unsigned int mode) {
    fn_80099B60();
    Struct_8009A2A8 path(name);
    fn_archivePath(path);
    for (int i = lbl_804BFF4C.unk4; i-- != 0;) {
        Struct_800962F0* e = lbl_804BFF4C[i]->unk4.fn_80099F0C(path);
        if (e != 0) {
            unk14 = e->unk0;
            unk18 = e->unk4;
            name = lbl_804BFF4C[i]->unk0.unk0;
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

// 0x80099B60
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

// 0x80099BB8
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

// 0x80099CD8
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

// 0x80099D44
int Struct_80099910::fn_vt14() {
    return unk18;
}

// 0x80099D4C
int Struct_80099910::fn_vt18(void* buf, int size) {
    if (unk10 != 0) {
        if (unkC & 1) {
            if (unk14 != 0) {
                int pos = fn_800A0E10(unk10) - unk14;
                int over = size + pos - unk18;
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

// 0x80099E3C
int Struct_80099910::fn_vt1C(const void* buf, int size) {
    unk8 = -10;
    return 0;
}

// 0x80099E4C
int Struct_80099910::fn_vt20(void* buf, int offset, int size) {
    if (unk10 != 0) {
        if (unkC & 0x20) {
        int over = offset + size - unk18;
        if (over > 0) {
            size -= over;
            size = (size + 31) & ~31;
        }
        return fn_800A0F7C(buf, offset + unk14, size, unk10);
        }
        unk8 = -10;
        return 0;
    }
    unk8 = -1;
    return 0;
}

// 0x80099EDC
int Struct_80099910::fn_vt24(int request, void* status) {
    return fn_800A109C(request, status);
}

// 0x80099F04
int Struct_80099910::fn_vt28() {
    return 0;
}

// 0x80099F0C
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
