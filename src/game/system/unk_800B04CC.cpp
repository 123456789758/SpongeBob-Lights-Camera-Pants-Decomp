// The file name is made up (the original's isn't known).
// The console side of the game: the reset button (a thread watching it, and the check the disc reads run
// through: when the disc cover opens, the wrong or no disc is in, or the drive has an error, it stops the
// game and writes a message on the frame buffer until the disc is right again), and the reader for the
// texture files. The names are made up.
#include "game/system/unk_800B04CC.h"
#include "game/movies/unk_800B18E0.h"
#include "game/movies/unk_800B3784.h"
#include "game/rendering/unk_800AEF4C.h"
#include "engine/util/unk_8009A140.h"
#include "engine/files/unk_800A02C8.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/sound/unk_80071310.h"
#include "engine/input/unk_80029550.h"
#include "engine/cutscenes/unk_80054C8C.h"
#include "engine/scripts/unk_8006D004.h"
#include "dolphin/gx.h"
#include "dolphin/mtx.h"
#include "dolphin/dvd.h"
#include "dolphin/os.h"
#include "dolphin/vi.h"
#include "engine/rendering/unk_80310BE0.h"
#include "engine/rendering/unk_803128D8.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// RenderWare (only the parts used)
struct RwRaster;
extern "C" {
bool RwGameCubeGetXFBs(void** xfb0, void** xfb1);
// Reads bytes and 32-bit words from a stream
unsigned int RwStreamRead(RwStream* stream, void* data, unsigned int size);
RwStream* RwStreamReadInt32(RwStream* stream, int* data, unsigned int size);
// The rasters and their levels (_rwDlTextureRasterCreate makes room for the levels)
RwRaster* RwRasterCreate(int width, int height, int depth, int flags);
bool RwRasterDestroy(RwRaster* raster);
int RwRasterGetNumLevels(RwRaster* raster);
unsigned char* RwRasterLock(RwRaster* raster, unsigned char level, int mode);
RwRaster* RwRasterUnlock(RwRaster* raster);
unsigned char* RwRasterLockPalette(RwRaster* raster, int mode);
RwRaster* RwRasterUnlockPalette(RwRaster* raster);
int _rwDlTextureRasterCreate(RwRaster* raster, unsigned char levels);
RwTexture* RwTextureCreate(RwRaster* raster);
// Where in a raster the GameCube's part is
extern int lbl_804E70A0;
}
struct Struct_800B2D78_Engine {
    /* 0x00 */ int unk0[8];
    // Sets a render state
    /* 0x20 */ int (*unk20)(int state, int value, void* engine);
    /* 0x24 */ int unk24[68];
    // Allocates and frees memory
    /* 0x134 */ void* (*unk134)(unsigned int size, unsigned int hint);
    /* 0x138 */ void (*unk138)(void* p);
};
extern "C" Struct_800B2D78_Engine* RwEngineInstance;

// defined in the engine (the screen's size, the game's other systems)
extern Struct_80021F3C* lbl_804E6798;
extern Struct_8006FB30* lbl_804E675C;

// Whether the reset thread is done (it starts out set)
unsigned char lbl_804E56E0 = 1;

// Whether the system is set up
int lbl_804E6950;
// Whether the reset button has been let go, and whether the game's been reset
bool lbl_804E6954;
bool lbl_804E6955;
// How many fatal errors have been shown
int lbl_804E6958;

// The thread that watches the reset button, and its stack
OSThread lbl_804C0FB0;
unsigned char lbl_804C12C8[0x1000];

// Watches the reset button: a reset is asked for when it's let go (gives whether one is)
inline bool fn_checkResetButton() {
    // Whether it was down
    static bool lbl_804E695C = false;
    BOOL enabled = OSDisableInterrupts();
    if (OSGetResetButtonState()) {
        lbl_804E695C = true;
    } else if (lbl_804E695C) {
        lbl_804E695C = false;
        lbl_804E6954 = true;
    }
    OSRestoreInterrupts(enabled);
    return lbl_804E6954;
}

