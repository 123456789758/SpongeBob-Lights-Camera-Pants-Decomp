// The file name is made up (the original's isn't known).
// The console side: the reset button and its thread, the disc check that shows an error screen until
// the disc is right again, and the DDS texture reader. The names are made up.
#include "game/system/ResetAndDisc.h"
#include "game/movies/FMVModule.h"
#include "game/movies/HVQM4PlayerEx.h"
#include "game/rendering/GamePlugins.h"
#include "game/rendering/RenderPass.h"
#include "engine/util/SharedString.h"
#include "engine/files/DiscFile.h"
#include "engine/input/Input.h"
#include "engine/rendering/RenderWareStartup.h"
#include "engine/sound/SoundSystem.h"
#include "engine/input/Gamepad.h"
#include "engine/cutscenes/CutScenePlayer.h"
#include "engine/input/PadInput.h"
#include "dolphin/gx.h"
#include "dolphin/mtx.h"
#include "dolphin/dvd.h"
#include "dolphin/os.h"
#include "dolphin/vi.h"
#include "engine/rendering/RwRaster.h"
#include "engine/rendering/RwTexture.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// RenderWare (only what's used here)
struct RwRaster;
extern "C" {
bool RwGameCubeGetXFBs(void** a_xfb0, void** a_xfb1);
unsigned int RwStreamRead(RwStream* a_stream, void* a_data, unsigned int a_size);
RwStream* RwStreamReadInt32(RwStream* a_stream, int* a_data, unsigned int a_size);
// _rwDlTextureRasterCreate makes room for the raster's levels
RwRaster* RwRasterCreate(int a_width, int a_height, int a_depth, int a_flags);
bool RwRasterDestroy(RwRaster* a_raster);
int RwRasterGetNumLevels(RwRaster* a_raster);
unsigned char* RwRasterLock(RwRaster* a_raster, unsigned char a_level, int a_mode);
RwRaster* RwRasterUnlock(RwRaster* a_raster);
unsigned char* RwRasterLockPalette(RwRaster* a_raster, int a_mode);
RwRaster* RwRasterUnlockPalette(RwRaster* a_raster);
int _rwDlTextureRasterCreate(RwRaster* a_raster, unsigned char a_levels);
RwTexture* RwTextureCreate(RwRaster* a_raster);
// The offset of the raster's GameCube part
extern int lbl_804E70A0;
}
extern GameObject* g_cutSceneObject;
extern Input* g_input;

// Set to stop the reset thread; set at start
unsigned char g_isResetThreadDone = 1;

int g_isConsoleInitialised;
bool g_isResetRequested;
bool g_isResetting;
// No reset while above 0: memory card work going on (the engine) and fatal disc errors
int g_memoryCardBusyCount;

OSThread g_resetThread;
unsigned char g_resetThreadStack[0x1000];

// A reset is asked for when the reset button is let go; returns whether one is
inline bool CheckResetButton() {
    static bool s_wasResetDown = false;
    BOOL enabled = OSDisableInterrupts();
    if (OSGetResetButtonState()) {
        s_wasResetDown = true;
    } else if (s_wasResetDown) {
        s_wasResetDown = false;
        g_isResetRequested = true;
    }
    OSRestoreInterrupts(enabled);
    return g_isResetRequested;
}

