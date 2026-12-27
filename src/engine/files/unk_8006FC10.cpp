// The file name is made up (the original's isn't known).
// The memory card: mounting and checking it, and reading, writing and deleting the save file a
// step at a time. The names are made up.
#include "engine/objects/unk_80021BB0.h"
#include "engine/scripts/unk_8006D004.h"
#include "engine/physics/unk_8000B700.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/files/unk_80098F50.h"
#include <stdio.h>
#include <string.h>

// The memory card operations going on
extern int lbl_804E6958;

// 0x8006FC10
Struct_8006FC10::~Struct_8006FC10() {
    if (unk20 != 0) {
        fn_80095A24(unk20);
    }
}

// 0x8006FCAC
int Struct_8006FC10::fn_vt10(int slot) {
    return fn_8007062C(fn_80070520(slot));
}

// 0x8006FCE4
int Struct_8006FC10::fn_vt14(int slot) {
    if (unk8 != 0) {
        return 2;
    }
    unkC = slot;
    return 0;
}

// 0x8006FD04
int Struct_8006FC10::fn_8006FD04(const char* name, void* buf, int size) {
    if (fn_800704E0(3)) {
        unkA4 = name;
        unkA8 = buf;
        unkAC = size;
        return 0;
    }
    return 2;
}

// 0x8006FD80
int Struct_8006FC10::fn_8006FD80(const char* name, void* buf, int size) {
    if (fn_800704E0(4)) {
        unkA4 = name;
        unkA8 = buf;
        unkAC = size;
        return 0;
    }
    return 2;
}

// 0x8006FDFC
int Struct_8006FC10::fn_8006FDFC(const char* name) {
    if (fn_800704E0(5)) {
        unkA4 = name;
        return 0;
    }
    return 2;
}

// 0x8006FE58
int Struct_8006FC10::fn_vt18() {
    bool started = fn_800704E0(1);
    int result = 2;
    if (started) {
        result = 0;
    }
    return result;
}

// 0x8006FE8C
int Struct_8006FC10::fn_8006FE8C() {
    bool started = fn_800704E0(2);
    int result = 2;
    if (started) {
        result = 0;
    }
    return result;
}

// 0x8006FEC0
int Struct_8006FC10::fn_8006FEC0(const char* name) {
    if (fn_800704E0(6)) {
        unkA4 = name;
        return 0;
    }
    return 2;
}

// The save file as it's written: its checksum, the game's name and maker, then the icon
struct Struct_8006FF1C_Save {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ char unk4[0x20];
    /* 0x24 */ char unk24[0x20];
    /* 0x44 */ char unk44[1];
};