// Resets the console if it's been asked for (the pad's first button held down goes to the menu)
static inline void fn_resetIfAsked(bool checkDisc) {
    if (lbl_804E6954 && lbl_804E6958 == 0) {
        lbl_804E6955 = true;
        fn_800708B0();
        if (lbl_804E6758 != 0) {
            lbl_804E6758->fn_vtA0(false);
        }
        VISetBlack(TRUE);
        VIFlush();
        VIWaitForRetrace();
        if (lbl_804E675C != 0) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(0, -1);
            if (pad != 0 && (pad->unk18 & 1)) {
                OSResetSystem(1, 0, TRUE);
            }
        }
        if (checkDisc) {
            if (!DVDCheckDisk()) {
                OSResetSystem(1, 0, FALSE);
            } else {
                OSResetSystem(0, OSGetResetCode(), FALSE);
            }
        } else {
            OSResetSystem(1, 0, FALSE);
        }
    }
}

static bool fn_800B06C8(int status);

// 0x800B04CC
// Registers the texture animations' scheme
void fn_800B04CC() {
    RtAnimRegisterInterpolationScheme(&lbl_803960A8);
}

// Not in the game (nothing calls it, so the linker left it out; its strings are still there): prints
// what an exception was, the registers, and the stack
void fn_printException(unsigned short error, OSContext* context, unsigned int dsisr, unsigned int dar) {
    switch (error) {
    case 15:  // protection
        printf("\n!!! Memory access violation !!!\n");
        break;
    case OS_ERROR_DSI:
        printf("\n!!! DSI exception !!!\n");
        break;
    default:
        printf("\n!!! Unknown exception %d !!!\n", error);
        break;
    }
    printf("\n--------- Context 0x%08x ---------\n", context);
    for (unsigned int i = 0; i < 16; i++) {
        printf("r%-2d   = 0x%08x   r%-2d = 0x%08x\n", i, context->gpr[i], i + 16, context->gpr[i + 16]);
    }
    printf("LR    = 0x%08x    CR = 0x%08x\n", context->lr, context->cr);
    printf("SRR0  = 0x%08x  SRR1 = 0x%08x\n", context->srr0, context->srr1);
    printf("DSISR = 0x%08x   DAR = 0x%08x\n", dsisr, dar);
    printf("\nStack Crawl:\n");
    printf("Address:      Back Chain    LR Save\n");
    unsigned int* frame = (unsigned int*)context->gpr[1];
    for (unsigned int i = 0; i < 16 && frame != 0 && frame != (unsigned int*)0xFFFFFFFF; i++) {
        printf("0x%08x:   0x%08x    0x%08x\n", frame, frame[0], frame[1]);
        frame = (unsigned int*)frame[0];
    }
    printf("\n");
}

// 0x800B04F4
// The reset thread: waits for the reset button
static void* fn_800B04F4(void* data) {
    lbl_804E56E0 = 0;
    while (lbl_804E56E0 == 0 && !fn_checkResetButton()) {
        VIWaitForRetrace();
    }
    lbl_804E56E0 = 1;
    return 0;
}

// 0x800B05AC
// Sets the video and the reset thread up
void fn_800B05AC() {
    fn_800A02C8(fn_800B06C8);
    lbl_804E6950 = 1;
    GXSetMisc(GX_MT_XF_FLUSH, 8);
    VIInit();
    if (OSCreateThread(&lbl_804C0FB0, fn_800B04F4, 0, lbl_804C12C8 + 0x1000, 0x1000, 16, 0)) {
        OSResumeThread(&lbl_804C0FB0);
    }
}

// 0x800B0630
// Ends the reset thread, blanks the screen and resets the console
void fn_800B0630() {
    if (lbl_804E56E0 == 0) {
        lbl_804E56E0 = 1;
        void* result;
        OSJoinThread(&lbl_804C0FB0, &result);
    }
    VISetBlack(TRUE);
    VIFlush();
    VIWaitForRetrace();
    OSResetSystem(2, 0, FALSE);
}

// 0x800B0690
// Whether the console is being reset
bool fn_800B0690() {
    return lbl_804E6955;
}

// 0x800B0698
// Waits until the disc is fine, giving the other threads their turn
void fn_800B0698(float dt) {
    while (!fn_800A02D0()) {
        OSYieldThread();
    }
}

