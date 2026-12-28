// The file name is made up (the original's isn't known).
// The movie screen: reads a movie through the player, tiles each frame's planes, and draws them with
// TEV stages that turn YUV into colors. The names are made up; unknown ones keep their addresses.
#include "game/movies/FMVModule.h"
#include "game/movies/HVQM4PlayerEx.h"
#include "engine/util/SharedString.h"
#include "engine/rendering/RenderWareStartup.h"
#include "engine/sound/SoundSystem.h"
#include "dolphin/gx.h"
#include "dolphin/mtx.h"
#include <math.h>
#include <string.h>

// RenderWare (only the parts used)
extern "C" {
RwCamera* RwCameraBeginUpdate(RwCamera* a_camera);
RwCamera* RwCameraEndUpdate(RwCamera* a_camera);
bool RwGameCubeSetMinRetraceCount(int a_count);
}
// The parts of RenderWare's engine globals used here. Unlike RenderPass.h's RenderWareEngine, the
// render state call takes the globals as a third argument.
struct MovieRenderWareEngine {
    /* 0x00 */ int unk0[8];  // part of RenderWare's struct, not used here
    // Sets a render state
    /* 0x20 */ int (*m_setRenderState)(int a_state, int a_value, void* a_engine);
    /* 0x24 */ int unk24[68];  // part of RenderWare's struct, not used here
    // Allocates and frees memory
    /* 0x134 */ void* (*m_alloc)(unsigned int a_size, unsigned int a_hint);
    /* 0x138 */ void (*m_free)(void* a_memory);
};
extern "C" MovieRenderWareEngine* RwEngineInstance;

// defined in the engine
extern RwCamera* g_rwCamera;
char* BorrowReadBuffer(int* a_size, bool a_wait);
void ReturnReadBuffer();

HVQM4PlayerEx* g_hvqm4Player;

// A row of tiles is rearranged through here
static unsigned char s_tileBuffer[0xA00];

// 0x800B1B60
HVQM4MoviePlayer::~HVQM4MoviePlayer() {
    Close();
}

// 0x800B1BE8
// The player reads the movie through a buffer borrowed from the engine
bool HVQM4MoviePlayer::Open(const char* a_name) {
    if (m_state != MOVIE_CLOSED) {
        return false;
    }
    m_name = a_name;
    ArchiveFile file;
    if (!file.Open(a_name, ARCHIVE_OPEN_READ)) {
        return false;
    }
    file.Close();
    int size;
    char* buffer = BorrowReadBuffer(&size, true);
    if (buffer == 0) {
        return false;
    }
    g_hvqm4Player = CreateHVQM4Player(a_name, buffer, size, -1, 0);
    if (g_hvqm4Player == 0) {
        ReturnReadBuffer();
        return false;
    }
    m_restart = false;
    m_hasDrawn = false;
    m_state = MOVIE_STOPPED;
    RwGameCubeSetMinRetraceCount(2);
    return true;
}

// 0x800B1D00
// Stops the sound, ends the player and gives the buffer back
bool HVQM4MoviePlayer::Close() {
    if (m_state == MOVIE_CLOSED) {
        return true;
    }
    StopSound();
    if (g_hvqm4Player != 0) {
        g_hvqm4Player->Quit();
        while (g_hvqm4Player->IsRunning() != 0) {
            g_hvqm4Player->Update();
            while (g_hvqm4Player->GetFrame() != 0) {
            }
        }
        int error;
        DestroyHVQM4Player(g_hvqm4Player, &error);
        g_hvqm4Player = 0;
        ReturnReadBuffer();
    }
    Stop(false);
    m_state = MOVIE_CLOSED;
    RwGameCubeSetMinRetraceCount(1);
    return true;
}