// 0x8006FF1C
int Struct_8006FC10::fn_vt2C(float dt) {
    if (unk8 != 0) {
        int result = CARDGetResultCode(unkC);
        if (result == CARD_RESULT_BUSY) {
            return 2;
        }
        switch (unk8) {
        case 1:
            result = fn_80070520(unkC);
            if (result == CARD_RESULT_READY) {
                unk20 = fn_800959F4(CARD_WORKAREA_SIZE, 0);
                if (unk20 != 0) {
                    result = CARDMountAsync(unkC, unk20, 0, 0);
                    if (result != CARD_RESULT_READY) {
                        fn_80095A24(unk20);
                        unk20 = 0;
                    }
                } else {
                    result = CARD_RESULT_NOCARD;
                }
            }
            fn_80070564(2, result, false);
            break;
        case 2:
            if (result == CARD_RESULT_READY || result == CARD_RESULT_BROKEN) {
                unk10 = true;
                result = CARDCheckAsync(unkC, 0);
            }
            if (unk4 == 1 && (result == CARD_RESULT_ENCODING || result == CARD_RESULT_BROKEN)) {
                unk8 = 3;
            } else {
                fn_80070564(3, result, false);
            }
            break;
        case 3:
            switch (unk4) {
            case 1:
                if (result == CARD_RESULT_BROKEN || result == CARD_RESULT_ENCODING) {
                    result = CARDFormatAsync(unkC, 0);
                }
                fn_80070564(7, result, false);
                break;
            case 2:
                if (result == CARD_RESULT_READY) {
                    s32 bytes;
                    s32 files;
                    result = CARDFreeBlocks(unkC, &bytes, &files);
                    if (result != CARD_RESULT_READY || files == 0) {
                        bytes = 0;
                    }
                    unk14.unk8.fn_8009B4D8("%d", bytes);
                }
                fn_80070564(0, result, false);
                break;
            case 5:
                if (result == CARD_RESULT_READY) {
                    result = CARDDeleteAsync(unkC, unkA4.unk0, 0);
                }
                fn_80070564(7, result, false);
                break;
            case 6:
                if (result == CARD_RESULT_READY) {
                    result = CARDOpen(unkC, unkA4.unk0, &unk24);
                    if (result == CARD_RESULT_READY) {
                        unk11 = true;
                    }
                }
                fn_80070564(0, result, false);
                break;
            case 3:
                if (result == CARD_RESULT_READY) {
                    result = CARDOpen(unkC, unkA4.unk0, &unk24);
                    if (result == CARD_RESULT_READY) {
                        unk11 = true;
                        Struct_8006FF1C_Save* save = (Struct_8006FF1C_Save*)unkA8;
                        memcpy(save->unk4, "Lights, Camera, PANTS!          ", 0x20);
                        memcpy(save->unk24, "THQ Studio Australia, 2005      ", 0x20);
                        Struct_80099910 file;
                        if (file.fn_800999C8("static.raw", 1)) {
                            file.fn_vt18(save->unk44, file.fn_vt14());
                            file.fn_80099B60();
                        } else {
                            break;
                        }
                        save->unk0 = fn_800919C0(save->unk4, unkAC - 4);
                        result = CARDWriteAsync(&unk24, unkA8, unkAC, 0, 0);
                    } else if (result == CARD_RESULT_NOFILE) {
                        result = CARDCreateAsync(unkC, unkA4.unk0, unkAC, &unk24, 0);
                        if (result == CARD_RESULT_READY) {
                            unk8 = 3;
                            break;
                        }
                    }
                }
                fn_80070564(5, result, false);
                break;
            case 4: {
                bool final = false;
                if (result == CARD_RESULT_READY) {
                    result = CARDOpen(unkC, unkA4.unk0, &unk24);
                    if (result == CARD_RESULT_READY) {
                        unk11 = true;
                        result = CARDGetStatus(unkC, unk24.fileNo, &unk38);
                        if (result == CARD_RESULT_READY) {
                            if (unk38.commentAddr == 4 && unk38.iconAddr == 0x44) {
                                result = CARDReadAsync(&unk24, unkA8, unkAC, 0, 0);
                            } else {
                                result = 9;
                                final = true;
                            }
                        }
                    }
                }
                fn_80070564(6, result, final);
                break;
            }
            }
            break;
        case 5:
            if (result == CARD_RESULT_READY) {
                CARDSetBannerFormat(&unk38, CARD_STAT_BANNER_NONE);
                CARDSetIconAnim(&unk38, CARD_STAT_ANIM_BOUNCE);
                unk38.iconAddr = 0x44;
                CARDSetIconFormat(&unk38, 0, CARD_STAT_ICON_RGB5A3);
                CARDSetIconSpeed(&unk38, 0, CARD_STAT_SPEED_SLOW);
                CARDSetIconFormat(&unk38, 1, CARD_STAT_ICON_NONE);
                CARDSetIconSpeed(&unk38, 1, CARD_STAT_SPEED_END);
                unk38.commentAddr = 4;
                result = CARDSetStatusAsync(unkC, unk24.fileNo, &unk38, 0);
            }
            fn_80070564(7, result, false);
            break;
        case 6: {
            bool final = false;
            if (result == CARD_RESULT_READY) {
                unsigned int* save = (unsigned int*)unkA8;
                if (*save != fn_800919C0(save + 1, unkAC - 4)) {
                    result = 9;
                    final = true;
                }
            }
            fn_80070564(0, result, final);
            break;
        }
        case 7:
            fn_80070564(0, result, false);
            break;
        }
    }
    return 0;
}