// 0x800B06C8
// The disc check the disc reads run through (status is the drive's): resets if asked for, and when the
// drive has an error stops the game and writes a message on the frame buffer, then waits until the disc
// is right again. Gives false if the drive's still bad.
static bool fn_800B06C8(int status) {
    // Whether an error screen is up, and the state the drive was last in
    static bool lbl_804E695E = false;
    static int lbl_804E6960 = 0;
    fn_checkResetButton();
    fn_resetIfAsked(true);
    if (status != lbl_804E6960) {
        switch (status) {
        case -1:
        case 4:
        case 5:
        case 6:
        case 11: {
            if (!lbl_804E695E) {
                lbl_804E695E = true;
                fn_800708B0();
                if (lbl_804E6760 != 0) {
                    static_cast<Struct_800B1BE8*>(lbl_804E6760)->fn_800B3028();
                }
                if (lbl_804E6798 != 0) {
                    Struct_8005583C* player = static_cast<Struct_8005583C*>(lbl_804E6798->unk34);
                    if (player != 0) {
                        player->fn_80057884(true);
                    }
                }
                if (lbl_804E6758 != 0) {
                    lbl_804E6758->fn_vt98();
                }
            }
            GXDrawDone();
            VISetBlack(FALSE);
            VIWaitForRetrace();
            int size = (((unsigned short)lbl_804E5628 + 0xF) & 0xFFF0) * lbl_804E562C * 2;
            fn_800B4B0C(0x280, size);
            void* xfb0;
            void* xfb1;
            RwGameCubeGetXFBs(&xfb0, &xfb1);
            fn_800B4B18((unsigned char*)xfb1);
            fn_800B4C08(7);
            fn_800B4BD4(0);
            switch (status) {
            case 5:
                printf("DVD_STATE_COVER_OPEN\n");
                fn_800B4B20(2, 0xD, "The Disc Cover is open.");
                fn_800B4B20(2, 0xE, "If you want to continue the game,");
                fn_800B4B20(2, 0xF, "please close the Disc Cover.");
                break;
            case 4:
            case 6:
                printf("DVD_STATE_WRONG_DISK / DVD_STATE_NO_DISK\n");
                fn_800B4B20(2, 0xD, "Please insert the \"SpongeBob");
                fn_800B4B20(2, 0xE, "SquarePants: Lights, Camera, PANTS!\"");
                fn_800B4B20(2, 0xF, "Game Disc.");
                break;
            case 11:
                printf("DVD_STATE_RETRY\n");
                fn_800B4B20(2, 0xC, "The Game Disc could not be read.");
                fn_800B4B20(2, 0xD, "Please read the Nintendo GameCube");
                fn_800B4B20(2, 0xE, "Instruction Booklet for more");
                fn_800B4B20(2, 0xF, "information.");
                break;
            case -1:
                printf("DVD_STATE_FATAL_ERROR\n");
                fn_800B4B20(2, 0xC, "An error has occurred.");
                fn_800B4B20(2, 0xD, "Turn the power off and refer to");
                fn_800B4B20(2, 0xE, "the Nintendo GameCube Instruction");
                fn_800B4B20(2, 0xF, "Booklet for further instructions.");
                lbl_804E6958++;
                break;
            }
            DCFlushRange(xfb1, size);
            VISetNextFrameBuffer(xfb1);
            VIFlush();
            VIWaitForRetrace();
            break;
        }
        default:
            if (!lbl_804E695E) {
                break;
            }
            // The disc is back: wait for the drive to settle while a message is up
            if (lbl_804E6960 == 4 || lbl_804E6960 == 5 || lbl_804E6960 == 6 || lbl_804E6960 == 11) {
                printf("Verifying Game Disc\n");
                GXDrawDone();
                int size = (((unsigned short)lbl_804E5628 + 0xF) & 0xFFF0) * lbl_804E562C * 2;
                fn_800B4B0C(0x280, size);
                void* xfb0;
                void* xfb1;
                RwGameCubeGetXFBs(&xfb0, &xfb1);
                fn_800B4B18((unsigned char*)xfb1);
                fn_800B4C08(7);
                fn_800B4BD4(0);
                fn_800B4B20(8, 0xE, "Verifying Game Disc...");
                DCFlushRange(xfb1, size);
                VISetNextFrameBuffer(xfb1);
                VIFlush();
                VIWaitForRetrace();
                int drive;
                int last = lbl_804E6960;
                for (;;) {
                    fn_checkResetButton();
                    fn_resetIfAsked(false);
                    drive = DVDGetDriveStatus();
                    if (drive != last) {
                        last = drive;
                        switch (drive) {
                        case -1:
                            printf("fatal error\n");
                            break;
                        case 4:
                            printf("no disk\n");
                            break;
                        case 5:
                            printf("cover open\n");
                            break;
                        case 6:
                            printf("wrong disk\n");
                            break;
                        case 11:
                            printf("retry\n");
                            break;
                        case 0:
                            printf("end\n");
                            break;
                        case 1:
                            printf("busy\n");
                            break;
                        case 2:
                            printf("busy\n");
                            break;
                        case 3:
                            printf("cover closed\n");
                            break;
                        case 7:
                            printf("motor stopped\n");
                            break;
                        case 8:
                            printf("pausing\n");
                            break;
                        case 9:
                            printf("ignored\n");
                            break;
                        case 10:
                            printf("cancelled\n");
                            break;
                        }
                    }
                    switch (drive) {
                    case -1:
                    case 4:
                    case 5:
                    case 6:
                    case 11:
                        lbl_804E6960 = status;
                        return false;
                    }
                    if (DVDCheckDisk() || drive == 0) {
                        VISetBlack(TRUE);
                        VIFlush();
                        VISetBlack(FALSE);
                        break;
                    }
                }
            }
            lbl_804E695E = false;
            if (lbl_804E6758 != 0) {
                lbl_804E6758->fn_vt9C();
            }
            break;
        }
        lbl_804E6960 = status;
    }
    return true;
}

