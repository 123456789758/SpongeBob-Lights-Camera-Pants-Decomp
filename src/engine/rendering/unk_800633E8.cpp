// The file name is made up (the original's isn't known).
// The screen: the rasters the game draws into and its z buffer, its aspect ratios, what draws the
// world on it, and a camera drawing into its rasters (with a frame of its own). The names are made
// up.
#include "game/rendering/unk_8010BC20.h"

extern "C" {
RwRaster* RwRasterCreate(int width, int height, int depth, int flags);
bool RwRasterDestroy(RwRaster* raster);
RwCamera* RwCameraCreate();
RwFrame* RwFrameCreate();
void _rwObjectHasFrameSetFrame(void* object, RwFrame* frame);
RwCamera* RwCameraSetProjection(RwCamera* camera, int projection);
RwCamera* RwCameraBeginUpdate(RwCamera* camera);
RwCamera* RwCameraEndUpdate(RwCamera* camera);
}

// RenderWare's engine: the device's render state setter is at 0x20
struct Struct_800633E8_Engine {
    /* 0x00 */ int unk0[8];
    /* 0x20 */ bool (*unk20)(int state, int value);
};
extern "C" Struct_800633E8_Engine* RwEngineInstance;

// The aspect ratio a camera raster's pixels are stretched to
float lbl_804E55E8 = 1.263f;

// 0x800633E8
Struct_800633E8::Struct_800633E8() {
    unk4 = 0;
    unk8 = 0;
    unkC = 1.0f;
    unk10 = 1.0f;
    unk14 = false;
    unk18 = 0;
}

// 0x80063418
Struct_800633E8::~Struct_800633E8() {
    fn_800635B8();
}

// 0x80063474
bool Struct_800633E8::fn_80063474(int width, int height, int depth, int zDepth, int type, int zType) {
    fn_800635B8();
    if (depth != -1) {
        unk4 = RwRasterCreate(width, height, depth, type);
        if (unk4 == 0) {
            return false;
        }
    }
    if (zDepth != -1) {
        unk8 = RwRasterCreate(width, height, zDepth, zType);
        if (unk8 == 0) {
            return false;
        }
    }
    unk14 = false;
    if (type & 5) {
        unk14 = true;
    }
    unkC = (float)width / (float)height;
    unk10 = (unk14 ? 1.0f : lbl_804E55E8) / unkC;
    unk18 = new Struct_8010D524(this);
    return true;
}

// 0x800635B8
bool Struct_800633E8::fn_800635B8() {
    if (unk4 != 0) {
        RwRasterDestroy(unk4);
        unk4 = 0;
    }
    if (unk8 != 0) {
        RwRasterDestroy(unk8);
        unk8 = 0;
    }
    if (unk18 != 0) {
        delete unk18;
        unk18 = 0;
    }
    return true;
}

// 0x80063630
RwCamera* Struct_800633E8::fn_80063630() {
    RwCamera* camera = RwCameraCreate();
    if (camera != 0) {
        _rwObjectHasFrameSetFrame(camera, RwFrameCreate());
        camera->frameBuffer = unk4;
        camera->zBuffer = unk8;
        RwCameraSetProjection(camera, 1);
        RwCameraBeginUpdate(camera);
        RwEngineInstance->unk20(20, 1);
        RwCameraEndUpdate(camera);
        return camera;
    }
    return 0;
}