// 0x800704B4
int Struct_8006FC10::fn_vt30(int* result) {
    if (unk8 != 0) {
        return 2;
    }
    if (result != 0) {
        *result = (int)&unk14;
    }
    return 1;
}

// 0x800704E0
bool Struct_8006FC10::fn_800704E0(int op) {
    if (unk8 != 0) {
        return false;
    }
    unk4 = op;
    unk8 = 1;
    unk10 = false;
    unk11 = false;
    lbl_804E6958++;
    return true;
}

// 0x80070520
int Struct_8006FC10::fn_80070520(int slot) {
    s32 memSize;
    s32 sectorSize;
    int result = CARDProbeEx(slot, &memSize, &sectorSize);
    if (result == CARD_RESULT_READY && sectorSize != 0x2000) {
        result = CARD_RESULT_WRONGDEVICE;
    }
    return result;
}

// 0x80070564
void Struct_8006FC10::fn_80070564(int next, int result, bool final) {
    if (final) {
        unk14.unk4 = result;
        unk8 = 0;
    } else {
        if (result == CARD_RESULT_BUSY) {
            return;
        }
        if (result == CARD_RESULT_READY) {
            unk8 = next;
        } else {
            unk8 = 0;
        }
        unk14.unk4 = fn_8007062C(result);
    }
    if (unk8 == 0) {
        if (unk11) {
            CARDClose(&unk24);
        }
        if (unk10) {
            CARDUnmount(unkC);
        }
        if (unk20 != 0) {
            fn_80095A24(unk20);
            unk20 = 0;
        }
        lbl_804E6958--;
    }
}

// 0x8007062C
int Struct_8006FC10::fn_8007062C(int result) {
    switch (result) {
    case CARD_RESULT_READY:
        return 0;
    case CARD_RESULT_BUSY:
        return 2;
    case CARD_RESULT_ENCODING:
    case CARD_RESULT_BROKEN:
        return 5;
    case CARD_RESULT_INSSPACE:
    case CARD_RESULT_NOENT:
        return 6;
    case CARD_RESULT_NOFILE:
        return 8;
    case CARD_RESULT_EXIST:
        return 7;
    case CARD_RESULT_IOERROR:
        return 10;
    case CARD_RESULT_WRONGDEVICE:
        return 11;
    default:
        return 4;
    }
}

// 0x80070698
int Struct_8006FC10::fn_vt34() {
    return -1;
}

// 0x800706A0
int Struct_8006FC10::fn_vt1C() {
    return -1;
}

// 0x800706A8
int Struct_8006FC10::fn_vt24() {
    return -1;
}

// 0x800706B0
int Struct_8006FC10::fn_vt20() {
    return -1;
}

// 0x800706B8
int Struct_8006FC10::fn_vt38() {
    return -1;
}

// 0x800706C0
int Struct_8006FC10::fn_vt3C() {
    return -1;
}

// 0x800706C8
int Struct_8006FC10::fn_vt40() {
    return -1;
}

// 0x800706D0
unsigned int Struct_8006FC10::fn_vt44() {
    return -1;
}

// 0x800706D8
int Struct_8006FC10::fn_vt48() {
    return -1;
}

inline Struct_8006FC10::Struct_8006FC10() {
    unk4 = 0;
    unk8 = 0;
    unkC = 0;
    unk20 = 0;
    unkA8 = 0;
    unkAC = 0;
    CARDInit();
}

// 0x800706E0
Struct_800706E0* fn_800706E0() {
    return new Struct_8006FC10;
}

// 0x80070784
void Struct_8006FC10::fn_vt0C() {}

// 0x80070788
int Struct_8006FC10::fn_vt28() {
    return -1;
}