// The GameCube's part of a raster: its GX format, and its flags (bit 0: it has alpha)
struct Struct_800B0F58_Raster {
    /* 0x00 */ int unk0[3];
    /* 0x0C */ int unkC;
    /* 0x10 */ int unk10;
    /* 0x14 */ unsigned int unk14;
};

// The header of a DDS texture file (after its "DDS ")
struct Struct_800B0F58_Header {
    // Its size, and which of the fields are set (0x20000: how many levels there are)
    /* 0x00 */ int unk0;
    /* 0x04 */ unsigned int unk4;
    // The height and the width
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
    /* 0x10 */ int unk10[2];
    // How many levels it has
    /* 0x18 */ unsigned int unk18;
    /* 0x1C */ int unk1C[11];
    // The pixels: the size of this part, its flags (1: with alpha, 4: compressed, 0x20: with a
    // palette, 0x40: colours, 0x20000: greys), the compression's name, how many bits one takes and
    // the masks of its parts (red, green, blue, alpha)
    /* 0x48 */ int unk48;
    /* 0x4C */ unsigned int unk4C;
    /* 0x50 */ unsigned int unk50;
    /* 0x54 */ unsigned int unk54;
    /* 0x58 */ unsigned int unk58[4];
    /* 0x68 */ int unk68[5];
};

// A compressed block of 4x4 pixels: two colours, and a byte of 2-bit pixels for each row
struct Struct_800B0F58_Block {
    /* 0x00 */ unsigned short unk0;
    /* 0x02 */ unsigned short unk2;
    /* 0x04 */ unsigned char unk4[4];
};

// Swaps the bytes of a 16-bit word
static inline unsigned short fn_swapBytes(unsigned short v) {
    return (v >> 8) | (v << 8);
}

// Turns the order of a word's eight 2-bit pixels around
static inline unsigned short fn_swapPixels(unsigned short v) {
    return ((v << 14) & 0xC000) | ((v << 10) & 0x3000) | ((v << 6) & 0x0C00) | ((v << 2) & 0x0300) |
           ((v >> 2) & 0x00C0) | ((v >> 6) & 0x0030) | ((v >> 10) & 0x000C) | ((v >> 14) & 0x0003);
}

// Whether any of the compressed 4x4 blocks has a clear pixel: a block whose first colour isn't the
// bigger one has 3 colours, and pixels of value 3 are clear
static inline int fn_hasAlpha(const Struct_800B0F58_Block* p, int width, int height) {
    int rows = (height >> 2) != 0 ? (height >> 2) : 1;
    int columns = (width >> 2) != 0 ? (width >> 2) : 1;
    int n = columns * rows;
    while (n--) {
        if (p->unk0 <= p->unk2) {
            int w = width > 4 ? 4 : width;
            int h = height > 4 ? 4 : height;
            for (int y = 0; y < h; y++) {
                for (int x = 0; x < w; x++) {
                    if (((p->unk4[y] >> (x * 2)) & 3) == 3) {
                        return 1;
                    }
                }
            }
        }
        p++;
    }
    return 0;
}