// 0x800B1DC0
// Event 0: the sound ended. Event 3: it started, and it's paused until the first frame is drawn
void HVQM4MoviePlayer::OnSoundEvent(PlayingSound* a_sound, void* a_data, int a_event) {
    HVQM4MoviePlayer* screen = (HVQM4MoviePlayer*)a_data;
    if (a_sound == screen->m_sound) {
        if (a_event == 0) {
            screen->m_sound = 0;
        } else if (a_event == 3 && !screen->m_hasDrawn) {
            screen->m_isSoundHeld = true;
            g_soundSystem->Pause(a_sound);
        }
    }
}

// 0x800B1E30
bool HVQM4MoviePlayer::Play(int a_unused) {
    if (m_state == MOVIE_CLOSED) {
        return false;
    }
    if (m_state == MOVIE_PLAYING) {
        return true;
    }
    if (g_soundSystem != 0) {
        g_soundSystem->StopAll(false);
        RestartSound();
    }
    if (g_hvqm4Player->IsPlaying()) {
        fn_800B4918(g_hvqm4Player);
    } else {
        g_hvqm4Player->Resume();
    }
    m_state = MOVIE_PLAYING;
    m_restart = false;
    return true;
}

// 0x800B1EDC
bool HVQM4MoviePlayer::PlayLooping(int a_unused) {
    if (m_state == MOVIE_CLOSED) {
        return false;
    }
    if (m_state == MOVIE_LOOPING) {
        return true;
    }
    if (g_soundSystem != 0) {
        g_soundSystem->StopAll(false);
        RestartSound();
    }
    if (g_hvqm4Player->IsPlaying()) {
        fn_800B4918(g_hvqm4Player);
    } else {
        g_hvqm4Player->Resume();
    }
    m_state = MOVIE_LOOPING;
    m_restart = false;
    return true;
}

// 0x800B1F88
// Pauses the movie and stops its sound
bool HVQM4MoviePlayer::Stop(bool a_unused) {
    if (m_state == MOVIE_CLOSED) {
        return false;
    }
    m_state = MOVIE_STOPPED;
    m_restart = false;
    StopSound();
    if (g_soundSystem != 0) {
        g_soundSystem->ResumeAll();
    }
    if (g_hvqm4Player != 0) {
        g_hvqm4Player->Pause();
    }
    return true;
}

// 0x800B1FFC
// At the movie's end, or when a restart was asked for, ends the player, and makes a new one if it's
// looping or restarting
bool HVQM4MoviePlayer::Update() {
    if (m_state == MOVIE_PLAYING || m_state == MOVIE_LOOPING) {
        g_hvqm4Player->Update();
        bool playing = g_hvqm4Player->IsRunning();
        if (!playing || m_restart) {
            g_hvqm4Player->Quit();
            while (g_hvqm4Player->IsRunning() != 0) {
                g_hvqm4Player->Update();
                while (g_hvqm4Player->GetFrame() != 0) {
                }
            }
            int error;
            DestroyHVQM4Player(g_hvqm4Player, &error);
            g_hvqm4Player = 0;
            ReturnReadBuffer();
            int size;
            char* buffer;
            if ((m_restart || m_state == MOVIE_LOOPING) && (buffer = BorrowReadBuffer(&size, true)) != 0) {
                g_hvqm4Player = CreateHVQM4Player(m_name.m_chars, buffer, size, -1, 0);
                if (g_hvqm4Player != 0) {
                    m_hasDrawn = false;
                    RestartSound();
                    fn_800B4918(g_hvqm4Player);
                    g_hvqm4Player->Update();
                    g_hvqm4Player->Update();
                } else {
                    ReturnReadBuffer();
                }
            }
            if (g_hvqm4Player == 0) {
                m_state = MOVIE_ENDED;
            }
            m_restart = false;
        }
    }
    return true;
}

