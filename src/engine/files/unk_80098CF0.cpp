// The file name is made up (the original's isn't known).
// A stream on memory. The names are made up.
#include "engine/files/unk_80098F50.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/files/unk_800A02C8.h"
#include <string.h>

// 0x80098CF0
Struct_80098CF0::Struct_80098CF0() {
    unk10 = 0;
    unk14 = 0;
    unk18 = 0;
    unk1C = 0;
}

// 0x80098D2C
Struct_80098CF0::~Struct_80098CF0() {}

// 0x80098D88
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

// 0x80098E00
int Struct_80098CF0::fn_vt10() {
    return unk10;
}

// 0x80098E08
int Struct_80098CF0::fn_vt14() {
    return unk14;
}

// 0x80098E10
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

// 0x80098E8C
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

// 0x80098F24
int Struct_80098CF0::fn_vt28() {
    return 0;
}

// 0x80098F2C
void Struct_80098CF0::fn_80098F2C(void* buf, unsigned int size, unsigned int capacity) {
    unk10 = 0;
    unk14 = size;
    unk18 = capacity;
    unk1C = (char*)buf;
    unkC = 0x4000001F;
}