// 0x800B0F58
// Reads a DDS texture file from a stream and makes its texture (0 if it can't), counting how many bytes
// it takes. Compressed textures (DXT1) are turned into the GX's order: each four 4x4 blocks are put
// together, and the bytes of the colours and the order of the pixels are swapped
RwTexture* fn_800B0F58(RwStream* stream, int* size) {
    unsigned char magic[4];
    Struct_800B0F58_Header header;
    RwRaster* raster;

    *size = 0;
    if (RwStreamRead(stream, magic, 4) != 4) {
        return 0;
    }
    if (magic[0] != 'D' || magic[1] != 'D' || magic[2] != 'S' || magic[3] != ' ') {
        return 0;
    }
    if (RwStreamReadInt32(stream, &header.unk0, sizeof(header)) == 0) {
        return 0;
    }
    // It has to have a height, a width and a pixel format
    if ((header.unk4 & 0x1007) == 0) {
        return 0;
    }
    int mipmaps = (header.unk4 & 0x20000) ? 0x8000 : 0;
    if (header.unk4C == 4) {
        raster = RwRasterCreate(header.unkC, header.unk8, 4, mipmaps | 0x84);
        if (raster == 0) {
            return 0;
        }
        Struct_800B0F58_Raster* gx = (Struct_800B0F58_Raster*)((char*)raster + lbl_804E70A0);
        if (header.unk50 == 0xC || header.unk50 == '1TXD') {
            gx->unkC = GX_TF_CMPR;
        } else {
            RwRasterDestroy(raster);
            return 0;
        }
        if ((header.unk4 & 0x20000) && header.unk18 != 0) {
            if (!_rwDlTextureRasterCreate(raster, header.unk18)) {
                RwRasterDestroy(raster);
                return 0;
            }
        } else {
            if (!_rwDlTextureRasterCreate(raster, 1)) {
                RwRasterDestroy(raster);
                return 0;
            }
        }
        raster->cFlags &= ~0x80;
        for (int level = 0; level < RwRasterGetNumLevels(raster); level++) {
            int x;
            int y;
            int width = raster->width >> level;
            int height = raster->height >> level;
            width = width < 4 ? 4 : width;
            height = height < 4 ? 4 : height;
            int bytes = (width * height) >> 1;
            *size += bytes;
            unsigned char* data = (unsigned char*)RwEngineInstance->unk134(bytes, 0x10018);
            if (bytes != RwStreamRead(stream, data, bytes)) {
                RwRasterUnlock(raster);
                RwRasterDestroy(raster);
                return 0;
            }

            // Put each four blocks together (two from one row and two from the next)
            unsigned short* pixels = (unsigned short*)RwRasterLock(raster, level, 9);
            int columns = raster->width >> 3;
            int rows = raster->height >> 3;
            columns = columns > 0 ? columns : 1;
            rows = rows > 0 ? rows : 1;
            for (y = 0; y < rows; y++) {
                int tile = y * columns;
                unsigned char* src;
                if (raster->width > 4) {
                    src = data + tile * 32;
                } else {
                    src = data + tile * 16;
                }
                unsigned char* dst = (unsigned char*)pixels + tile * 32;
                for (x = 0; x < columns; x++) {
                    if (raster->width > 4) {
                        memcpy(dst, src, 16);
                        dst += 16;
                    } else {
                        memcpy(dst, src, 8);
                        dst += 16;
                    }
                    if (raster->height > 4) {
                        if (raster->width > 4) {
                            memcpy(dst, src + columns * 16, 16);
                            dst += 16;
                        } else {
                            memcpy(dst, src + 8, 8);
                            dst += 16;
                        }
                    } else {
                        dst += 16;
                    }
                    src += 16;
                }
            }
            RwEngineInstance->unk138(data);

            // Swap the bytes of each block's two colours
            int w = width < 8 ? 8 : width;
            int h = height < 8 ? 8 : height;
            unsigned int left = (w * h) >> 1;
            unsigned short* colour = pixels;
            int blocks = left >> 3;
            while (blocks--) {
                *colour = fn_swapBytes(*colour);
                colour += 4;
            }
            colour = pixels + 1;
            blocks = left >> 3;
            while (blocks--) {
                *colour = fn_swapBytes(*colour);
                colour += 4;
            }
            if ((gx->unk14 & 1) == 0) {
                gx->unk14 |= fn_hasAlpha((Struct_800B0F58_Block*)pixels, raster->width, raster->height);
            }
            // And the order of its pixels
            while (left != 0) {
                pixels[2] = fn_swapPixels(pixels[2]);
                pixels[3] = fn_swapPixels(pixels[3]);
                pixels[2] = fn_swapBytes(pixels[2]);
                pixels[3] = fn_swapBytes(pixels[3]);
                left -= 8;
                pixels += 4;
            }
            RwRasterUnlock(raster);
        }
    } else {
        int format = mipmaps | 0x84;
        unsigned int grey = 0;
        if (header.unk4C & 0x20) {
            if (header.unk4C & 1) {
                format |= 0x2300;
            } else {
                format |= 0x2200;
            }
        } else if (header.unk4C & 0x40) {
            if (header.unk4C & 1) {
                if (header.unk58[0] == 0xFF0000) {
                    format |= 0x500;
                } else if (header.unk58[0] == 0x7C00) {
                    format |= 0x100;
                } else if (header.unk58[0] == 0xF00) {
                    format |= 0x300;
                } else {
                    return 0;
                }
            } else {
                if (header.unk58[0] == 0xF800) {
                    format |= 0x200;
                } else {
                    return 0;
                }
            }
        } else if (header.unk4C & 0x20000) {
            if (header.unk4C & 1) {
                if (header.unk58[0] == 0xFF) {
                    grey = GX_TF_IA8;
                } else if (header.unk58[0] == 0xF) {
                    grey = GX_TF_IA4;
                }
            } else {
                if (header.unk58[0] == 0xFF) {
                    grey = GX_TF_I8;
                }
            }
            if (grey == 0) {
                return 0;
            }
        } else {
            return 0;
        }
        raster = RwRasterCreate(header.unkC, header.unk8, header.unk54, format);
        if (raster == 0) {
            return 0;
        }
        if ((header.unk4 & 0x20000) && header.unk18 != 0) {
            if (!_rwDlTextureRasterCreate(raster, header.unk18)) {
                RwRasterDestroy(raster);
                return 0;
            }
        } else {
            if (!_rwDlTextureRasterCreate(raster, 1)) {
                RwRasterDestroy(raster);
                return 0;
            }
        }
        if (header.unk4C & 0x20000) {
            Struct_800B0F58_Raster* gx = (Struct_800B0F58_Raster*)((char*)raster + lbl_804E70A0);
            gx->unkC = grey;
            if (header.unk4C & 1) {
                gx->unk14 |= 1;
            } else {
                gx->unk14 &= ~1;
            }
        }
        raster->cFlags &= ~0x80;
        for (unsigned int level = 0; level < header.unk18; level++) {
            // The levels are padded to whole tiles (8x4 pixels)
            unsigned char* pixels = RwRasterLock(raster, level, 5);
            unsigned int bytes = (header.unk54 >> 3) *
                                 ((((header.unkC >> level) + 7) & ~7) * (((header.unk8 >> level) + 3) & ~3));
            *size += bytes;
            if (pixels == 0 || bytes != RwStreamRead(stream, pixels, bytes)) {
                RwRasterUnlock(raster);
                RwRasterDestroy(raster);
                return 0;
            }
            RwRasterUnlock(raster);
        }
        if (header.unk4C & 0x20) {
            unsigned char* palette = RwRasterLockPalette(raster, 5);
            *size += 0x200;
            if (palette == 0 || RwStreamRead(stream, palette, 0x200) != 0x200) {
                RwRasterUnlockPalette(raster);
                RwRasterDestroy(raster);
                return 0;
            }
            RwRasterUnlockPalette(raster);
        }
    }

    // The raster and the texture take space too
    *size += 0x58;
    *size += 0x34;
    *size += 0x34;
    RwTexture* texture = RwTextureCreate(raster);
    if (texture == 0) {
        RwRasterDestroy(raster);
        return 0;
    }
    // The filter: linear, or between the levels too
    if (RwRasterGetNumLevels(raster) > 1) {
        if (header.unk4C & 0x20) {
            texture->filterAddressing = (texture->filterAddressing & ~0xFF) | 4;
        } else {
            texture->filterAddressing = (texture->filterAddressing & ~0xFF) | 6;
        }
    } else {
        texture->filterAddressing = (texture->filterAddressing & ~0xFF) | 2;
    }
    return texture;
}
