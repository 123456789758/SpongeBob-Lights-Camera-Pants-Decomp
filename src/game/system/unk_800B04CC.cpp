// The file name is made up (the original's isn't known).
// The console side of the game: the reset button (a thread watching it, and the check the disc reads run
// through: when the disc cover opens, the wrong or no disc is in, or the drive has an error, it stops the
// game and writes a message on the frame buffer until the disc is right again), the reader for the
// texture files, and the movies (the screen that reads a movie through the player, converts each frame's
// planes into tiles, and draws them with a TEV that turns them from YUV into colours, and the system that
// steps it on). The names are made up.
// NON-MATCHING: 11 functions
#include "game/system/unk_800B04CC.h"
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
#include <math.h>
#include <stdio.h>
#include <string.h>

// RenderWare (only the parts used)
struct RwRaster;
extern "C" {
RwCamera* RwCameraBeginUpdate(RwCamera* camera);
RwCamera* RwCameraEndUpdate(RwCamera* camera);
bool RwGameCubeGetXFBs(void** xfb0, void** xfb1);
bool RwGameCubeSetMinRetraceCount(int count);
// Reads bytes and 32-bit words from a stream
unsigned int fn_80307F24(RwStream* stream, void* data, unsigned int size);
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
// Registers the texture animations' scheme
void RtAnimRegisterInterpolationScheme(Struct_803960A8* info);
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
extern RwCamera* lbl_804E6754;
char* fn_80067D58(int* size, bool wait);
void fn_80067E7C();

// Whether the reset thread is done (it starts out set)
unsigned char lbl_804E56E0 = 1;

// The movie screen's movie
Struct_800B3894* lbl_804E6968;

// Whether the system is set up
int lbl_804E6950;
// Whether the reset button has been let go, and whether the game's been reset
bool lbl_804E6954;
bool lbl_804E6955;
// How many fatal errors have been shown
int lbl_804E6958;

// The thread that watches the reset button, its stack, and the scratch area a frame is tiled through
OSThread lbl_804C0FB0;
unsigned char lbl_804C12C8[0x1000];
static unsigned char lbl_804C22C8[0xA00];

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
    // NON-MATCHING: first draft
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
    // NON-MATCHING: first draft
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
        case 11:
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
                int last = lbl_804E6960;
                for (;;) {
                    fn_checkResetButton();
                    fn_resetIfAsked(false);
                    int drive = DVDGetDriveStatus();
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

// RenderWare's raster and texture (only the parts used), and the GameCube's part of a raster: its
// GX format, and its flags (bit 0: it has alpha)
struct RwRaster {
    /* 0x00 */ int unk0[3];
    /* 0x0C */ int unkC;
    /* 0x10 */ int unk10;
    /* 0x14 */ int unk14[3];
    /* 0x20 */ unsigned char unk20;
    /* 0x21 */ unsigned char unk21;
};
struct RwTexture {
    /* 0x00 */ int unk0[20];
    /* 0x50 */ unsigned int unk50;
};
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
    // NON-MATCHING: first draft
    return (v >> 8) | (v << 8);
}

// Swaps the bytes of n words, one in every 8 bytes
static inline void fn_swapWords(unsigned short* p, int n) {
    // NON-MATCHING: first draft
    while (n--) {
        *p = fn_swapBytes(*p);
        p += 4;
    }
}

// Turns the order of a word's eight 2-bit pixels around
static inline unsigned short fn_swapPixels(unsigned short v) {
    // NON-MATCHING: first draft
    return ((v << 14) & 0xC000) | ((v << 10) & 0x3000) | ((v << 6) & 0x0C00) | ((v << 2) & 0x0300) |
           ((v >> 2) & 0x00C0) | ((v >> 6) & 0x0030) | ((v >> 10) & 0x000C) | ((v >> 14) & 0x0003);
}

// Whether any of the compressed 4x4 blocks has a clear pixel: a block whose first colour isn't the
// bigger one has 3 colours, and pixels of value 3 are clear
static inline int fn_hasAlpha(const Struct_800B0F58_Block* p, int width, int height) {
    // NON-MATCHING: first draft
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
    // NON-MATCHING: first draft
    unsigned char magic[4];
    Struct_800B0F58_Header header;
    RwRaster* raster;

    *size = 0;
    if (fn_80307F24(stream, magic, 4) != 4) {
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
        raster->unk21 &= ~0x80;
        for (int level = 0; level < RwRasterGetNumLevels(raster); level++) {
            int width = raster->unkC >> level;
            int height = raster->unk10 >> level;
            width = width < 4 ? 4 : width;
            height = height < 4 ? 4 : height;
            int bytes = (width * height) >> 1;
            *size += bytes;
            unsigned char* data = (unsigned char*)RwEngineInstance->unk134(bytes, 0x10018);
            if (bytes != fn_80307F24(stream, data, bytes)) {
                RwRasterUnlock(raster);
                RwRasterDestroy(raster);
                return 0;
            }

            // Put each four blocks together (two from one row and two from the next)
            unsigned short* pixels = (unsigned short*)RwRasterLock(raster, level, 9);
            int columns = raster->unkC >> 3;
            int rows = raster->unk10 >> 3;
            columns = columns > 0 ? columns : 1;
            rows = rows > 0 ? rows : 1;
            for (int y = 0; y < rows; y++) {
                int tile = y * columns;
                unsigned char* src;
                if (raster->unkC > 4) {
                    src = data + tile * 32;
                } else {
                    src = data + tile * 16;
                }
                unsigned char* dst = (unsigned char*)pixels + tile * 32;
                for (int x = 0; x < columns; x++) {
                    if (raster->unkC > 4) {
                        memcpy(dst, src, 16);
                        dst += 16;
                    } else {
                        memcpy(dst, src, 8);
                        dst += 16;
                    }
                    if (raster->unk10 > 4) {
                        if (raster->unkC > 4) {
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
            unsigned int left = ((height < 8 ? 8 : height) * (width < 8 ? 8 : width)) >> 1;
            fn_swapWords(pixels, left >> 3);
            fn_swapWords(pixels + 1, left >> 3);
            if ((gx->unk14 & 1) == 0) {
                gx->unk14 |= fn_hasAlpha((Struct_800B0F58_Block*)pixels, raster->unkC, raster->unk10);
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
        raster->unk21 &= ~0x80;
        for (unsigned int level = 0; level < header.unk18; level++) {
            // The levels are padded to whole tiles (8x4 pixels)
            unsigned char* pixels = RwRasterLock(raster, level, 5);
            unsigned int bytes = (header.unk54 >> 3) *
                                 ((((header.unkC >> level) + 7) & ~7) * (((header.unk8 >> level) + 3) & ~3));
            *size += bytes;
            if (pixels == 0 || bytes != fn_80307F24(stream, pixels, bytes)) {
                RwRasterUnlock(raster);
                RwRasterDestroy(raster);
                return 0;
            }
            RwRasterUnlock(raster);
        }
        if (header.unk4C & 0x20) {
            unsigned char* palette = RwRasterLockPalette(raster, 5);
            *size += 0x200;
            if (palette == 0 || fn_80307F24(stream, palette, 0x200) != 0x200) {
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
            texture->unk50 = (texture->unk50 & ~0xFF) | 4;
        } else {
            texture->unk50 = (texture->unk50 & ~0xFF) | 6;
        }
    } else {
        texture->unk50 = (texture->unk50 & ~0xFF) | 2;
    }
    return texture;
}

// 0x800B18E0
// Starts the movie system (the base gives it an empty name)
Struct_800B18E0::Struct_800B18E0() {
}

// 0x800B1928
// Closes the movie screen
Struct_800B18E0::~Struct_800B18E0() {
    if (lbl_804E6760 != 0) {
        lbl_804E6760->fn_vt10();
    }
}

// 0x800B19BC
// Steps the movie screen on (and closes it if it's gone wrong)
bool Struct_800B18E0::fn_vt10(float dt) {
    if (lbl_804E6760 != 0) {
        int before = lbl_804E6760->fn_vt28();
        lbl_804E6760->fn_vt20();
        int after = lbl_804E6760->fn_vt28();
        if (before != after && after == -1) {
            lbl_804E6760->fn_vt10();
        }
    }
    return true;
}

// 0x800B1A50
// Draws the movie screen
bool Struct_800B18E0::fn_vt14(float dt) {
    lbl_804E6760->fn_vt24();
    return true;
}

// 0x800B1A84
// Opens a movie and plays it (once, or looping if loop is set)
bool Struct_800B18E0::fn_800B1A84(const char* name, bool loop, int x) {
    // NON-MATCHING: first draft
    if (lbl_804E6760->fn_vt0C(name)) {
        if (loop) {
            lbl_804E6760->fn_vt18(name);
        } else {
            lbl_804E6760->fn_vt14(name);
        }
        return true;
    }
    return false;
}

// 0x800B1B1C
// Stops the movie
bool Struct_800B18E0::fn_800B1B1C(bool x) {
    lbl_804E6760->fn_vt1C();
    return true;
}

// 0x800B1B50
// Starts
bool Struct_800B18E0::fn_vt0C() {
    return true;
}

// 0x800B1B58
bool Struct_800B18E0::fn_vt18() {
    return true;
}

// 0x800B1B60
// Closes the movie
Struct_800B1BE8::~Struct_800B1BE8() {
    fn_vt10();
}

// 0x800B1BE8
// Opens a movie by its name: its file is read into the engine's buffer and the player is made on it
bool Struct_800B1BE8::fn_vt0C(const char* name) {
    if (unk4 != 0) {
        return false;
    }
    unk18 = name;
    Struct_80099910 file;
    if (!file.fn_800999C8(name, 1)) {
        return false;
    }
    file.fn_80099B60();
    int size;
    char* buffer = fn_80067D58(&size, true);
    if (buffer == 0) {
        return false;
    }
    lbl_804E6968 = fn_800B43E0(name, buffer, size, -1, 0);
    if (lbl_804E6968 == 0) {
        fn_80067E7C();
        return false;
    }
    unk1E = false;
    unk1C = false;
    unk4 = 1;
    RwGameCubeSetMinRetraceCount(2);
    return true;
}

// 0x800B1D00
// Closes it: stops the sound, ends the player (finishing the frames it's decoding) and lets the
// movie's buffer go
bool Struct_800B1BE8::fn_vt10() {
    // NON-MATCHING: first draft
    if (unk4 == 0) {
        return true;
    }
    fn_800B2EC8();
    if (lbl_804E6968 != 0) {
        lbl_804E6968->fn_800B4AF8();
        while (lbl_804E6968->fn_800B4920() != 0) {
            lbl_804E6968->fn_800B4184();
            while (lbl_804E6968->fn_800B4940() != 0) {
            }
        }
        int error;
        fn_800B4878(lbl_804E6968, &error);
        lbl_804E6968 = 0;
        fn_80067E7C();
    }
    fn_vt1C();
    unk4 = 0;
    RwGameCubeSetMinRetraceCount(1);
    return true;
}

// 0x800B1DC0
// Tells the sound's callback what happened to it: it ended (0), or it started (3: the sound is paused
// until the first frame is drawn)
void Struct_800B1BE8::fn_800B1DC0(Struct_80071684_Playing* sound, void* data, int what) {
    Struct_800B1BE8* screen = (Struct_800B1BE8*)data;
    if (sound == screen->unk14) {
        if (what == 0) {
            screen->unk14 = 0;
        } else if (what == 3 && !screen->unk1C) {
            screen->unk1D = true;
            lbl_804E6758->fn_vt20(sound);
        }
    }
}

// 0x800B1E30
// Plays it once
bool Struct_800B1BE8::fn_vt14(const char* name) {
    // NON-MATCHING: first draft
    if (unk4 == 0) {
        return false;
    }
    if (unk4 == 2) {
        return true;
    }
    if (lbl_804E6758 != 0) {
        lbl_804E6758->fn_vtA0(false);
        fn_800B2F3C();
    }
    if (lbl_804E6968->fn_800B4A40()) {
        fn_800B4918(lbl_804E6968);
    } else {
        lbl_804E6968->fn_800B4A50();
    }
    unk4 = 2;
    unk1E = false;
    return true;
}

// 0x800B1EDC
// Plays it looping
bool Struct_800B1BE8::fn_vt18(const char* name) {
    // NON-MATCHING: first draft
    if (unk4 == 0) {
        return false;
    }
    if (unk4 == 3) {
        return true;
    }
    if (lbl_804E6758 != 0) {
        lbl_804E6758->fn_vtA0(false);
        fn_800B2F3C();
    }
    if (lbl_804E6968->fn_800B4A40()) {
        fn_800B4918(lbl_804E6968);
    } else {
        lbl_804E6968->fn_800B4A50();
    }
    unk4 = 3;
    unk1E = false;
    return true;
}

// 0x800B1F88
// Stops it
bool Struct_800B1BE8::fn_vt1C() {
    if (unk4 == 0) {
        return false;
    }
    unk4 = 1;
    unk1E = false;
    fn_800B2EC8();
    if (lbl_804E6758 != 0) {
        lbl_804E6758->fn_vt9C();
    }
    if (lbl_804E6968 != 0) {
        lbl_804E6968->fn_800B4AC8();
    }
    return true;
}

// 0x800B1FFC
// Steps it on: when the movie's played to its end (or it's told to stop) it's ended, and started again
// if it's looping
bool Struct_800B1BE8::fn_vt20() {
    // NON-MATCHING: first draft
    if (unk4 == 2 || unk4 == 3) {
        lbl_804E6968->fn_800B4184();
        if (!lbl_804E6968->fn_800B4920() || unk1E) {
            lbl_804E6968->fn_800B4AF8();
            while (lbl_804E6968->fn_800B4920() != 0) {
                lbl_804E6968->fn_800B4184();
                while (lbl_804E6968->fn_800B4940() != 0) {
                }
            }
            int error;
            fn_800B4878(lbl_804E6968, &error);
            lbl_804E6968 = 0;
            fn_80067E7C();
            int size;
            char* buffer;
            if ((unk1E || unk4 == 3) && (buffer = fn_80067D58(&size, true)) != 0) {
                lbl_804E6968 = fn_800B43E0(unk18.unk0, buffer, size, -1, 0);
                if (lbl_804E6968 != 0) {
                    unk1C = false;
                    fn_800B2F3C();
                    fn_800B4918(lbl_804E6968);
                    lbl_804E6968->fn_800B4184();
                    lbl_804E6968->fn_800B4184();
                } else {
                    fn_80067E7C();
                }
            }
            if (lbl_804E6968 == 0) {
                unk4 = -1;
            }
            unk1E = false;
        }
    }
    return true;
}

// 0x800B214C
// Draws the frame the player has ready (false if it hasn't one): its planes are tiled, and a quad is
// drawn with them on the camera
bool Struct_800B1BE8::fn_vt24() {
    // NON-MATCHING: first draft
    if (unk4 == 2 || unk4 == 3 || unk4 == 1) {
        Struct_800B3784_Node* frame = lbl_804E6968->fn_800B4940();
        RwCamera* camera = lbl_804E6754;
        if (frame != 0 && camera != 0) {
            unk1C = true;
            if (unk1D) {
                if (unk14 != 0) {
                    lbl_804E6758->fn_vt24(unk14);
                }
                unk1D = false;
            }
            if (RwCameraBeginUpdate(camera) != 0) {
                GXSetCullMode(GX_CULL_NONE);
                unsigned int screenW = lbl_804E5628;
                unsigned int screenH = lbl_804E562C;
                unsigned int w = lbl_804E6968->fn_800B4928();
                unsigned int h = lbl_804E6968->fn_800B4930();
                unsigned int ySize = w * h;
                unsigned int left = (screenW - w) >> 1;
                unsigned int top = (screenH - h) >> 1;
                unsigned int uvSize = ySize >> 2;
                unk8 = frame->fn_800B4938();
                unkC = unk8 + ySize;
                unk10 = unkC + uvSize;
                if (unk8 != 0) {
                    fn_800B22F8(w, h);
                    DCFlushRangeNoSync(unk8, uvSize + (ySize + uvSize));
                    fn_800B270C(screenW, screenH);
                    fn_800B2BBC(unk8, unkC, unk10, left, top, w, h, (unsigned short)screenW,
                                (unsigned short)screenH);
                    fn_800B2D78();
                }
                RwCameraEndUpdate(camera);
            }
        } else {
            return false;
        }
    }
    return true;
}

// 0x800B22F8
// Makes the planes into tiles of 8 by 4 pixels: the luma is stretched from its video range, and the
// two chroma planes (half the size) are only moved
void Struct_800B1BE8::fn_800B22F8(unsigned int w, unsigned int h) {
    // NON-MATCHING: first draft
    int across = (int)ceilf(w * 0.125f);
    int down = (int)ceilf(h * 0.25f);
    int total = across * down * 32;
    int rowBytes = across * 32;
    int out = 0;
    for (int off = 0; off < total; off += rowBytes) {
        memcpy(lbl_804C22C8, unk8 + off, rowBytes);
        for (unsigned int x = 0; x < w; x += 8) {
            int line = 0;
            for (int row = 0; row < 32; row += 8) {
                unsigned char* from = lbl_804C22C8 + line + x;
                int to = out + row;
                for (int i = 0; i < 8; i++, from++) {
                    unsigned int y = *from;
                    if (y > 0x11) {
                        unk8[to + i] = (unsigned char)((y - 0x11) * 0x112 >> 8);
                    } else {
                        unk8[to + i] = 0;
                    }
                }
                line += w;
            }
            out += 32;
        }
    }
    unsigned int halfW = w >> 1;
    unsigned int halfH = h >> 1;
    across = (int)ceilf(halfW * 0.125f);
    down = (int)ceilf(halfH * 0.25f);
    rowBytes = across * 32;
    total = across * down * 32;
    out = 0;
    unsigned char* second = lbl_804C22C8 + rowBytes;
    for (int off = 0; off < total; off += rowBytes) {
        memcpy(lbl_804C22C8, unkC + off, rowBytes);
        memcpy(second, unk10 + off, rowBytes);
        for (unsigned int x = 0; x < halfW; x += 8) {
            int line = 0;
            for (int row = 0; row < 32; row += 8) {
                for (int i = 0; i < 8; i++) {
                    int s = line + x + i;
                    int d = out + row + i;
                    unkC[d] = lbl_804C22C8[s];
                    unk10[d] = second[s];
                }
                line += halfW;
            }
            out += 32;
        }
    }
}

// 0x800B270C
// Sets the GX up to draw the planes: an orthographic view of the screen, and four TEV stages that
// combine the three planes (Y, U and V) into colours
void Struct_800B1BE8::fn_800B270C(unsigned int screenW, unsigned int screenH) {
    Mtx44 proj;
    Mtx identity;
    static const GXColorS10 yuv = {-90, 0, -114, 135};
    static const GXColor kColor0 = {0x00, 0x00, 0xE2, 0x58};
    static const GXColor kColor1 = {0xB3, 0x00, 0x00, 0xB6};
    static const GXColor kColor2 = {0xFF, 0x00, 0xFF, 0x80};
    GXSetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
    C_MTXOrtho(proj, 0.0f, (f32)screenH, 0.0f, (f32)screenW, 0.0f, -1.0f);
    GXSetProjection(proj, GX_ORTHOGRAPHIC);
    GXSetViewport(0.0f, 0.0f, (f32)screenW, (f32)screenH, 0.0f, 1.0f);
    GXSetScissor(0, 0, screenW, screenH);
    PSMTXIdentity(identity);
    GXLoadPosMtxImm(identity, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXSetZMode(GX_TRUE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetDispCopyGamma(GX_GM_1_0);
    GXSetNumChans(0);
    GXSetNumTexGens(2);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXInvalidateTexAll();
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT7, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
    GXSetVtxAttrFmt(GX_VTXFMT7, GX_VA_TEX0, GX_TEX_ST, GX_U16, 0);
    GXSetNumTevStages(4);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_C0);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_A0);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_K0);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_K0_A);
    GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP2, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_2, GX_FALSE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_APREV);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevKColorSel(GX_TEVSTAGE1, GX_TEV_KCSEL_K1);
    GXSetTevKAlphaSel(GX_TEVSTAGE1, GX_TEV_KASEL_K1_A);
    GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE2, GX_CC_ZERO, GX_CC_TEXC, GX_CC_ONE, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE2, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
    GXSetTevAlphaOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevSwapMode(GX_TEVSTAGE2, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevOrder(GX_TEVSTAGE3, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE3, GX_CC_APREV, GX_CC_CPREV, GX_CC_KONST, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevSwapMode(GX_TEVSTAGE3, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevKColorSel(GX_TEVSTAGE3, GX_TEV_KCSEL_K2);
    GXSetTevColorS10(GX_TEVREG0, yuv);
    GXSetTevKColor(GX_KCOLOR0, kColor0);
    GXSetTevKColor(GX_KCOLOR1, kColor1);
    GXSetTevKColor(GX_KCOLOR2, kColor2);
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
}

// 0x800B2BBC
// Draws the three planes (Y at full size, U and V half) as one quad over the screen
void Struct_800B1BE8::fn_800B2BBC(unsigned char* y, unsigned char* u, unsigned char* v, short x, short top, short w,
                                  short h, short screenW, short screenH) {
    // NON-MATCHING: first draft
    GXTexObj yTex;
    GXTexObj uTex;
    GXTexObj vTex;
    GXInitTexObj(&yTex, y, w, h, GX_TF_I8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&yTex, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTexObj(&yTex, GX_TEXMAP0);
    int halfW = w >> 1;
    int halfH = h >> 1;
    GXInitTexObj(&uTex, u, halfW, halfH, GX_TF_I8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&uTex, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTexObj(&uTex, GX_TEXMAP1);
    GXInitTexObj(&vTex, v, halfW, halfH, GX_TF_I8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&vTex, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTexObj(&vTex, GX_TEXMAP2);
    GXBegin(GX_QUADS, GX_VTXFMT7, 4);
    GXPosition3s16(0, 0, 0);
    GXTexCoord2u16(0, 0);
    GXPosition3s16(screenW, 0, 0);
    GXTexCoord2u16(1, 0);
    GXPosition3s16(screenW, screenH, 0);
    GXTexCoord2u16(1, 1);
    GXPosition3s16(0, screenH, 0);
    GXTexCoord2u16(0, 1);
}

// 0x800B2D78
// Puts the GX back the way the engine draws: one stage, the swap tables and the render states
void Struct_800B1BE8::fn_800B2D78() {
    GXSetZMode(GX_TRUE, GX_ALWAYS, GX_FALSE);
    GXSetNumTexGens(1);
    GXSetNumChans(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevSwapMode(GX_TEVSTAGE2, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevSwapMode(GX_TEVSTAGE3, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ZERO, GX_LO_SET);
    RwEngineInstance->unk20(0xA, 2, RwEngineInstance);
    RwEngineInstance->unk20(0xB, 1, RwEngineInstance);
}

// 0x800B2EC8
// Stops the sound
void Struct_800B1BE8::fn_800B2EC8() {
    if (unk14 != 0) {
        lbl_804E6758->fn_vt28(unk14);
        lbl_804E6758->fn_vt1C(unk14, 0.0f);
        unk14 = 0;
    }
    unk1D = false;
}

// 0x800B2F3C
// Stops the sound and starts the movie's own (fmv_ and the movie's name, as a wave) again from the start
void Struct_800B1BE8::fn_800B2F3C() {
    // NON-MATCHING: first draft
    fn_800B2EC8();
    Struct_8009A2A8 path = "fmv_" + unk18;
    path.fn_8009B90C("wav");
    unk14 = lbl_804E6758->fn_vt18(path.unk0, fn_800B1DC0, this, 0.0f);
}

// 0x800B3028
// Stops the sound for good (it's not started again) if the movie's playing
void Struct_800B1BE8::fn_800B3028() {
    if (!unk1E && (unk4 == 2 || unk4 == 3)) {
        unk1E = true;
        fn_800B2EC8();
    }
}

// 0x800B30C4
// Makes the (empty) system object
Struct_800B30C4* fn_800B30C4() {
    return new Struct_800B1BE8;
}
