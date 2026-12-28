// The file name is made up (the original's isn't known).
// Starts RenderWare up (its memory functions, plugins and video mode) and shuts it down. In the DOL
// it's between the GameCube pad source and the sound system. The names are made up; unknown things
// keep their address names.
#include "engine/rendering/RenderWareStartup.h"
#include "engine/math/Vector3Normalize.h"
#include "game/rendering/GamePlugins.h"
#include "game/movies/HVQM4PlayerEx.h"
#include "dolphin/gx.h"
#include "engine/system/RwVideoMode.h"
#include <string.h>

// RenderWare (only the parts used)
struct RwMemoryFunctions {
    /* 0x00 */ void* (*rwmalloc)(unsigned int size, unsigned int hint);
    /* 0x04 */ void (*rwfree)(void* block);
    /* 0x08 */ void* (*rwrealloc)(void* block, unsigned int size, unsigned int hint);
    /* 0x0C */ void* (*rwcalloc)(unsigned int count, unsigned int size, unsigned int hint);
};
struct RwGameCubeDeviceConfig {
    /* 0x00 */ GXRenderModeObj* m_renderMode;
    /* 0x04 */ int m_pixelFormat;  // 0 for 24-bit depth, 2 for 16-bit
    /* 0x08 */ int m_fifoSize;
};
struct RwEngineOpenParams {
    /* 0x00 */ void* displayID;
};

extern "C" {
int fn_8030D38C(const RwMemoryFunctions* memory, int flags, int arenaSize);
void fn_8030D33C();
int RwResourcesSetArenaSize(int size);
void RxGameCubePreInstanceSetOptimize(int on);
int RwEngineOpen(RwEngineOpenParams* params);
RwVideoMode* RwEngineGetVideoModeInfo(RwVideoMode* modeInfo, int modeIndex);
int RwEngineStart();
int RwEngineStop();
int RwEngineClose();
void fn_80307150();
int RpWorldPluginAttach();
int RpDMorphPluginAttach();
int RpHAnimPluginAttach();
int RpSkinPluginAttach();
int RpMatFXPluginAttach();
int RpUserDataPluginAttach();
int RpMipmapKLPluginAttach();
int RtAnimInitialize();
int RpUVAnimPluginAttach();
int RtCompressedKeyFrameRegister();
int RpPTankPluginAttach();
int RpPrtStdPluginAttach();
int fn_80336EB0();
}

extern MemoryManager* g_memoryManager;

// The flags the heap gives RenderWare its memory with
int g_rwMemoryFlags;
// The screen's size
unsigned int g_screenWidth = 640;
unsigned int g_screenHeight = 480;
RwVideoMode g_videoMode;

// RenderWare's memory functions
RwMemoryFunctions g_rwMemoryFunctions = {EngineMalloc, EngineFree, EngineRealloc, EngineCalloc};

// Attaches the plugins
static bool AttachRenderWarePlugins();

// 0x80071310
bool StartRenderWare() {
    if (!fn_8030D38C(&g_rwMemoryFunctions, 0, 0x40000)) {
        return false;
    }
    RwResourcesSetArenaSize(0x40000);
    RxGameCubePreInstanceSetOptimize(0);
    if (!AttachRenderWarePlugins()) {
        return false;
    }
    RwGameCubeDeviceConfig display;
    RwEngineOpenParams params;
    display.m_renderMode = &GXNtsc480IntDf;
    display.m_pixelFormat = 0;
    display.m_fifoSize = 0x40000;
    params.displayID = &display;
    if (!RwEngineOpen(&params)) {
        fn_8030D33C();
        return false;
    }
    RwEngineGetVideoModeInfo(&g_videoMode, 0);
    g_screenWidth = g_videoMode.width;
    g_screenHeight = g_videoMode.height;
    if (!RwEngineStart()) {
        RwEngineClose();
        fn_8030D33C();
        return false;
    }
    return true;
}

// 0x800713FC
// Attaches the plugins
static bool AttachRenderWarePlugins() {
    if (!RpWorldPluginAttach()) {
        return false;
    }
    if (!RpDMorphPluginAttach()) {
        return false;
    }
    if (!RpHAnimPluginAttach()) {
        return false;
    }
    if (!RpSkinPluginAttach()) {
        return false;
    }
    if (!RpMatFXPluginAttach()) {
        return false;
    }
    if (!RpUserDataPluginAttach()) {
        return false;
    }
    if (!RpMipmapKLPluginAttach()) {
        return false;
    }
    if (!RtAnimInitialize()) {
        return false;
    }
    if (!RpUVAnimPluginAttach()) {
        return false;
    }
    if (!RtCompressedKeyFrameRegister()) {
        return false;
    }
    if (!RpPTankPluginAttach()) {
        return false;
    }
    if (!RpPrtStdPluginAttach()) {
        return false;
    }
    if (!fn_80336EB0()) {
        return false;
    }
    // The game's own plugins, by id
    AttachGamePlugins(0xCAFE30, 0xCAFE40, 0xCAFE45, 0);
    return true;
}

// 0x8007153C
void StopRenderWare() {
    fn_80307150();
    RwEngineStop();
    RwEngineClose();
    fn_8030D33C();
}

// 0x80071568
void* EngineMalloc(unsigned int a_size, unsigned int a_hint) {
    return g_memoryManager->Alloc(a_size, g_rwMemoryFlags);
}

// 0x80071594
void EngineFree(void* a_block) {
    g_memoryManager->Free(a_block);
}

// 0x800715BC
void* EngineRealloc(void* a_block, unsigned int a_size, unsigned int a_hint) {
    return g_memoryManager->Realloc(a_block, a_size, 0);
}

// 0x800715F0
void* EngineCalloc(unsigned int a_count, unsigned int a_size, unsigned int a_hint) {
    void* block = g_memoryManager->Alloc(a_count * a_size, 0);
    if (block != 0) {
        memset(block, 0, a_count * a_size);
    }
    return block;
}