// Resets the console if asked (holding A goes to the menu)
static inline void ResetIfRequested(bool a_checkDisc) {
    if (g_isResetRequested && g_memoryCardBusyCount == 0) {
        g_isResetting = true;
        StopPadMotors();
        if (g_soundSystem != 0) {
            g_soundSystem->StopAll(false);
        }
        VISetBlack(TRUE);
        VIFlush();
        VIWaitForRetrace();
        if (g_input != 0) {
            Gamepad* pad = g_input->GetPad(0, INPUT_ALL);
            if (pad != 0 && (pad->m_buttons & (1 << GAMEPAD_A))) {
                OSResetSystem(1, 0, TRUE);
            }
        }
        if (a_checkDisc) {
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

static bool CheckDisc(int a_status);

// 0x800B04CC
// Registers the texture animation scheme
void RegisterTextureAnimScheme() {
    RtAnimRegisterInterpolationScheme(&g_steppedUVAnimScheme);
}

// Stripped from the game (nothing calls it; its strings are still there): prints an exception's
// registers and stack
void PrintException(unsigned short a_error, OSContext* a_context, unsigned int a_dsisr, unsigned int a_dar) {
    switch (a_error) {
    case 15:  // protection
        printf("\n!!! Memory access violation !!!\n");
        break;
    case OS_ERROR_DSI:
        printf("\n!!! DSI exception !!!\n");
        break;
    default:
        printf("\n!!! Unknown exception %d !!!\n", a_error);
        break;
    }
    printf("\n--------- Context 0x%08x ---------\n", reinterpret_cast<uintptr_t>(a_context));
    for (unsigned int i = 0; i < 16; i++) {
        printf("r%-2d   = 0x%08x   r%-2d = 0x%08x\n", i, a_context->gpr[i], i + 16, a_context->gpr[i + 16]);
    }
    printf("LR    = 0x%08x    CR = 0x%08x\n", a_context->lr, a_context->cr);
    printf("SRR0  = 0x%08x  SRR1 = 0x%08x\n", a_context->srr0, a_context->srr1);
    printf("DSISR = 0x%08x   DAR = 0x%08x\n", a_dsisr, a_dar);
    printf("\nStack Crawl:\n");
    printf("Address:      Back Chain    LR Save\n");
    unsigned int* frame = (unsigned int*)a_context->gpr[1];
    for (unsigned int i = 0; i < 16 && frame != 0 && frame != (unsigned int*)0xFFFFFFFF; i++) {
        printf("0x%08x:   0x%08x    0x%08x\n", reinterpret_cast<uintptr_t>(frame), frame[0], frame[1]);
        frame = (unsigned int*)frame[0];
    }
    printf("\n");
}

// 0x800B04F4
static void* ResetThreadFunc(void* a_data) {
    g_isResetThreadDone = 0;
    while (g_isResetThreadDone == 0 && !CheckResetButton()) {
        VIWaitForRetrace();
    }
    g_isResetThreadDone = 1;
    return 0;
}

// 0x800B05AC
void InitConsole() {
    SetDriveStatusCheck(CheckDisc);
    g_isConsoleInitialised = 1;
    GXSetMisc(GX_MT_XF_FLUSH, 8);
    VIInit();
    if (OSCreateThread(&g_resetThread, ResetThreadFunc, 0, g_resetThreadStack + sizeof(g_resetThreadStack),
                       sizeof(g_resetThreadStack), 16, 0)) {
        OSResumeThread(&g_resetThread);
    }
}

// 0x800B0630
// Stops the reset thread, blanks the screen and resets the console
void ShutdownConsole() {
    if (g_isResetThreadDone == 0) {
        g_isResetThreadDone = 1;
        void* result;
        OSJoinThread(&g_resetThread, &result);
    }
    VISetBlack(TRUE);
    VIFlush();
    VIWaitForRetrace();
    OSResetSystem(2, 0, FALSE);
}

// 0x800B0690
bool IsResetting() {
    return g_isResetting;
}

// 0x800B0698
// Yields until the disc is fine
void WaitForDisc(float a_dt) {
    while (!IsDriveReady()) {
        OSYieldThread();
    }
}

// 0x800B06C8
// The disc reads' check, given the drive status: resets if asked, and on an error stops the game
// and shows a message until the disc is right again. False if the drive is still bad
static bool CheckDisc(int a_status) {
    static bool s_isErrorScreenUp = false;
    static int s_lastDriveStatus = 0;
    CheckResetButton();
    ResetIfRequested(true);
    if (a_status != s_lastDriveStatus) {
        switch (a_status) {
        case -1:
        case 4:
        case 5:
        case 6:
        case 11: {
            if (!s_isErrorScreenUp) {
                s_isErrorScreenUp = true;
                StopPadMotors();
                if (g_moviePlayer != 0) {
                    static_cast<HVQM4MoviePlayer*>(g_moviePlayer)->RequestRestart();
                }
                if (g_cutSceneObject != 0) {
                    CutScenePlayer* player = static_cast<CutScenePlayer*>(g_cutSceneObject->m_think);
                    if (player != 0) {
                        player->SetPaused(true);
                    }
                }
                if (g_soundSystem != 0) {
                    g_soundSystem->PauseAll();
                }
            }
            GXDrawDone();
            VISetBlack(FALSE);
            VIWaitForRetrace();
            int size = (((unsigned short)g_screenWidth + 0xF) & 0xFFF0) * g_screenHeight * 2;
            SetTextBufferSize(0x280, size);
            void* xfb0;
            void* xfb1;
            RwGameCubeGetXFBs(&xfb0, &xfb1);
            SetTextBuffer((unsigned char*)xfb1);
            ClearFrameBuffer(7);
            SetFrameBufferTextColor(0);
            switch (a_status) {
            case 5:
                printf("DVD_STATE_COVER_OPEN\n");
                DrawFrameBufferText(2, 0xD, "The Disc Cover is open.");
                DrawFrameBufferText(2, 0xE, "If you want to continue the game,");
                DrawFrameBufferText(2, 0xF, "please close the Disc Cover.");
                break;
            case 4:
            case 6:
                printf("DVD_STATE_WRONG_DISK / DVD_STATE_NO_DISK\n");
                DrawFrameBufferText(2, 0xD, "Please insert the \"SpongeBob");
                DrawFrameBufferText(2, 0xE, "SquarePants: Lights, Camera, PANTS!\"");
                DrawFrameBufferText(2, 0xF, "Game Disc.");
                break;
            case 11:
                printf("DVD_STATE_RETRY\n");
                DrawFrameBufferText(2, 0xC, "The Game Disc could not be read.");
                DrawFrameBufferText(2, 0xD, "Please read the Nintendo GameCube");
                DrawFrameBufferText(2, 0xE, "Instruction Booklet for more");
                DrawFrameBufferText(2, 0xF, "information.");
                break;
            case -1:
                printf("DVD_STATE_FATAL_ERROR\n");
                DrawFrameBufferText(2, 0xC, "An error has occurred.");
                DrawFrameBufferText(2, 0xD, "Turn the power off and refer to");
                DrawFrameBufferText(2, 0xE, "the Nintendo GameCube Instruction");
                DrawFrameBufferText(2, 0xF, "Booklet for further instructions.");
                g_memoryCardBusyCount++;
                break;
            }
            DCFlushRange(xfb1, size);
            VISetNextFrameBuffer(xfb1);
            VIFlush();
            VIWaitForRetrace();
            break;
        }
        default:
            if (!s_isErrorScreenUp) {
                break;
            }
            // The disc is back: show a message until the drive settles
            if (s_lastDriveStatus == 4 || s_lastDriveStatus == 5 || s_lastDriveStatus == 6 || s_lastDriveStatus == 11) {
                printf("Verifying Game Disc\n");
                GXDrawDone();
                int size = (((unsigned short)g_screenWidth + 0xF) & 0xFFF0) * g_screenHeight * 2;
                SetTextBufferSize(0x280, size);
                void* xfb0;
                void* xfb1;
                RwGameCubeGetXFBs(&xfb0, &xfb1);
                SetTextBuffer((unsigned char*)xfb1);
                ClearFrameBuffer(7);
                SetFrameBufferTextColor(0);
                DrawFrameBufferText(8, 0xE, "Verifying Game Disc...");
                DCFlushRange(xfb1, size);
                VISetNextFrameBuffer(xfb1);
                VIFlush();
                VIWaitForRetrace();
                int drive;
                int previous = s_lastDriveStatus;
                for (;;) {
                    CheckResetButton();
                    ResetIfRequested(false);
                    drive = DVDGetDriveStatus();
                    if (drive != previous) {
                        previous = drive;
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
                        s_lastDriveStatus = a_status;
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
            s_isErrorScreenUp = false;
            if (g_soundSystem != 0) {
                g_soundSystem->ResumeAll();
            }
            break;
        }
        s_lastDriveStatus = a_status;
    }
    return true;
}

// DdsRasterExtension::m_flags
enum {
    DDS_RASTER_HAS_ALPHA = 1
};

// DdsHeader::m_flags: which of its fields are set
enum {
    DDS_HAS_BASICS = 0x1007,  // tested together: any of these will do
    DDS_HAS_MIP_COUNT = 0x20000
};

// DdsHeader::m_formatFlags: what the pixels are
enum {
    DDS_PIXELS_ALPHA = 1,
    DDS_PIXELS_COMPRESSED = 4,
    DDS_PIXELS_PALETTE = 0x20,
    DDS_PIXELS_RGB = 0x40,
    DDS_PIXELS_GREY = 0x20000
};

// The GameCube's part of a raster
struct DdsRasterExtension {
    /* 0x00 */ int unk0[3];   // part of RenderWare's struct, not used here
    /* 0x0C */ int m_format;  // GX texture format
    /* 0x10 */ int unk10;     // part of RenderWare's struct, not used here
    /* 0x14 */ unsigned int m_flags;  // DDS_RASTER_
};

// The header of a DDS texture file (after its "DDS ")
struct DdsHeader {
    /* 0x00 */ int m_size;
    /* 0x04 */ unsigned int m_flags;  // DDS_HAS_
    /* 0x08 */ unsigned int m_height;
    /* 0x0C */ unsigned int m_width;
    /* 0x10 */ int m_rowOrLevelSize;  // a row's bytes, or the top level's if compressed
    /* 0x14 */ int unk14;             // 0 in all the game's textures, never read
    /* 0x18 */ unsigned int m_mipMapCount;
    /* 0x1C */ int unk1C[11];         // 0 in all the game's textures, never read
    // The pixel format
    /* 0x48 */ int m_formatSize;
    /* 0x4C */ unsigned int m_formatFlags;  // DDS_PIXELS_
    /* 0x50 */ unsigned int m_fourCC;       // compression's name
    /* 0x54 */ unsigned int m_bitCount;     // per pixel
    /* 0x58 */ unsigned int m_masks[4];     // red, green, blue, alpha
    /* 0x68 */ int unk68[5];                // 0 in all the game's textures, never read
};

// A compressed 4x4 block
struct Dxt1Block {
    /* 0x00 */ unsigned short m_color0;
    /* 0x02 */ unsigned short m_color1;
    /* 0x04 */ unsigned char m_rows[4];  // 2 bits per pixel
};

static inline unsigned short SwapBytes16(unsigned short a_value) {
    return (a_value >> 8) | (a_value << 8);
}

// Reverses the order of the eight 2-bit pixels
static inline unsigned short SwapPixelOrder(unsigned short a_value) {
    return ((a_value << 14) & 0xC000) | ((a_value << 10) & 0x3000) | ((a_value << 6) & 0x0C00) |
           ((a_value << 2) & 0x0300) | ((a_value >> 2) & 0x00C0) | ((a_value >> 6) & 0x0030) |
           ((a_value >> 10) & 0x000C) | ((a_value >> 14) & 0x0003);
}

// Whether any block has a clear pixel (value 3 in a block whose first colour isn't bigger)
static inline int HasClearPixel(const Dxt1Block* a_block, int a_width, int a_height) {
    int rows = (a_height >> 2) != 0 ? (a_height >> 2) : 1;
    int columns = (a_width >> 2) != 0 ? (a_width >> 2) : 1;
    int count = columns * rows;
    while (count--) {
        if (a_block->m_color0 <= a_block->m_color1) {
            int blockWidth = a_width > 4 ? 4 : a_width;
            int blockHeight = a_height > 4 ? 4 : a_height;
            for (int row = 0; row < blockHeight; row++) {
                for (int column = 0; column < blockWidth; column++) {
                    if (((a_block->m_rows[row] >> (column * 2)) & 3) == 3) {
                        return 1;
                    }
                }
            }
        }
        a_block++;
    }
    return 0;
}

// 0x800B0F58
// Makes a texture from a DDS file (NULL if it can't), adding up the bytes it takes. DXT1 blocks are
// put into GX's 2x2 block order, with colour bytes and pixel order swapped
RwTexture* ReadDdsTexture(RwStream* a_stream, int* a_size) {
    unsigned char magic[4];
    DdsHeader header;
    RwRaster* raster;

    *a_size = 0;
    if (RwStreamRead(a_stream, magic, 4) != 4) {
        return 0;
    }
    if (magic[0] != 'D' || magic[1] != 'D' || magic[2] != 'S' || magic[3] != ' ') {
        return 0;
    }
    if (RwStreamReadInt32(a_stream, &header.m_size, sizeof(header)) == 0) {
        return 0;
    }
    // Needs a height, width or pixel format
    if ((header.m_flags & DDS_HAS_BASICS) == 0) {
        return 0;
    }
    int mipmaps = (header.m_flags & DDS_HAS_MIP_COUNT) ? 0x8000 : 0;
    if (header.m_formatFlags == DDS_PIXELS_COMPRESSED) {
        // RenderWare's raster flags: a texture (4) whose pixels it doesn't allocate (0x80), with
        // mipmaps (0x8000)
        raster = RwRasterCreate(header.m_width, header.m_height, 4, mipmaps | 0x84);
        if (raster == 0) {
            return 0;
        }
        DdsRasterExtension* extension = (DdsRasterExtension*)((char*)raster + lbl_804E70A0);
        if (header.m_fourCC == 0xC || header.m_fourCC == '1TXD') {
            extension->m_format = GX_TF_CMPR;
        } else {
            RwRasterDestroy(raster);
            return 0;
        }
        if ((header.m_flags & DDS_HAS_MIP_COUNT) && header.m_mipMapCount != 0) {
            if (!_rwDlTextureRasterCreate(raster, header.m_mipMapCount)) {
                RwRasterDestroy(raster);
                return 0;
            }
        } else {
            if (!_rwDlTextureRasterCreate(raster, 1)) {
                RwRasterDestroy(raster);
                return 0;
            }
        }
        raster->cFlags &= ~0x80;  // the pixels are there now
        for (int level = 0; level < RwRasterGetNumLevels(raster); level++) {
            int column;
            int row;
            int width = raster->width >> level;
            int height = raster->height >> level;
            width = width < 4 ? 4 : width;
            height = height < 4 ? 4 : height;
            int bytes = (width * height) >> 1;
            *a_size += bytes;
            unsigned char* data = (unsigned char*)RwEngineInstance->m_alloc(bytes, 0x10018);
            if (bytes != RwStreamRead(a_stream, data, bytes)) {
                RwRasterUnlock(raster);
                RwRasterDestroy(raster);
                return 0;
            }

            // Group four blocks (two from one row and two from the next)
            // RenderWare's lock flags, to write
            unsigned short* pixels = (unsigned short*)RwRasterLock(raster, level, 9);
            int columns = raster->width >> 3;
            int rows = raster->height >> 3;
            columns = columns > 0 ? columns : 1;
            rows = rows > 0 ? rows : 1;
            for (row = 0; row < rows; row++) {
                int tile = row * columns;
                unsigned char* src;
                if (raster->width > 4) {
                    src = data + tile * 32;
                } else {
                    src = data + tile * 16;
                }
                unsigned char* dst = (unsigned char*)pixels + tile * 32;
                for (column = 0; column < columns; column++) {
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
            RwEngineInstance->m_free(data);

            // Swap the bytes of each block's two colours
            int paddedWidth = width < 8 ? 8 : width;
            int paddedHeight = height < 8 ? 8 : height;
            unsigned int left = (paddedWidth * paddedHeight) >> 1;
            unsigned short* color = pixels;
            int blocks = left >> 3;
            while (blocks--) {
                *color = SwapBytes16(*color);
                color += 4;
            }
            color = pixels + 1;
            blocks = left >> 3;
            while (blocks--) {
                *color = SwapBytes16(*color);
                color += 4;
            }
            if ((extension->m_flags & DDS_RASTER_HAS_ALPHA) == 0) {
                extension->m_flags |= HasClearPixel((Dxt1Block*)pixels, raster->width, raster->height);
            }
            // And the pixel order
            while (left != 0) {
                pixels[2] = SwapPixelOrder(pixels[2]);
                pixels[3] = SwapPixelOrder(pixels[3]);
                pixels[2] = SwapBytes16(pixels[2]);
                pixels[3] = SwapBytes16(pixels[3]);
                left -= 8;
                pixels += 4;
            }
            RwRasterUnlock(raster);
        }
    } else {
        // As above, with RenderWare's pixel formats ORed on below (0x2000: with a palette)
        int format = mipmaps | 0x84;
        unsigned int grey = 0;
        if (header.m_formatFlags & DDS_PIXELS_PALETTE) {
            if (header.m_formatFlags & DDS_PIXELS_ALPHA) {
                format |= 0x2300;
            } else {
                format |= 0x2200;
            }
        } else if (header.m_formatFlags & DDS_PIXELS_RGB) {
            if (header.m_formatFlags & DDS_PIXELS_ALPHA) {
                if (header.m_masks[0] == 0xFF0000) {
                    format |= 0x500;
                } else if (header.m_masks[0] == 0x7C00) {
                    format |= 0x100;
                } else if (header.m_masks[0] == 0xF00) {
                    format |= 0x300;
                } else {
                    return 0;
                }
            } else {
                if (header.m_masks[0] == 0xF800) {
                    format |= 0x200;
                } else {
                    return 0;
                }
            }
        } else if (header.m_formatFlags & DDS_PIXELS_GREY) {
            if (header.m_formatFlags & DDS_PIXELS_ALPHA) {
                if (header.m_masks[0] == 0xFF) {
                    grey = GX_TF_IA8;
                } else if (header.m_masks[0] == 0xF) {
                    grey = GX_TF_IA4;
                }
            } else {
                if (header.m_masks[0] == 0xFF) {
                    grey = GX_TF_I8;
                }
            }
            if (grey == 0) {
                return 0;
            }
        } else {
            return 0;
        }
        raster = RwRasterCreate(header.m_width, header.m_height, header.m_bitCount, format);
        if (raster == 0) {
            return 0;
        }
        if ((header.m_flags & DDS_HAS_MIP_COUNT) && header.m_mipMapCount != 0) {
            if (!_rwDlTextureRasterCreate(raster, header.m_mipMapCount)) {
                RwRasterDestroy(raster);
                return 0;
            }
        } else {
            if (!_rwDlTextureRasterCreate(raster, 1)) {
                RwRasterDestroy(raster);
                return 0;
            }
        }
        if (header.m_formatFlags & DDS_PIXELS_GREY) {
            DdsRasterExtension* extension = (DdsRasterExtension*)((char*)raster + lbl_804E70A0);
            extension->m_format = grey;
            if (header.m_formatFlags & DDS_PIXELS_ALPHA) {
                extension->m_flags |= DDS_RASTER_HAS_ALPHA;
            } else {
                extension->m_flags &= ~DDS_RASTER_HAS_ALPHA;
            }
        }
        raster->cFlags &= ~0x80;  // the pixels are there now
        for (unsigned int level = 0; level < header.m_mipMapCount; level++) {
            // Levels are padded to whole 8x4 tiles
            // RenderWare's lock flags, to write
            unsigned char* pixels = RwRasterLock(raster, level, 5);
            unsigned int bytes = (header.m_bitCount >> 3) *
                                 ((((header.m_width >> level) + 7) & ~7) * (((header.m_height >> level) + 3) & ~3));
            *a_size += bytes;
            if (pixels == 0 || bytes != RwStreamRead(a_stream, pixels, bytes)) {
                RwRasterUnlock(raster);
                RwRasterDestroy(raster);
                return 0;
            }
            RwRasterUnlock(raster);
        }
        if (header.m_formatFlags & DDS_PIXELS_PALETTE) {
            // RenderWare's lock flags, to write
            unsigned char* palette = RwRasterLockPalette(raster, 5);
            *a_size += 0x200;
            if (palette == 0 || RwStreamRead(a_stream, palette, 0x200) != 0x200) {
                RwRasterUnlockPalette(raster);
                RwRasterDestroy(raster);
                return 0;
            }
            RwRasterUnlockPalette(raster);
        }
    }

    // The raster's and texture's own size
    *a_size += 0x58;
    *a_size += 0x34;
    *a_size += 0x34;
    RwTexture* texture = RwTextureCreate(raster);
    if (texture == 0) {
        RwRasterDestroy(raster);
        return 0;
    }
    // Linear filtering, also between levels if there are several
    if (RwRasterGetNumLevels(raster) > 1) {
        if (header.m_formatFlags & DDS_PIXELS_PALETTE) {
            texture->filterAddressing = (texture->filterAddressing & ~0xFF) | 4;
        } else {
            texture->filterAddressing = (texture->filterAddressing & ~0xFF) | 6;
        }
    } else {
        texture->filterAddressing = (texture->filterAddressing & ~0xFF) | 2;
    }
    return texture;
}
