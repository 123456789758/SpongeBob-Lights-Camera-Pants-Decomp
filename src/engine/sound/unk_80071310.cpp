// The file name is made up (the original's isn't known).
// Starting RenderWare up (its memory functions, its plugins, the video mode) and shutting it down. The
// names are made up.
#include "engine/sound/unk_80071310.h"
#include "engine/math/unk_80007C74.h"
#include "game/rendering/unk_800AEF4C.h"
#include "game/movies/unk_800B3784.h"
#include "dolphin/gx.h"
#include "engine/system/unk_8030CB84.h"
#include <string.h>

// RenderWare (only the parts used)
struct RwMemoryFunctions {
    /* 0x00 */ void* (*rwmalloc)(unsigned int size, unsigned int hint);
    /* 0x04 */ void (*rwfree)(void* p);
    /* 0x08 */ void* (*rwrealloc)(void* p, unsigned int size, unsigned int hint);
    /* 0x0C */ void* (*rwcalloc)(unsigned int n, unsigned int size, unsigned int hint);
};
struct RwGameCubeDeviceConfig {
    /* 0x00 */ GXRenderModeObj* unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
};
struct RwEngineOpenParams {
    /* 0x00 */ void* displayID;
};

extern "C" {
int fn_8030D38C(const RwMemoryFunctions* memory, int x, int arena);
void fn_8030D33C();
int RwResourcesSetArenaSize(int size);
void RxGameCubePreInstanceSetOptimize(int on);
int RwEngineOpen(RwEngineOpenParams* params);
RwVideoMode* RwEngineGetVideoModeInfo(RwVideoMode* modeinfo, int modeIndex);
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

extern Struct_800B4DA0* lbl_804E68D8;

// The flags the heap gives RenderWare its memory with
int lbl_804E6818;
// The screen's size
unsigned int lbl_804E5628 = 640;
unsigned int lbl_804E562C = 480;
RwVideoMode lbl_804AFDC8;

// RenderWare's memory functions
RwMemoryFunctions lbl_803947A8 = {fn_80071568, fn_80071594, fn_800715BC, fn_800715F0};

// Attaches the plugins
static bool fn_800713FC();

// 0x80071310
bool fn_80071310() {
    if (!fn_8030D38C(&lbl_803947A8, 0, 0x40000)) {
        return false;
    }
    RwResourcesSetArenaSize(0x40000);
    RxGameCubePreInstanceSetOptimize(0);
    if (!fn_800713FC()) {
        return false;
    }
    RwGameCubeDeviceConfig display;
    RwEngineOpenParams params;
    display.unk0 = &GXNtsc480IntDf;
    display.unk4 = 0;
    display.unk8 = 0x40000;
    params.displayID = &display;
    if (!RwEngineOpen(&params)) {
        fn_8030D33C();
        return false;
    }
    RwEngineGetVideoModeInfo(&lbl_804AFDC8, 0);
    lbl_804E5628 = lbl_804AFDC8.width;
    lbl_804E562C = lbl_804AFDC8.height;
    if (!RwEngineStart()) {
        RwEngineClose();
        fn_8030D33C();
        return false;
    }
    return true;
}

// 0x800713FC
// Attaches the plugins
static bool fn_800713FC() {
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
    fn_800AFA74(0xCAFE30, 0xCAFE40, 0xCAFE45, 0);
    return true;
}

// 0x8007153C
void fn_8007153C() {
    fn_80307150();
    RwEngineStop();
    RwEngineClose();
    fn_8030D33C();
}

// 0x80071568
void* fn_80071568(unsigned int size, unsigned int hint) {
    return lbl_804E68D8->fn_800B50C0(size, lbl_804E6818);
}

// 0x80071594
void fn_80071594(void* p) {
    lbl_804E68D8->fn_800B5974(p);
}

// 0x800715BC
void* fn_800715BC(void* p, unsigned int size, unsigned int hint) {
    return lbl_804E68D8->fn_800B576C(p, size, 0);
}

// 0x800715F0
void* fn_800715F0(unsigned int n, unsigned int size, unsigned int hint) {
    void* p = lbl_804E68D8->fn_800B50C0(n * size, 0);
    if (p != 0) {
        memset(p, 0, n * size);
    }
    return p;
}