// 0x800B214C
// Draws the player's next frame, centered (false if it hasn't one ready)
bool HVQM4MoviePlayer::Draw() {
    if (m_state == MOVIE_PLAYING || m_state == MOVIE_LOOPING || m_state == MOVIE_STOPPED) {
        VideoBuffer* frame = g_hvqm4Player->GetFrame();
        RwCamera* camera = g_rwCamera;
        if (frame != 0 && camera != 0) {
            m_hasDrawn = true;
            if (m_isSoundHeld) {
                if (m_sound != 0) {
                    g_soundSystem->Resume(m_sound);
                }
                m_isSoundHeld = false;
            }
            if (RwCameraBeginUpdate(camera) != 0) {
                GXSetCullMode(GX_CULL_NONE);
                unsigned int screenWidth = g_screenWidth;
                unsigned int screenHeight = g_screenHeight;
                unsigned int width = g_hvqm4Player->GetWidth();
                unsigned int height = g_hvqm4Player->GetHeight();
                unsigned int left = (screenWidth - width) >> 1;
                unsigned int top = (screenHeight - height) >> 1;
                unsigned int ySize = width * height;
                unsigned int uvSize = ySize >> 2;
                m_yPlane = frame->GetData();
                m_uPlane = m_yPlane + ySize;
                m_vPlane = m_uPlane + uvSize;
                if (m_yPlane != 0) {
                    TileFrame(width, height);
                    DCFlushRangeNoSync(m_yPlane, uvSize + (ySize + uvSize));
                    SetUpDraw(screenWidth, screenHeight);
                    DrawPlanes(m_yPlane, m_uPlane, m_vPlane, left, top, width, height,
                               (unsigned short)screenWidth, (unsigned short)screenHeight);
                    RestoreDrawState();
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
// Tiles each plane a row of tiles at a time. The luma is also stretched from its video range; the
// chroma planes are half the size.
void HVQM4MoviePlayer::TileFrame(unsigned int a_width, unsigned int a_height) {
    unsigned char* from;
    int to;
    unsigned char* src;
    int across = (int)ceilf(a_width / 8.0f);
    int down = (int)ceilf(a_height / 4.0f);
    int total = across * down * 32;
    int rowBytes = across * 32;
    int out = 0;
    for (int offset = 0; offset < total; offset += rowBytes) {
        memcpy(s_tileBuffer, m_yPlane + offset, rowBytes);
        for (unsigned int column = 0; column < a_width; column += 8) {
            int row;
            for (row = 0, src = s_tileBuffer; row < 32; row += 8, src += a_width) {
                from = src + column;
                to = out + row;
                for (int i = 0; i < 8; from++, i++) {
                    unsigned int luma = *from;
                    if (luma > 17) {
                        m_yPlane[to + i] = (unsigned char)((luma - 17) * 274 >> 8);
                    } else {
                        m_yPlane[to + i] = 0;
                    }
                }
            }
            out += 32;
        }
    }
    a_width >>= 1;
    a_height >>= 1;
    across = (int)ceilf(a_width / 8.0f);
    down = (int)ceilf(a_height / 4.0f);
    rowBytes = across * 32;
    total = across * down * 32;
    out = 0;
    for (int offset = 0; offset < total; offset += rowBytes) {
        memcpy(s_tileBuffer, m_uPlane + offset, rowBytes);
        unsigned char* second = s_tileBuffer + rowBytes;
        memcpy(second, m_vPlane + offset, rowBytes);
        for (unsigned int column = 0; column < a_width; column += 8) {
            int line = 0;
            for (int row = 0; row < 32; row += 8) {
                for (int i = 0; i < 8; i++) {
                    int source = line + column + i;
                    int destination = out + row + i;
                    m_uPlane[destination] = s_tileBuffer[source];
                    m_vPlane[destination] = second[source];
                }
                line += a_width;
            }
            out += 32;
        }
    }
}

// 0x800B270C
// An orthographic view of the screen, and four TEV stages that combine the Y, U and V textures into
// colors
void HVQM4MoviePlayer::SetUpDraw(unsigned int a_screenWidth, unsigned int a_screenHeight) {
    Mtx44 proj;
    Mtx identity;
    static const GXColorS10 yuv = {-90, 0, -114, 135};
    static const GXColor kColor0 = {0x00, 0x00, 0xE2, 0x58};
    static const GXColor kColor1 = {0xB3, 0x00, 0x00, 0xB6};
    static const GXColor kColor2 = {0xFF, 0x00, 0xFF, 0x80};
    GXSetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
    C_MTXOrtho(proj, 0.0f, (f32)a_screenHeight, 0.0f, (f32)a_screenWidth, 0.0f, -1.0f);
    GXSetProjection(proj, GX_ORTHOGRAPHIC);
    GXSetViewport(0.0f, 0.0f, (f32)a_screenWidth, (f32)a_screenHeight, 0.0f, 1.0f);
    GXSetScissor(0, 0, a_screenWidth, a_screenHeight);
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
// The U and V planes are half the Y plane's size
void HVQM4MoviePlayer::DrawPlanes(unsigned char* a_yPlane, unsigned char* a_uPlane, unsigned char* a_vPlane,
                                  short a_left, short a_top, short a_width, short a_height,
                                  short a_screenWidth, short a_screenHeight) {
    GXTexObj yTex;
    GXTexObj uTex;
    GXTexObj vTex;
    GXInitTexObj(&yTex, a_yPlane, a_width, a_height, GX_TF_I8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&yTex, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTexObj(&yTex, GX_TEXMAP0);
    int halfH;
    int halfW = a_width >> 1;
    halfH = a_height >> 1;
    GXInitTexObj(&uTex, a_uPlane, halfW, halfH, GX_TF_I8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&uTex, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTexObj(&uTex, GX_TEXMAP1);
    GXInitTexObj(&vTex, a_vPlane, halfW, halfH, GX_TF_I8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&vTex, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTexObj(&vTex, GX_TEXMAP2);
    GXBegin(GX_QUADS, GX_VTXFMT7, 4);
    GXPosition3s16(0, 0, 0);
    GXTexCoord2u16(0, 0);
    GXPosition3s16(a_screenWidth, 0, 0);
    GXTexCoord2u16(1, 0);
    GXPosition3s16(a_screenWidth, a_screenHeight, 0);
    GXTexCoord2u16(1, 1);
    GXPosition3s16(0, a_screenHeight, 0);
    GXTexCoord2u16(0, 1);
}

// 0x800B2D78
// Puts the GX back to one stage, its default swap tables and RenderWare's blending
void HVQM4MoviePlayer::RestoreDrawState() {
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
    // RenderWare's source and destination blend: one and zero
    RwEngineInstance->m_setRenderState(0xA, 2, RwEngineInstance);
    RwEngineInstance->m_setRenderState(0xB, 1, RwEngineInstance);
}

// 0x800B2EC8
void HVQM4MoviePlayer::StopSound() {
    if (m_sound != 0) {
        g_soundSystem->ClearCallback(m_sound);
        g_soundSystem->Stop(m_sound, 0.0f);
        m_sound = 0;
    }
    m_isSoundHeld = false;
}

// 0x800B2F3C
// The movie's sound is fmv_<its name>.wav
void HVQM4MoviePlayer::RestartSound() {
    StopSound();
    String path = "fmv_" + m_name;
    path.SetExtension("wav");
    m_sound = g_soundSystem->Play(path.m_chars, OnSoundEvent, this, 0.0f);
}

// 0x800B3028
// The sound stops at once; the movie starts over at the next update
void HVQM4MoviePlayer::RequestRestart() {
    if (!m_restart && (m_state == MOVIE_PLAYING || m_state == MOVIE_LOOPING)) {
        m_restart = true;
        StopSound();
    }
}

// 0x800B30C4
MoviePlayer* CreateMoviePlayer() {
    return new HVQM4MoviePlayer;
}
