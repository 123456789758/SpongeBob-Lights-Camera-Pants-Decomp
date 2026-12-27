// The file name is made up (the original's isn't known).
// The movie screen: it reads a movie through the player, converts each frame's planes into tiles, and
// draws them with a TEV that turns them from YUV into colours. The names are made up.
#include "game/movies/unk_800B18E0.h"
#include "game/movies/unk_800B3784.h"
#include "engine/util/unk_8009A140.h"
#include "engine/sound/unk_80071310.h"
#include "dolphin/gx.h"
#include "dolphin/mtx.h"
#include <math.h>
#include <string.h>

// RenderWare (only the parts used)
extern "C" {
RwCamera* RwCameraBeginUpdate(RwCamera* camera);
RwCamera* RwCameraEndUpdate(RwCamera* camera);
bool RwGameCubeSetMinRetraceCount(int count);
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

// defined in the engine
extern RwCamera* lbl_804E6754;
char* fn_80067D58(int* size, bool wait);
void fn_80067E7C();

// The movie screen's movie
Struct_800B3894* lbl_804E6968;

// The scratch area a frame is tiled through
static unsigned char lbl_804C22C8[0xA00];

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
    fn_vt1C(false);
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
bool Struct_800B1BE8::fn_vt14(int x) {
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
bool Struct_800B1BE8::fn_vt18(int x) {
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
bool Struct_800B1BE8::fn_vt1C(bool x) {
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
    if (unk4 == 2 || unk4 == 3) {
        lbl_804E6968->fn_800B4184();
        bool playing = lbl_804E6968->fn_800B4920();
        if (!playing || unk1E) {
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
                unsigned int left = (screenW - w) >> 1;
                unsigned int top = (screenH - h) >> 1;
                unsigned int ySize = w * h;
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
    unsigned char* from;
    int to;
    unsigned char* src;
    int across = (int)ceilf(w / 8.0f);
    int down = (int)ceilf(h / 4.0f);
    int total = across * down * 32;
    int rowBytes = across * 32;
    int out = 0;
    for (int off = 0; off < total; off += rowBytes) {
        memcpy(lbl_804C22C8, unk8 + off, rowBytes);
        for (unsigned int x = 0; x < w; x += 8) {
            int row;
            for (row = 0, src = lbl_804C22C8; row < 32; row += 8, src += w) {
                from = src + x;
                to = out + row;
                for (int i = 0; i < 8; from++, i++) {
                    unsigned int y = *from;
                    if (y > 0x11) {
                        unk8[to + i] = (unsigned char)((y - 0x11) * 0x112 >> 8);
                    } else {
                        unk8[to + i] = 0;
                    }
                }
            }
            out += 32;
        }
    }
    w >>= 1;
    h >>= 1;
    across = (int)ceilf(w / 8.0f);
    down = (int)ceilf(h / 4.0f);
    rowBytes = across * 32;
    total = across * down * 32;
    out = 0;
    for (int off = 0; off < total; off += rowBytes) {
        memcpy(lbl_804C22C8, unkC + off, rowBytes);
        unsigned char* second = lbl_804C22C8 + rowBytes;
        memcpy(second, unk10 + off, rowBytes);
        for (unsigned int x = 0; x < w; x += 8) {
            int line = 0;
            for (int row = 0; row < 32; row += 8) {
                for (int i = 0; i < 8; i++) {
                    int s = line + x + i;
                    int d = out + row + i;
                    unkC[d] = lbl_804C22C8[s];
                    unk10[d] = second[s];
                }
                line += w;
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
    GXTexObj yTex;
    GXTexObj uTex;
    GXTexObj vTex;
    GXInitTexObj(&yTex, y, w, h, GX_TF_I8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&yTex, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTexObj(&yTex, GX_TEXMAP0);
    int halfH;
    int halfW = w >> 1;
    halfH = h >> 1;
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
