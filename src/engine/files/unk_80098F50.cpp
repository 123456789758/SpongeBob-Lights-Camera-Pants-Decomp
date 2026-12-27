// The file name is made up (the original's isn't known).
// A stream on a file on the disc (or the host). The names are made up.
#include "engine/files/unk_80098F50.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/files/unk_800A02C8.h"

// 0x80098F50
Struct_80098F50::Struct_80098F50() {
    unk10 = 0;
    unkC = 0;
}

// 0x80098F84
Struct_80098F50::~Struct_80098F50() {
    fn_8009912C();
}

// 0x80098FF4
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

// 0x8009912C
void Struct_80098F50::fn_8009912C() {
    if (unk10 != 0) {
        fn_800A096C(unk10);
        unk10 = 0;
    }
    unk8 = -1;
    unkC = 0;
}

// 0x8009917C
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

// 0x800991D8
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

// 0x80099234
int Struct_80098F50::fn_vt14() {
    //! @bug: a file whose size it cannot give is reported as -1 (not open), not -10
    if (unk10 != 0 && (unkC & 4)) {
        if (unkC & 4) {
            return fn_800A0E20(unk10);
        }
        unk8 = -10;
        return -1;
    }
    unk8 = -1;
    return -1;
}

// 0x80099294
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

// 0x80099328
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

// 0x800993BC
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

// 0x80099424
int Struct_80098F50::fn_vt24(int request, void* status) {
    return fn_800A109C(request, status);
}

// 0x8009944C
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

// 0x800994B0
// Does nothing
void fn_800994B0() {}
